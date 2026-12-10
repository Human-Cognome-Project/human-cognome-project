#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <fcntl.h>
#include <iostream>
#include <memory>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

namespace {
class Descriptor {
 public:
  explicit Descriptor(int fd) : fd(fd) {}
  ~Descriptor() { if (fd >= 0) close(fd); }
  Descriptor(const Descriptor &) = delete;
  Descriptor &operator=(const Descriptor &) = delete;
  const int fd;
};

struct Server {
  explicit Server(const char *directory)
      : listener(socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0)),
        assets(open(HCP_VIEWPORT_WEB_ROOT, O_RDONLY | O_DIRECTORY | O_CLOEXEC)),
        snapshots(open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC)) {
    if (assets.fd < 0) throw std::runtime_error("could not open bundled viewport assets");
    if (snapshots.fd < 0) throw std::runtime_error("could not open the snapshot directory");
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    auto *endpoint = reinterpret_cast<sockaddr *>(&address);
    socklen_t size = sizeof(address);
    if (listener.fd < 0 || bind(listener.fd, endpoint, size) < 0 ||
        listen(listener.fd, 16) < 0 || getsockname(listener.fd, endpoint, &size) < 0)
      throw std::runtime_error("could not listen on IPv4 loopback");
    const auto port = std::to_string(ntohs(address.sin_port));
    host = "127.0.0.1:" + port;
    localhost = "localhost:" + port;
  }

  Descriptor listener, assets, snapshots;
  std::string host, localhost;
};

bool send_all(int client, std::string_view bytes) {
  while (!bytes.empty()) {
    const auto sent = send(client, bytes.data(), bytes.size(), MSG_NOSIGNAL);
    if (sent < 0 && errno == EINTR) continue;
    if (sent <= 0) return false;
    bytes.remove_prefix(sent);
  }
  return true;
}

bool header(int client, const char *status, const char *type, off_t size,
            std::string_view extra = {}) {
  std::string message = std::string("HTTP/1.1 ") + status +
      "\r\nConnection: close\r\nCache-Control: no-store\r\n"
      "X-Content-Type-Options: nosniff\r\nCross-Origin-Resource-Policy: same-origin\r\n";
  if (type) message += std::string("Content-Type: ") + type + "\r\n";
  if (size >= 0) message += "Content-Length: " + std::to_string(size) + "\r\n";
  message += extra;
  message += "\r\n";
  return send_all(client, message);
}

void error(int client, const char *status, bool head = false, std::string_view extra = {}) {
  const std::string body = std::string(status) + "\n";
  if (header(client, status, "text/plain; charset=utf-8", body.size(), extra) && !head)
    send_all(client, body);
}

struct Request {
  std::string_view method, path, host, etag;
};

bool same_header(std::string_view actual, std::string_view lower) {
  return actual.size() == lower.size() && std::equal(actual.begin(), actual.end(), lower.begin(),
      [](unsigned char a, char b) { return std::tolower(a) == b; });
}

bool parse(std::string_view bytes, Request &out) {
  auto end = bytes.find("\r\n");
  const auto line = bytes.substr(0, end);
  const auto first = line.find(' '), last = line.rfind(' ');
  if (first == 0 || first == std::string_view::npos || last <= first + 1 ||
      line.substr(last + 1) != "HTTP/1.1") return false;
  out.method = line.substr(0, first);
  out.path = line.substr(first + 1, last - first - 1);
  bytes.remove_prefix(end + 2);
  while ((end = bytes.find("\r\n")) != 0) {
    if (end == std::string_view::npos) return false;
    const auto field = bytes.substr(0, end);
    bytes.remove_prefix(end + 2);
    const auto separator = field.find(':');
    if (separator == std::string_view::npos || separator == 0) return false;
    const auto name = field.substr(0, separator);
    auto value = field.substr(separator + 1);
    const auto start = value.find_first_not_of(" \t");
    value = start == std::string_view::npos ? std::string_view{} :
        value.substr(start, value.find_last_not_of(" \t") - start + 1);
    if (same_header(name, "host")) {
      if (!out.host.empty() || value.empty()) return false;
      out.host = value;
    } else if (same_header(name, "if-none-match")) {
      out.etag = value;
    }
  }
  return !out.host.empty();
}

struct Asset {
  std::string_view path;
  const char *file, *type;
};
constexpr Asset page{"/index.html", "index.html", "text/html; charset=utf-8"};
constexpr Asset snapshot{"/latest.json", "latest.json", "application/json"};
constexpr Asset assets[] = {page,
    {"/viewport.css", "viewport.css", "text/css; charset=utf-8"},
    {"/vendor/viewer.bundle.js", "vendor/viewer.bundle.js", "text/javascript; charset=utf-8"},
    {"/vendor/viewer.bundle.js.LEGAL.txt", "vendor/viewer.bundle.js.LEGAL.txt", "text/plain; charset=utf-8"},
    {"/vendor/THREE-LICENSE.MIT", "vendor/THREE-LICENSE.MIT", "text/plain; charset=utf-8"},
    {"/vendor/AJV-LICENSE.MIT", "vendor/AJV-LICENSE.MIT", "text/plain; charset=utf-8"}};

std::string validator(const struct stat &state) {
  return "\"" + std::to_string(state.st_ino) + "-" + std::to_string(state.st_size) + "-" +
      std::to_string(state.st_ctim.tv_sec) + "-" + std::to_string(state.st_ctim.tv_nsec) + "\"";
}

void send_file(int client, const Request &request, const Asset &asset, int directory) {
  const bool head = request.method == "HEAD";
  const Descriptor file(openat(directory, asset.file, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC));
  struct stat state{};
  if (file.fd < 0 || fstat(file.fd, &state) < 0 || !S_ISREG(state.st_mode))
    return error(client, "404 Not Found", head);

  std::string extra;
  if (asset.path == snapshot.path) {
    const auto tag = validator(state);
    extra = "ETag: " + tag + "\r\n";
    if (request.etag == tag) {
      header(client, "304 Not Modified", nullptr, -1, extra);
      return;
    }
  }
  // The size, validator and body all come from one file backing, even if latest.json is replaced.
  if (!header(client, "200 OK", asset.type, state.st_size, extra) || head) return;
  std::array<char, 65536> buffer;
  auto remaining = state.st_size;
  while (remaining > 0) {
    const auto size = read(file.fd, buffer.data(), std::min<off_t>(remaining, buffer.size()));
    if (size < 0 && errno == EINTR) continue;
    if (size <= 0 || !send_all(client, {buffer.data(), static_cast<std::size_t>(size)})) return;
    remaining -= size;
  }
}

void handle(int client, const Server &server) {
  std::array<char, 8192> buffer;
  std::size_t length = 0;
  while (length < buffer.size()) {
    const auto next = recv(client, buffer.data() + length, buffer.size() - length, 0);
    if (next < 0 && errno == EINTR) continue;
    if (next <= 0) return;
    length += next;
    const std::string_view bytes(buffer.data(), length);
    const auto end = bytes.find("\r\n\r\n");
    if (end == std::string_view::npos) continue;
    Request request{};
    if (!parse(bytes.substr(0, end + 4), request)) return error(client, "400 Bad Request");
    const bool head = request.method == "HEAD";
    if (request.host != server.host && request.host != server.localhost)
      return error(client, "403 Forbidden", head);
    if (request.method != "GET" && !head)
      return error(client, "405 Method Not Allowed", false, "Allow: GET, HEAD\r\n");
    if (request.path == snapshot.path)
      return send_file(client, request, snapshot, server.snapshots.fd);
    if (request.path == "/" || request.path == "/?live")
      return send_file(client, request, page, server.assets.fd);
    for (const auto &asset : assets)
      if (request.path == asset.path) return send_file(client, request, asset, server.assets.fd);
    return error(client, "404 Not Found", head);
  }
  error(client, "431 Request Header Fields Too Large");
}

[[noreturn]] void serve(const Server &server) {
  while (true) {
    const Descriptor client(accept4(server.listener.fd, nullptr, nullptr, SOCK_CLOEXEC));
    if (client.fd < 0) {
      if (errno == EINTR || errno == ECONNABORTED) continue;
      std::cerr << "viewport_serve: could not accept a connection\n";
      std::exit(1);
    }
    // A preconnected browser socket can wait for its request without blocking other clients.
    const timeval timeout{5, 0};
    if (setsockopt(client.fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0 &&
        setsockopt(client.fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) == 0)
      handle(client.fd, server);
  }
}
}  // namespace

int main(int argc, char **argv) {
  if (argc != 2) {
    std::cerr << "Usage: viewport_serve SNAPSHOT_DIRECTORY\n";
    return 2;
  }
  try {
    const auto server = std::make_shared<const Server>(argv[1]);
    for (int i = 0; i < 7; ++i) std::thread([server] { serve(*server); }).detach();
    std::cout << "http://" << server->host << "/?live" << std::endl;
    serve(*server);
  } catch (const std::exception &e) {
    std::cerr << "viewport_serve: " << e.what() << '\n';
    return 1;
  }
}
