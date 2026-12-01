// Native V5 checkpoint framing. Included by live_restart.cpp after the
// canonical recipe and occurrence codecs.
constexpr std::string_view packed_magic = "HCPCHK5\n";
constexpr std::string_view recovery_magic = "HCPREC1\n";
constexpr std::size_t header_limit = 4096, section_limit = 128 * 1024;
constexpr std::size_t position_block = 4096, recovery_block = 256;
constexpr std::uint64_t maximum_clones = 1u << 20, maximum_positions = 1u << 30;

std::string hex_digest(llvm::SHA256 &hash) {
  constexpr auto digits = "0123456789abcdef";
  std::string result;
  result.reserve(64);
  for (auto byte : hash.final()) {
    result.push_back(digits[byte >> 4]);
    result.push_back(digits[byte & 15]);
  }
  return result;
}

void hash_bytes(llvm::SHA256 &hash, std::string_view value) {
  hash.update(llvm::StringRef(value.data(), value.size()));
}

std::string sha256(std::string_view value) {
  llvm::SHA256 hash;
  hash_bytes(hash, value);
  return hex_digest(hash);
}

class CheckpointHashBuffer : public std::streambuf {
 public:
  explicit CheckpointHashBuffer(llvm::SHA256 &hash) : hash_(hash) {
    setp(buffer_.data(), buffer_.data() + buffer_.size());
  }

 private:
  int sync() override {
    hash_bytes(hash_, std::string_view(pbase(), std::size_t(pptr() - pbase())));
    setp(buffer_.data(), buffer_.data() + buffer_.size());
    return 0;
  }
  int_type overflow(int_type next) override {
    sync();
    if (!traits_type::eq_int_type(next, traits_type::eof())) sputc(traits_type::to_char_type(next));
    return traits_type::not_eof(next);
  }
  llvm::SHA256 &hash_;
  std::array<char,4096> buffer_{};
};

std::string hash_json(const Json &value) {
  llvm::SHA256 hash;
  CheckpointHashBuffer buffer(hash);
  std::ostream output(&buffer);
  Json::to_cbor(value, output);
  output.flush();
  return hex_digest(hash);
}

std::string digest_value(const Json &value) {
  const auto s = value.get<std::string>();
  if (s.size() != 64 || s.find_first_not_of("0123456789abcdef") != std::string::npos)
    throw UsageError("invalid packed checkpoint digest");
  return s;
}

Json template_manifest(const RetainedRestart &saved, const warm::Bundle &recipe,
                       const Json &pins) {
  const bool composed=recipe.recipe_version==3;
  if (composed != saved.composed() ||
      (composed ? !recipe.contacts.empty() :
          recipe.recipe_version!=2 || !recipe.focal_fields.empty()))
    throw UsageError("packed checkpoint requires a structural population recipe");
  return {{"schema","hcp.retained.shared-template"},{"version",1},
      {"catalogue",pin(saved.catalogue)},{"recipe",pin(saved.recipe)},
      {"position_order",position_order},
      {"rollup",{{"recipe_version",recipe.recipe_version},
                 {"memberships",composed ? "represented-composition" : "exposed-and-owning"},
                 {"space","instance-defined-v1"}}},
      {"structure_cbor_sha256",hash_json(structure(recipe))},
      {"ordered_selectors_sha256",hash_json(selector_keys(object_selectors(recipe)))},
      {"tool_revision_pins_sha256",hash_json(pins)}};
}

std::string packed_binding_digest(const std::vector<assembly::PreparedRestartPosition> &rows,
                                  const std::vector<PackedOccurrence> &selection,
                                  const std::optional<std::vector<PackedOccurrence>> &disclosed) {
  llvm::SHA256 hash;
  if (disclosed) {
    hash_bytes(hash,"hcp.retained.composed-packed-bindings.v1\n");
    for (const auto &row : *disclosed)
      hash.update(llvm::ArrayRef<std::uint8_t>(Json::to_cbor({row.id.entry,row.id.path,row.node})));
    hash_bytes(hash,"\npositions\n");
  } else {
    hash_bytes(hash,"hcp.retained.packed-bindings.v2\n");
  }
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const auto &b = rows[i];
    hash.update(llvm::ArrayRef<std::uint8_t>(Json::to_cbor(
        {b.occurrence.entry,b.occurrence.path,warm::key(b.definition.object),
         b.definition.revision.str(),selection[i].node,b.units})));
  }
  return hex_digest(hash);
}

void append_le(std::string &bytes, std::uint64_t value, std::size_t width) {
  for (std::size_t i = 0; i < width; ++i)
    bytes.push_back(static_cast<char>((value >> (8 * i)) & 255));
}

std::uint64_t take_le(std::string_view &bytes, std::size_t width) {
  if (bytes.size() < width) throw UsageError("truncated packed checkpoint");
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < width; ++i)
    value |= std::uint64_t(static_cast<unsigned char>(bytes[i])) << (8 * i);
  bytes.remove_prefix(width);
  return value;
}

template <typename To, typename From>
To checkpoint_bits(From value) {
  static_assert(sizeof(To) == sizeof(From));
  To bits;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

double widen_checkpoint_float(std::uint32_t bits) {
  constexpr auto fraction = 0x007fffffU;
  if (!(bits & 0x7f800000U) && (bits & fraction)) {
    const auto magnitude = std::ldexp(double(bits & fraction), -149);
    return (bits & 0x80000000U) ? -magnitude : magnitude;
  }
  return double(checkpoint_bits<float>(bits));
}

std::string read_bytes(std::istream &input, std::size_t count) {
  std::string data(count, '\0');
  if (count && !input.read(data.data(), std::streamsize(count)))
    throw UsageError("truncated packed checkpoint");
  return data;
}

std::size_t read_length(std::istream &input, std::size_t maximum) {
  const auto data = read_bytes(input, 4);
  std::string_view bytes(data);
  const auto length = take_le(bytes, 4);
  if (!length || length > maximum) throw UsageError("invalid packed checkpoint section size");
  return std::size_t(length);
}

std::uint64_t unsigned_count(const Json &value, std::uint64_t limit) {
  if (!value.is_number_unsigned() || value.get<std::uint64_t>() > limit)
    throw UsageError("invalid packed checkpoint count");
  return value.get<std::uint64_t>();
}

auto checkpoint_object(const std::filesystem::path &instance, std::string_view digest,
                       bool recovery_data) {
  return instance.parent_path() /
      ("hcp-template-" + std::string(digest) + (recovery_data ? ".recovery" : ".json"));
}

// The digest covers the exact header bytes; the header names the digest of
// the ordered section bytes. This also binds the frame, tick and precision.
template <class Produce, class Sink>
void encode_record(std::string_view magic, Json header, const Produce &payload, const Sink &out) {
  llvm::SHA256 hash;
  payload([&](std::string_view bytes) { hash_bytes(hash, bytes); });
  header["payload_sha256"] = hex_digest(hash);
  const auto data = header.dump();
  if (data.size() > header_limit) throw UsageError("packed checkpoint header exceeds its limit");
  std::string prefix(magic);
  append_le(prefix, data.size(), 4);
  out(prefix);
  out(data);
  out(sha256(data));
  payload(out);
}

Json read_header(std::istream &input) {
  const auto size = read_length(input, header_limit);
  const auto header = read_bytes(input, size);
  if (read_bytes(input, 64) != sha256(header)) throw UsageError("packed checkpoint header checksum differs");
  return Json::parse(header);
}

void verify_payload(std::istream &input, llvm::SHA256 &hash, const Json &header) {
  if (input.peek() != std::char_traits<char>::eof() || input.bad())
    throw UsageError("packed checkpoint has trailing data");
  if (hex_digest(hash) != digest_value(header.at("payload_sha256")))
    throw UsageError("packed checkpoint payload checksum differs");
}

class CheckpointDirectory {
 public:
  explicit CheckpointDirectory(const std::filesystem::path &path)
      : fd_(::open(path.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC)) {
    if (fd_ < 0) throw UsageError("checkpoint directory could not be opened");
  }
  ~CheckpointDirectory() { ::close(fd_); }
  CheckpointDirectory(const CheckpointDirectory &) = delete;
  CheckpointDirectory &operator=(const CheckpointDirectory &) = delete;
  int get() const { return fd_; }
 private:
  int fd_;
};

template <class Produce>
CheckpointSave publish_checkpoint_file(const std::filesystem::path &path, const Produce &produce, bool immutable) {
  const auto matches = [&] {
    std::ifstream existing(path, std::ios::binary);
    if (!existing) throw UsageError("shared checkpoint file is unavailable");
    produce([&](std::string_view bytes) {
      if (read_bytes(existing, bytes.size()) != bytes)
        throw UsageError("shared checkpoint file differs from its contents");
    });
    if (existing.peek() != std::char_traits<char>::eof() || existing.bad())
      throw UsageError("shared checkpoint file has trailing data");
  };
  if (immutable && std::filesystem::exists(path)) {
    matches();
    return CheckpointSave::Saved;
  }
  const CheckpointDirectory directory(path.has_parent_path() ? path.parent_path() : ".");
  const auto target = path.filename().string();
  static std::atomic<std::uint64_t> serial{0};
  std::string name;
  int fd;
  do {
    name = ".hcp-checkpoint-" + std::to_string(::getpid()) + "-" + std::to_string(serial++);
    fd = ::openat(directory.get(), name.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
  } while (fd < 0 && errno == EEXIST);
  if (fd < 0) throw UsageError("checkpoint temporary file could not be created");
  auto *file = ::fdopen(fd, "wb");
  if (!file) {
    ::close(fd);
    ::unlinkat(directory.get(), name.c_str(), 0);
    throw UsageError("checkpoint temporary file could not be opened");
  }
  try {
    produce([&](std::string_view bytes) {
      if (::fwrite(bytes.data(), 1, bytes.size(), file) != bytes.size())
        throw UsageError("packed checkpoint could not be written");
    });
    if (::fflush(file) != 0 || ::fsync(fd) != 0)
      throw UsageError("packed checkpoint could not be sealed");
    if (::fclose(std::exchange(file, nullptr)) != 0)
      throw UsageError("packed checkpoint could not be closed");
    if (immutable) {
      if (::linkat(directory.get(), name.c_str(), directory.get(), target.c_str(), 0) != 0) {
        if (errno != EEXIST) throw UsageError("shared checkpoint file could not be published");
        matches();
      }
      ::unlinkat(directory.get(), name.c_str(), 0);
    } else if (::renameat(directory.get(), name.c_str(), directory.get(), target.c_str()) != 0) {
      throw UsageError("checkpoint could not be replaced");
    }
    if (::fsync(directory.get()) != 0) {
      if (immutable) throw UsageError("shared checkpoint directory could not be synced");
      return CheckpointSave::VisibleDurabilityUnconfirmed;
    }
    return CheckpointSave::Saved;
  } catch (...) {
    if (file) ::fclose(file);
    ::unlinkat(directory.get(), name.c_str(), 0);
    throw;
  }
}

template <class Sink>
void recovery_payload(const RetainedRestart &saved, const Sink &out) {
  auto part = Json::array();
  const auto flush = [&] {
    const auto data = part.dump();
    if (data.size() > section_limit) throw UsageError("checkpoint recovery fragment exceeds its limit");
    std::string length;
    append_le(length, data.size(), 4);
    out(length);
    out(data);
    part.clear();
  };
  for (const auto &selector : saved.packed->selectors) {
    part.push_back(selector_key(selector));
    if (part.size() == recovery_block) flush();
  }
  if (!part.empty()) flush();
  for (const auto &[key,value] : saved.revisions.items()) {
    part.push_back({key,value});
    if (part.size() == recovery_block) flush();
  }
  if (!part.empty()) flush();
}

void decode_recovery(RetainedRestart &saved) {
  if (!saved.packed) return;
  const auto &packed = *saved.packed;
  std::ifstream input(packed.recovery, std::ios::binary);
  if (!input) throw UsageError("packed checkpoint recovery is required for a fresh warm store");
  if (read_bytes(input, recovery_magic.size()) != recovery_magic)
    throw UsageError("invalid packed checkpoint recovery format");
  const auto header = read_header(input);
  if (header.at("template_sha256") != sha256(packed.manifest.dump() + "\n"))
    throw UsageError("packed checkpoint recovery differs from its template");
  const auto count = unsigned_count(header.at("selectors"), maximum_positions);
  const auto tools = unsigned_count(header.at("tools"), maximum_positions);
  if (!count || !tools) throw UsageError("empty packed checkpoint recovery");
  llvm::SHA256 hash;
  std::vector<warm::ObjectKey> selectors;
  auto revisions = Json::object();
  for (bool tool : {false, true}) {
    for (std::uint64_t start = 0, total = tool ? tools : count; start < total; start += recovery_block) {
      const auto length = read_bytes(input, 4);
      std::string_view framed(length);
      const auto size = take_le(framed, 4);
      if (!size || size > section_limit) throw UsageError("invalid checkpoint recovery fragment size");
      const auto data = read_bytes(input, std::size_t(size));
      hash_bytes(hash, length);
      hash_bytes(hash, data);
      const auto rows = Json::parse(data);
      if (!rows.is_array() || rows.size() != std::min<std::uint64_t>(recovery_block, total-start))
        throw UsageError("invalid checkpoint recovery fragment count");
      for (const auto &row : rows) {
        if (!tool) {
          const auto address = codec::decode_token_id(row.get<std::string>());
          if (!address || row != warm::address_text(*address))
            throw UsageError("invalid checkpoint object selector");
          selectors.push_back({{},*address});
        } else {
          if (!row.is_array() || row.size() != 2) throw UsageError("invalid checkpoint revision row");
          const auto key = warm::key(public_object(row[0]));
          if (row[0] != key || revisions.contains(key)) throw UsageError("invalid checkpoint revision key");
          revisions[key] = uuid(row[1]).str();
        }
      }
    }
  }
  verify_payload(input, hash, header);
  if (hash_json(selector_keys(selectors)) != packed.manifest.at("ordered_selectors_sha256") ||
      hash_json(revisions) != packed.manifest.at("tool_revision_pins_sha256"))
    throw UsageError("packed checkpoint recovery content differs from its template");
  saved.packed->selectors = std::move(selectors);
  saved.revisions = std::move(revisions);
}

void validate_packed_space(const std::vector<assembly::ScaleBinding> &space) {
  if (space.empty()) throw UsageError("packed checkpoint has no defined space");
  for (std::size_t i=0; i<space.size(); ++i) {
    const auto &binding = space[i];
    const auto &node = binding.node;
    const auto role = int(node.role);
    if (node.parent < -1 || (node.parent >= 0 && std::size_t(node.parent) >= i) ||
        (node.parent == -1) != (node.role == assembly::ScaleRole::Root) ||
        role < int(assembly::ScaleRole::Root) || role > int(assembly::ScaleRole::NamingEquivalent) ||
        !std::isfinite(binding.units) || !(binding.units > 0))
      throw UsageError("invalid packed checkpoint space binding");
  }
}

RetainedRestart read_packed_checkpoint(std::istream &input, const std::filesystem::path &path) {
  const auto header = read_header(input);
  if (header.at("schema") != schema || header.at("version") != 5 ||
      header.at("position_order") != position_order)
    throw UsageError("unsupported packed checkpoint version");
  const auto template_digest = digest_value(header.at("template_sha256"));
  std::ifstream shared(checkpoint_object(path, template_digest, false), std::ios::binary | std::ios::ate);
  if (!shared) throw UsageError("shared checkpoint template is unavailable");
  const auto manifest_size = shared.tellg();
  if (manifest_size <= 0 || manifest_size > std::streamoff(header_limit))
    throw UsageError("invalid shared checkpoint template size");
  shared.seekg(0);
  const auto text = read_bytes(shared, std::size_t(manifest_size));
  if (sha256(text) != template_digest) throw UsageError("shared checkpoint template checksum differs");
  auto manifest = Json::parse(text);
  if (manifest.at("schema") != "hcp.retained.shared-template" || manifest.at("version") != 1 ||
      manifest.at("position_order") != position_order || manifest.dump() + "\n" != text)
    throw UsageError("unsupported shared checkpoint template");
  const auto recipe_version=manifest.at("rollup").at("recipe_version");
  if (recipe_version!=2 && recipe_version!=3)
    throw UsageError("unsupported checkpoint recipe version");
  const bool composed=recipe_version==3;
  RetainedRestart out;
  out.study = uuid(header.at("study"));
  out.catalogue = pin(manifest.at("catalogue"));
  out.recipe = pin(manifest.at("recipe"));
  out.tick = unsigned_count(header.at("saved_tick"), UINT64_MAX);
  if (!header.at("dt").is_number()) throw UsageError("invalid restart timestep");
  out.dt = header.at("dt").get<double>();
  if (!(out.dt > 0 && std::isnormal(out.dt))) throw UsageError("invalid restart timestep");
  const auto exposure = header.at("exposure");
  if (exposure != "aggregate" && exposure != "parts" && exposure != "explicit")
    throw UsageError("invalid restart exposure");
  out.exposure = exposure == "parts" ? warm::Exposure::Parts : warm::Exposure::Aggregate;
  out.state.frame = coordinates(header.at("frame"));
  if (std::any_of(out.state.frame.begin(), out.state.frame.end(), [](double x) {return !std::isfinite(x);}))
    throw UsageError("invalid packed checkpoint frame");
  const auto precision = header.at("precision");
  if (precision != "fp32" && precision != "fp64") throw UsageError("unsupported checkpoint precision");
  const bool wide = precision == "fp64";
  const auto width = wide ? sizeof(double) : sizeof(float);
  const auto slots = unsigned_count(header.at("insertion_slots"), maximum_clones);
  const auto clones = unsigned_count(header.at("clones"), slots);
  const auto count = unsigned_count(header.at("rows"), maximum_positions);
  const auto space_count = unsigned_count(header.at("space_rows"), maximum_positions);
  if (composed != header.contains("parts_rows") ||
      (composed && (exposure!="explicit" || slots || clones ||
          out.catalogue.selection!=out.recipe.selection || out.catalogue.revision!=out.recipe.revision)))
    throw UsageError("invalid composed checkpoint framing");
  const auto parts_count=composed ? unsigned_count(header.at("parts_rows"),maximum_positions) : 0;
  if (!count) throw UsageError("restart positions are missing");
  out.population.emplace(RetainedPopulationRestart{slots,{}});
  out.compact.emplace(CompactRestartPositions{digest_value(header.at("bindings_sha256")),{}});
  out.packed.emplace(PackedRestartTemplate{std::move(manifest),checkpoint_object(path, template_digest, true),
      wide,{},{},{},{}});
  llvm::SHA256 hash;
  auto &space = out.packed->space;
  auto &active = out.packed->active;
  const auto read_section = [&](std::size_t size) {
    auto bytes = read_bytes(input,size);
    hash_bytes(hash,bytes);
    return bytes;
  };
  for (std::uint64_t i=0; i<space_count; ++i) {
    const auto section = read_section(13);
    std::string_view bytes(section);
    const auto parent = take_le(bytes,4), role = take_le(bytes,1);
    const auto units = checkpoint_bits<double>(take_le(bytes,8));
    if (parent > i || role > std::uint64_t(assembly::ScaleRole::NamingEquivalent))
      throw UsageError("invalid packed checkpoint space binding");
    space.push_back({{nullptr,int(parent)-1,assembly::ScaleRole(role)},units});
  }
  validate_packed_space(space);
  const auto read_selection=[&](std::uint64_t rows,std::vector<PackedOccurrence> &selection) {
    for (std::uint64_t i=0; i<rows; ++i) {
      const auto header = read_section(16);
      std::string_view bytes(header);
      PackedOccurrence selected;
      selected.id.entry = take_le(bytes,8);
      selected.node = std::uint32_t(take_le(bytes,4));
      const auto depth = take_le(bytes,4);
      if (selected.node >= space.size() || depth > (section_limit-16)/4)
        throw UsageError("invalid packed checkpoint occurrence row");
      const auto path = read_section(std::size_t(depth)*4);
      bytes = path;
      for (std::uint64_t ordinal=0; ordinal<depth; ++ordinal)
        selected.id.path.push_back(std::uint32_t(take_le(bytes,4)));
      if (!selection.empty() && !(selection.back().id < selected.id))
        throw UsageError("packed checkpoint occurrences are not in canonical order");
      selection.push_back(std::move(selected));
    }
  };
  if (exposure=="explicit") read_selection(count,active);
  if (composed) read_selection(parts_count,out.packed->disclosed.emplace());
  auto &clone_rows = out.population->clones;
  auto &xyz = out.compact->xyz;
  for (bool positions : {false, true}) {
    const auto total = positions ? count : clones;
    const auto bytes_per_row = positions ? 3 * width : 16;
    for (std::uint64_t start = 0; start < total; start += position_block) {
      const auto filled = std::min<std::uint64_t>(position_block, total - start);
      const auto section = read_section(std::size_t(filled) * bytes_per_row);
      std::string_view bytes(section);
      for (std::uint64_t row = 0; row < filled; ++row) {
        if (!positions) {
          const auto entry = take_le(bytes, 8), original = take_le(bytes, 8);
          if (!clone_rows.empty() && clone_rows.back().entry >= entry)
            throw UsageError("invalid restart clone mapping");
          clone_rows.push_back({entry,original});
        } else {
          field::FrameAnchor point;
          for (auto &value : point) {
            const auto bits = take_le(bytes, width);
            value = wide ? checkpoint_bits<double>(bits)
                         : widen_checkpoint_float(std::uint32_t(bits));
            if (!std::isfinite(value)) throw UsageError("packed checkpoint position is nonfinite");
          }
          xyz.push_back(point);
        }
      }
    }
  }
  verify_payload(input, hash, header);
  return out;
}

CheckpointSave write_packed_checkpoint(const std::filesystem::path &path, const RetainedRestart &saved,
    const warm::Bundle &recipe, const std::string &bindings_digest,
    const std::vector<std::array<std::uint64_t,3>> &xyz, std::uint64_t tick, double dt) {
  static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<double>::is_iec559);
  const auto &population = *saved.population;
  const auto &packed = *saved.packed;
  if (population.insertion_slots > maximum_clones || population.clones.size() > population.insertion_slots ||
      xyz.size() > maximum_positions || packed.space.size() > maximum_positions ||
      !std::isnormal(dt) || dt <= 0)
    throw UsageError("invalid packed checkpoint dimensions or timestep");
  if (packed.disclosed && (packed.disclosed->size()>maximum_positions ||
      packed.active.size()!=xyz.size() || population.insertion_slots || !population.clones.empty()))
    throw UsageError("invalid composed checkpoint dimensions");
  if (std::any_of(saved.state.frame.begin(), saved.state.frame.end(), [](double x) {return !std::isfinite(x);}))
    throw UsageError("invalid packed checkpoint frame");
  const auto manifest = template_manifest(saved, recipe, saved.revisions).dump() + "\n";
  const auto digest = sha256(manifest);
  if (manifest.size() > header_limit) throw UsageError("shared checkpoint template exceeds its limit");
  publish_checkpoint_file(checkpoint_object(path, digest, false),
      [&](const auto &out) { out(manifest); }, true);
  publish_checkpoint_file(checkpoint_object(path, digest, true), [&](const auto &out) {
    encode_record(recovery_magic, {{"template_sha256",digest},{"selectors",packed.selectors.size()},
        {"tools",saved.revisions.size()}},
        [&](const auto &sink) { recovery_payload(saved, sink); }, out);
  }, true);
  const auto payload = [&](const auto &out) {
    std::string block;
    block.reserve(position_block * 3 * sizeof(double));
    const auto flush = [&] { if (!block.empty()) { out(block); block.clear(); } };
    for (const auto &binding : packed.space) {
      if (block.size() + 13 > section_limit) flush();
      append_le(block,std::uint64_t(std::int64_t(binding.node.parent)+1),4);
      append_le(block,std::uint64_t(binding.node.role),1);
      append_le(block,checkpoint_bits<std::uint64_t>(binding.units),8);
    }
    const auto append_selection=[&](const auto &selection) {
      for (const auto &selected : selection) {
        if (selected.id.path.size() > (section_limit-16)/4)
          throw UsageError("packed checkpoint occurrence path exceeds the section limit");
        if (block.size() + 16 + 4*selected.id.path.size() > section_limit) flush();
        append_le(block,selected.id.entry,8);
        append_le(block,selected.node,4);
        append_le(block,selected.id.path.size(),4);
        for (auto ordinal : selected.id.path) append_le(block,ordinal,4);
      }
    };
    append_selection(packed.active);
    if (packed.disclosed) append_selection(*packed.disclosed);
    flush();
    for (std::size_t i = 0; i < population.clones.size(); ++i) {
      const auto &clone = population.clones[i];
      append_le(block, clone.entry, 8);
      append_le(block, clone.template_entry, 8);
      if ((i+1) % position_block == 0) { out(block); block.clear(); }
    }
    if (!block.empty()) { out(block); block.clear(); }
    for (std::size_t i = 0; i < xyz.size(); ++i) {
      for (auto bits : xyz[i]) append_le(block, bits, packed.wide ? 8 : 4);
      if ((i+1) % position_block == 0) { out(block); block.clear(); }
    }
    if (!block.empty()) out(block);
  };
  return publish_checkpoint_file(path, [&](const auto &out) {
    Json header={{"schema",schema},{"version",5},{"template_sha256",digest},
        {"study",saved.study.str()},{"frame",saved.state.frame},{"saved_tick",tick},{"dt",dt},
        {"exposure",!packed.active.empty() ? "explicit" :
            saved.exposure == warm::Exposure::Parts ? "parts" : "aggregate"},
        {"position_order",position_order},{"insertion_slots",population.insertion_slots},
        {"space_rows",packed.space.size()},{"clones",population.clones.size()},
        {"rows",xyz.size()},{"precision",packed.wide ? "fp64" : "fp32"},
        {"bindings_sha256",bindings_digest}};
    if (packed.disclosed) header["parts_rows"]=packed.disclosed->size();
    encode_record(packed_magic,std::move(header),payload,out);
  }, false);
}
