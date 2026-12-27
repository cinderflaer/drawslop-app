// The shaders, compiled once per version of the app and kept in shaders.bin next to the drawings: compiling all of them takes some 12 s of one core, reading
// them a few ms. What is not in the file is compiled on several cores while the window is there already. First `first`: what every frame needs; then the brushes.
#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <deque>
#include <atomic>
API int64_t ds_datadir(uint8_t*o,size_t n);
static uint64_t shadeKey(const std::string&s,const char*e,const char*t){uint64_t h=1469598103934665603ull;auto eat=[&](const char*p,size_t n){for(size_t i=0;i<n;i++)h=(h^(uint8_t)p[i])*1099511628211ull;h=(h^255)*1099511628211ull;};eat(s.data(),s.size());eat(e,strlen(e));eat(t,strlen(t));eat(D3DCOMPILER_DLL_A,strlen(D3DCOMPILER_DLL_A));return h;}
static uint64_t shadeSum(const std::string&b){uint64_t h=1469598103934665603ull;for(char c:b)h=(h^(uint8_t)c)*1099511628211ull;return h;}
// Never taken down: threads may still be compiling when the app closes.
static auto&shadeKept=*new std::map<uint64_t,std::string>;static auto&shadeUsed=*new std::map<uint64_t,bool>;static bool shadeNew=false;static auto&shadeM=*new std::mutex;static const char SHADES[]="DSSHADE1";
static std::wstring shadeFile(){wchar_t e[MAX_PATH];if(DWORD k=GetEnvironmentVariableW(L"DS_SHADERS",e,MAX_PATH))if(k<MAX_PATH)return e;uint8_t d[1024];int64_t n=ds_datadir(d,sizeof d);return n>0?wide(d,(size_t)n)+L"/shaders.bin":L"";}
static void shadeTake(const char*m,size_t z){if(z<8||memcmp(m,SHADES,8))return;size_t i=8;while(i+20<=z){uint64_t k,h;uint32_t n;memcpy(&k,m+i,8);memcpy(&h,m+i+8,8);memcpy(&n,m+i+16,4);i+=20;if(n>z-i)break;std::string b(m+i,n);i+=n;if(shadeSum(b)!=h)break;shadeKept[k]=std::move(b);}}
/// A damaged file, or one of another version, only means that shaders are compiled again.
/// The build puts what it compiled into the program itself (tools/link.bat), so not even the first start has to.
static void shadeRead(){if(HRSRC r=FindResourceW(0,L"SHADERS",(LPCWSTR)RT_RCDATA)){HGLOBAL g=LoadResource(0,r);if(const void*m=g?LockResource(g):0)shadeTake((const char*)m,SizeofResource(0,r));}
 FILE*f=0;std::wstring p=shadeFile();if(p.empty()||_wfopen_s(&f,p.c_str(),L"rb")||!f)return;std::string b;char q[65536];size_t n;while((n=fread(q,1,sizeof q,f))>0&&b.size()<(64u<<20))b.append(q,n);fclose(f);shadeTake(b.data(),b.size());}
/// Only what this version asked for is kept. Written aside first, so that a file is whole or not there.
static void shadeWrite(){std::lock_guard<std::mutex>g(shadeM);if(!shadeNew)return;shadeNew=false;std::wstring p=shadeFile(),q=p+L".new";FILE*f=0;if(p.empty()||_wfopen_s(&f,q.c_str(),L"wb")||!f)return;bool ok=fwrite(SHADES,1,8,f)==8;for(auto&u:shadeUsed){const std::string&b=shadeKept[u.first];uint64_t h=shadeSum(b);uint32_t n=(uint32_t)b.size();ok=ok&&fwrite(&u.first,8,1,f)==1&&fwrite(&h,8,1,f)==1&&fwrite(&n,4,1,f)==1&&fwrite(b.data(),1,n,f)==n;}
 ok=!fclose(f)&&ok;if(!ok||!MoveFileExW(q.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING))DeleteFileW(q.c_str());}
/// The compiled shader, from the file or made now. May be called on any thread.
static ID3DBlob*comp(const std::string&s,const char*e,const char*t,std::string*err){uint64_t k=shadeKey(s,e,t);{std::lock_guard<std::mutex>g(shadeM);auto i=shadeKept.find(k);if(i!=shadeKept.end()){ID3DBlob*b=0;if(SUCCEEDED(D3DCreateBlob(i->second.size(),&b))){memcpy(b->GetBufferPointer(),i->second.data(),i->second.size());shadeUsed[k]=true;return b;}}}
 ID3DBlob*b=0,*x=0;HRESULT r=D3DCompile(s.data(),s.size(),"brush",0,0,e,t,D3DCOMPILE_OPTIMIZATION_LEVEL2,0,&b,&x);
 if(FAILED(r)){std::string m=x?(char*)x->GetBufferPointer():"compile failed";if(err)*err=m;else logf("shader %s: %s",e,m.c_str());SAFE(b);}else{std::lock_guard<std::mutex>g(shadeM);shadeKept[k]=std::string((char*)b->GetBufferPointer(),b->GetBufferSize());shadeUsed[k]=true;shadeNew=true;}SAFE(x);return b;}
struct Shade{std::string s;const char*e,*t;std::function<void(ID3DBlob*)>f;bool first;};static auto&shadeQ=*new std::deque<Shade>;static auto&shadeC=*new std::condition_variable;static int shadeLeft[2];static auto&shadeT=*new std::vector<std::thread>;
/// Asks for a shader; f gets it on another thread and may only make things of the device, never touch the context.
static void shade(const std::string&s,const char*e,const char*t,bool first,std::function<void(ID3DBlob*)>f){std::lock_guard<std::mutex>g(shadeM);shadeLeft[!first]++;Shade q{s,e,t,std::move(f),first};if(first)shadeQ.push_front(std::move(q));else shadeQ.push_back(std::move(q));}
static void shadeGo(){int n=std::max(1,std::min(8,(int)std::thread::hardware_concurrency()-2));for(int i=0;i<n;i++)shadeT.emplace_back([]{SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);for(;;){Shade q;{std::lock_guard<std::mutex>g(shadeM);if(shadeQ.empty())return;q=std::move(shadeQ.front());shadeQ.pop_front();}ID3DBlob*b=comp(q.s,q.e,q.t,0);if(b){q.f(b);b->Release();}{std::lock_guard<std::mutex>g(shadeM);shadeLeft[!q.first]--;}shadeC.notify_all();}});}
/// Are those of a frame (0) or all of them (1) there?
static bool shadeDone(int k){std::lock_guard<std::mutex>g(shadeM);return!shadeLeft[0]&&(!k||!shadeLeft[1]);}
static void shadeWait(int k){std::unique_lock<std::mutex>g(shadeM);shadeC.wait(g,[&]{return!shadeLeft[0]&&(!k||!shadeLeft[1]);});}
static void shadeEnd(){for(auto&t:shadeT)t.join();shadeT.clear();shadeWrite();}
