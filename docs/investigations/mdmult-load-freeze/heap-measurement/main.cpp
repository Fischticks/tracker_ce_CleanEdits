#include "PsynLoader_host.cpp"
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/mman.h>
extern "C" void* __real_malloc(size_t); extern "C" void __real_free(void*); extern "C" void* __real_realloc(void*,size_t);
static size_t g_live, g_peak, g_big, g_n; static bool g_on=true;
static size_t chunk(size_t n){ size_t c=(n+4+7)&~size_t(7); return c<16?16:c; }   // newlib-nano style cost
static void add(size_t c){g_live+=c; if(g_live>g_peak)g_peak=g_live;}
extern "C" void* __wrap_malloc(size_t n){ auto* p=(size_t*)__real_malloc(n+8); if(!p)return 0; p[0]=chunk(n); p[1]=n; add(p[0]); if(n>g_big)g_big=n; g_n++; return p+2; }
extern "C" void __wrap_free(void* v){ if(!v)return; auto* p=(size_t*)v-2; g_live-=p[0]; __real_free(p); }
extern "C" void* __wrap_calloc(size_t a,size_t b){ void* p=__wrap_malloc(a*b); if(p)memset(p,0,a*b); return p; }
extern "C" void* __wrap_realloc(void* v,size_t n){ if(!v)return __wrap_malloc(n); size_t old=((size_t*)v-2)[1]; void* p=__wrap_malloc(n); memcpy(p,v,old<n?old:n); __wrap_free(v); return p; }
void* operator new(size_t n){return malloc(n?n:1);} void* operator new[](size_t n){return malloc(n?n:1);}
void operator delete(void*p)noexcept{free(p);} void operator delete[](void*p)noexcept{free(p);}
void operator delete(void*p,size_t)noexcept{free(p);} void operator delete[](void*p,size_t)noexcept{free(p);}
namespace polysynth {
struct DirFs: FileSystem{ std::string root; std::vector<std::string> names;
 std::vector<std::string_view> listFiles(const std::string&,std::function<bool(const std::string&)> m,tiny_optional<int>) override{ names.clear(); DIR* d=opendir(root.c_str()); while(auto*e=readdir(d)){ if(m(e->d_name))names.push_back(e->d_name);} closedir(d); std::sort(names.begin(),names.end()); std::vector<std::string_view> v; for(auto&s:names)v.push_back(s); return v;}
 std::optional<FileHandle> open(const std::string&p,OpenOptions o) override{ if(o!=OpenOptions::kNone)return std::nullopt; auto s=p; auto k=s.find_last_of('/'); if(k!=std::string::npos)s=s.substr(k+1); FILE*f=fopen((root+"/"+s).c_str(),"rb"); if(!f)return std::nullopt; return (FileHandle)f;}
 void close(FileHandle f) override{fclose((FILE*)f);} bool write(FileHandle,std::span<const uint8_t>) override{return false;}
 int32_t read(FileHandle f,std::span<uint8_t> b) override{return fread(b.data(),1,b.size(),(FILE*)f);}
 bool seek(FileHandle f,int o) override{return fseek((FILE*)f,o,SEEK_SET)==0;} void createFolder(const std::string&) override{} };
}
using namespace polysynth;
static uint8_t* poolp; static size_t poolo;
namespace polysynth { bool registerSynthEngine(const SynthEngineDescriptor&){ return true; } }
int main(int argc,char**argv){
 poolp=(uint8_t*)mmap(0,8<<20,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
 static DirFs fs; fs.root=argv[1];
 auto reg=std::make_shared<InstrumentTypeRegistry>();
 Synth::Allocator al=[](size_t n)->void*{ n=(n+31)&~31u; void*p=poolp+poolo; poolo+=n; return p;};
 PsynLoader::scanAndRegister(fs,*reg,al,false);
 printf("firmware heap reservation: %d bytes\n",0x21E00);
 for(auto& r:s_plugins){
   std::shared_ptr<const InstrumentType> t = reg->getInstrumentType(r.typeId);
   size_t b=g_live; g_peak=g_live;
   g_big=0; g_n=0; { auto p=std::make_shared<PatchImpl>(t,nullptr);
     printf("   allocs=%zu largest=%zu sizeof(Param)=%zu\n",g_n,g_big,sizeof(Patch::Metadata::Param)); { auto&m=p->getMetadata(); printf("   flat sections=%zu:",m.layoutFlat.sections.size()); for(auto&x:m.layoutFlat.sections)printf(" %s(%zu)",x.name.c_str(),x.elements.size()); printf("\n"); }
     { size_t c=g_live; g_peak=g_live; size_t bytes=0; PatchImpl::serialize(*p,[&](std::span<const uint8_t>d){bytes+=d.size();return true;}); printf("   serialize: peak extra heap=%zu file=%zu\n",g_peak-c,bytes); }
     size_t one=g_live-b, pk=g_peak-b;
     g_peak=g_live; { auto q=std::make_shared<PatchImpl>(t,nullptr); }
     printf("%-8s preloaded=%d params=%4d  heap per patch=%6zu  peak building=%6zu  peak with 2nd copy=%6zu\n",r.header.code_name,(int)(r.pluginApi!=nullptr),(int)p->getMetadata().params.size(),one,pk,g_peak-b);
   }
   printf("          left after free=%zd\n",(ssize_t)(g_live-b));
   fflush(stdout);
 }
}
#include "PolyUtil/AudioCS.h"
int AudioCS::enterCount = 0;
void disableAudioInterrupt() {}
void enableAudioInterrupt() {}
