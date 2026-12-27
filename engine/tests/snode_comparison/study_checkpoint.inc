// Private Phase 4 framing around the ordinary packed position codec.
// The inner bytes alone do not grant permission to omit any entry.
namespace comparison::cost {
namespace study {
namespace fs=std::filesystem;
constexpr std::string_view magic="HCP-SNODE-STUDY-1\n";
constexpr std::string_view packed_magic="HCPCHK5\n";
constexpr std::size_t digest_size=64;

std::string binding(const warm::Bundle &pin) {
  return std::string(pin.owner.str()+" "+pin.ref.selection.str()+" "+pin.ref.revision.str())+"\n";
}
std::string dimensions(std::size_t count) {
  return std::to_string(count)+" "+std::to_string((count+7)/8)+"\n";
}
std::string encode(const warm::Bundle &pin,const std::set<Count> &present) {
  std::string mask((pin.selections.size()+7)/8,'\0');
  std::size_t found=0;
  for (std::size_t i=0;i<pin.selections.size();++i) {
    if (!present.count(pin.selections[i].entry)) continue;
    mask[i/8]|=char(1u<<(i%8));
    ++found;
  }
  require(found && found==present.size(),"unknown or empty study membership");
  return mask;
}

std::set<Count> decode(const warm::Bundle &pin,std::string_view mask) {
  auto n=pin.selections.size();
  require(n && mask.size()==(n+7)/8,"study bitmap length");
  if (n%8) require(!(static_cast<unsigned char>(mask.back())>>(n%8)),"study bitmap padding");
  std::set<Count> present;
  for (std::size_t i=0;i<n;++i)
    if (mask[i/8] & (1u<<(i%8))) present.insert(pin.selections[i].entry);
  require(!present.empty(),"empty study membership");
  return present;
}

// The existing packed reader and writer take paths. Isolate their
// temporary files and publish only the unchanged manifest and study.
struct Scratch {
  fs::path dir;
  explicit Scratch(const fs::path &parent) {
    auto pattern=(parent/".snode-XXXXXX").string();
    require(::mkdtemp(pattern.data()),"study scratch directory");
    dir=pattern;
  }
  ~Scratch() {
    std::error_code ignored;
    fs::remove_all(dir,ignored);
  }
};
std::string contents(const fs::path &path) {
  std::ifstream file(path,std::ios::binary);
  require(bool(file),"missing study file");
  std::string bytes{std::istreambuf_iterator<char>(file),{}};
  require(!file.bad() && !bytes.empty(),"empty study file");
  return bytes;
}
void write_private(const fs::path &path,std::string_view bytes) {
  auto fd=::open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);
  require(fd>=0,"create study file");
  while (!bytes.empty()) {
    auto n=::write(fd,bytes.data(),bytes.size());
    if (n<=0) break;
    bytes.remove_prefix(n);
  }
  bool sealed=bytes.empty() && ::fsync(fd)==0;
  require(::close(fd)==0 && sealed,"seal study file");
}
std::string manifest_name(const std::string &digest) {
  require(digest.size()==digest_size &&
          digest.find_first_not_of("0123456789abcdef")==std::string::npos,"study manifest digest");
  return "hcp-template-"+digest+".json";
}

// The ordinary encoder needs a complete disclosure projection. Give it
// an aggregate placeholder for each absent entry. Such entries have no
// disclosures, no poses and no role in the live solver.
assembly::ActiveAssembly projection(const warm::Bundle &pin,const Input &live) {
  std::map<Count,const warm::Selection *> uses;
  for (auto &use:live.bundle.selections)
    require(uses.emplace(use.entry,&use).second,"duplicate study entry");
  auto selections=pin.selections;
  for (auto &use:selections) {
    auto it=uses.find(use.entry);
    if (it==uses.end()) use={use.entry,warm::Exposure::Aggregate,{}};
    else use=*it->second;
  }
  auto source=assembly::ActiveAssembly::assemble(pin,pin.owner,false);
  auto result=source.select_composed(std::move(selections));
  result.require_complete_composed_cover();
  return result;
}

template<class Rows>
void validate(const assembly::ActiveAssembly &view,const std::set<Count> &present,
              const Rows &poses) {
  std::size_t expected=0;
  for (std::size_t i=0;i<view.projected_occurrence_count();++i) {
    auto row=view.projected_occurrence(i);
    if (!row.active || !present.count(row.key.source.entry)) continue;
    ++expected;
    require(poses.count(row.key.source),"missing required study pose");
  }
  require(expected==poses.size(),"unexpected study pose");
}
} // namespace study

void save_study(const Input &in,const warm::Bundle &pin,const State &snapshot,const std::string &path) {
  using namespace study;
  fs::path target(path);
  require(target.filename().string().rfind("hcp-template-",0)!=0,"reserved study name");
  auto parent=target.has_parent_path() ? target.parent_path() : fs::path(".");
  std::set<Count> present;
  for (auto &use:in.bundle.selections) present.insert(use.entry);
  auto mask=encode(pin,present);
  auto view=projection(pin,in);
  validate(view,present,snapshot.bodies);
  Scratch tmp(parent);
  auto payload=tmp.dir/"positions";
  write_capture(view,pin,snapshot,payload.string());
  auto saved=viewport::read_retained_restart(payload.string());
  auto digest=picosha2::hash256_hex_string(saved.packed->manifest.dump()+"\n");
  auto name=manifest_name(digest);
  auto record=std::string(magic)+binding(pin)+digest+"\n"+dimensions(pin.selections.size())+
              mask+contents(payload);
  record+=picosha2::hash256_hex_string(record);
  auto staged=tmp.dir/"study";
  write_private(staged,record);
  // No replacement even if another writer won after the command check.
  if (fs::exists(parent/name))
    require(contents(parent/name)==contents(tmp.dir/name),"different study manifest");
  else fs::create_hard_link(tmp.dir/name,parent/name);
  fs::create_hard_link(staged,target);
  auto fd=::open(parent.c_str(),O_DIRECTORY|O_RDONLY|O_CLOEXEC);
  bool synced=fd>=0 && ::fsync(fd)==0;
  if (fd>=0) ::close(fd);
  require(synced,"study visible, durability unconfirmed");
  std::cout<<"study version=1 bitmap="<<mask.size()<<" present="<<present.size()<<std::endl;
}

Input reopen_study(const Input &pin,const std::string &path) {
  using namespace study;
  std::ifstream input(path,std::ios::binary);
  std::string prefix(packed_magic.size(),'\0');
  require(bool(input.read(prefix.data(),prefix.size())),"missing or truncated checkpoint");
  if (prefix==packed_magic) return receive_composed(pin,path);
  std::string bytes=prefix;
  bytes.append(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
  require(!input.bad(),"study read");
  std::string_view data(bytes);
  require(data.size()>digest_size && data.substr(0,magic.size())==magic,"unsupported study version");
  auto hash=data.substr(data.size()-digest_size);
  data.remove_suffix(digest_size);
  require(hash==picosha2::hash256_hex_string(data.begin(),data.end()),"study integrity");
  data.remove_prefix(magic.size());
  auto match=[&](const std::string &value,const char *reason) {
    require(data.substr(0,value.size())==value,reason);
    data.remove_prefix(value.size());
  };
  match(binding(pin.bundle),"study reference mismatch");
  std::string digest(data.substr(0,digest_size));
  auto name=manifest_name(digest);
  match(digest+"\n","study manifest header");
  auto count=pin.bundle.selections.size(),length=(count+7)/8;
  match(dimensions(count),"study bitmap length");
  require(data.size()>=length && data.substr(length,packed_magic.size())==packed_magic,
          "missing or malformed study bitmap");
  auto present=decode(pin.bundle,data.substr(0,length));
  data.remove_prefix(length);

  Scratch tmp(fs::temp_directory_path());
  auto manifest=fs::path(path).parent_path()/name;
  // Mirror the packed reader's shared template bound before copying.
  require(fs::file_size(manifest)<=4096,"study manifest size");
  fs::copy_file(manifest,tmp.dir/name);
  write_private(tmp.dir/"positions",data);
  auto saved=viewport::read_retained_restart((tmp.dir/"positions").string());
  auto live=reconstruct(pin,saved,&present);
  validate(projection(pin.bundle,live),present,live.pose);
  std::cout<<"study version=1 bitmap="<<length<<" present="<<present.size()
           <<" absent="<<count-present.size()<<std::endl;
  return live;
}
} // namespace comparison::cost
