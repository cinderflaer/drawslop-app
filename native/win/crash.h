// When the app was closed unexpectedly it says so at the next start, and keeps a note: when, why as far as it knows, what somebody was doing, and where in
// the program. As native/ios/crash.h: what was going on is kept in a small file that is also memory (blackbox), which is still there when the app is gone.
// The note is in crashes.txt next to the drawings and goes nowhere.
// Closed on purpose, logging off and shutting down are no crash. An app that runs twice has two boxes; nobody else can open one that is in use.
#pragma once
#pragma warning(disable:4996 4717)
#include <psapi.h>
#include <dxgi1_4.h>
#include <csignal>
#include <ctime>
struct BlackBox{uint32_t magic;volatile LONG on,ended;volatile uint32_t code;int32_t n,mods;double from,beat;float left,gfx,used;uint64_t at,pc[48],base[48];char doing[200],ver[32];struct{uint64_t at;uint32_t size;char name[36];}mod[240];};
static BlackBox*box;static const uint32_t BOX=0xD5B0C101;enum{B_ABORT=1,B_CALL,B_CHECK};
static double unixNow(){FILETIME f;GetSystemTimeAsFileTime(&f);return((((uint64_t)f.dwHighDateTime<<32)|f.dwLowDateTime)-116444736000000000ull)/1e7;}
/// Where the program is, and who called it. Only writes to memory that is there already.
static void boxWalk(const CONTEXT*from){static CONTEXT c;c=*from;__try{for(int k=0;k<48;k++){DWORD64 b=0;box->pc[k]=c.Rip;PRUNTIME_FUNCTION f=c.Rip?RtlLookupFunctionEntry(c.Rip,&b,0):0;box->base[k]=b;box->n=k+1;if(f){void*h;DWORD64 e;RtlVirtualUnwind(UNW_FLAG_NHANDLER,b,c.Rip,f,&c,&h,&e,0);}else if(!k){c.Rip=*(DWORD64*)c.Rsp;c.Rsp+=8;}else break;if(!c.Rip)break;}}__except(EXCEPTION_EXECUTE_HANDLER){}}
static LPTOP_LEVEL_EXCEPTION_FILTER boxBefore; // the runtime's own: it still gets its turn
static void boxTook(EXCEPTION_POINTERS*e){if(box&&!InterlockedExchange(&box->ended,1)){const EXCEPTION_RECORD*r=e->ExceptionRecord;box->code=r->ExceptionCode;box->at=(r->ExceptionCode==EXCEPTION_ACCESS_VIOLATION||r->ExceptionCode==EXCEPTION_IN_PAGE_ERROR)&&r->NumberParameters>1?r->ExceptionInformation[1]:(uint64_t)r->ExceptionAddress;boxWalk(e->ContextRecord);}}
static LONG WINAPI crashed(EXCEPTION_POINTERS*e){boxTook(e);return boxBefore?boxBefore(e):EXCEPTION_CONTINUE_SEARCH;}
/// Spoiled memory never comes to the one above: Windows ends the app itself then. Only who listens before everybody else hears of it.
static LONG WINAPI boxSpoiled(EXCEPTION_POINTERS*e){if(e->ExceptionRecord->ExceptionCode==0xC0000374)boxTook(e);return EXCEPTION_CONTINUE_SEARCH;}
static void boxEnds(uint32_t code){if(!box||!box->on||InterlockedExchange(&box->ended,1))return;box->code=code;static CONTEXT c;RtlCaptureContext(&c);boxWalk(&c);}
/// A check of the app itself that fails ends it with _exit: no exception, nothing registered with atexit. This is still called, by the thread that did it.
static void NTAPI boxLast(PVOID,DWORD why,PVOID){if(why==DLL_PROCESS_DETACH)boxEnds(B_CHECK);}
#pragma comment(linker,"/INCLUDE:_tls_used")
#pragma comment(linker,"/INCLUDE:boxLast_")
#pragma const_seg(".CRT$XLF")
extern "C"{extern const PIMAGE_TLS_CALLBACK boxLast_;const PIMAGE_TLS_CALLBACK boxLast_=boxLast;}
#pragma const_seg()
static std::string codeName(uint32_t c){switch(c){case B_ABORT:return"abort, the app stopped itself";case B_CALL:return"a call that can not be, the app stopped itself";case B_CHECK:return"a check failed, the app stopped itself";case 0xC0000005:return"memory that is not there";case 0xC0000006:return"a file or disk that could not be read";case 0xC00000FD:return"too many calls inside each other";case 0xC000001D:case 0x80000003:return"a check failed";case 0xC0000094:case 0xC0000095:return"a sum that can not be done";case 0xE06D7363:return"an error in the program that nobody took";case 0xC0000017:return"no memory left";case 0xC0000374:return"memory was spoiled";case 0xC06D007E:case 0xC06D007F:return"a part of Windows is missing";}return"an error";}
static std::string u8(const std::wstring&w){char b[2048]="";WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,b,sizeof b,0,0);return b;}
static std::string boxWhen(double t){time_t s=(time_t)t;tm q={};localtime_s(&q,&s);char b[40];strftime(b,40,"%Y-%m-%d %H:%M:%S",&q);return b;}
/// The version: when this program was put together. The list of places (.map) made with it has the same time.
static std::string boxBuilt(){auto m=(const uint8_t*)GetModuleHandleW(0);auto h=(const IMAGE_NT_HEADERS*)(m+((const IMAGE_DOS_HEADER*)m)->e_lfanew);return boxWhen(h->FileHeader.TimeDateStamp);}
static IDXGIAdapter3*boxCard;static void boxMem(){static ID3D11Device*of;IDXGIAdapter3*&a=boxCard;if(!box)return;box->beat=unixNow();MEMORYSTATUSEX s={sizeof s};if(GlobalMemoryStatusEx(&s))box->left=std::min(s.ullAvailPhys,s.ullAvailPageFile)/1048576.f;PROCESS_MEMORY_COUNTERS p={sizeof p};if(GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof p))box->used=p.PagefileUsage/1048576.f;
 if(D&&of!=D){of=D;SAFE(a);IDXGIDevice*x=0;IDXGIAdapter*y=0;if(SUCCEEDED(D->QueryInterface(IID_PPV_ARGS(&x)))&&SUCCEEDED(x->GetAdapter(&y)))y->QueryInterface(IID_PPV_ARGS(&a));SAFE(y);SAFE(x);}DXGI_QUERY_VIDEO_MEMORY_INFO v={};if(a&&SUCCEEDED(a->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&v)))box->gfx=v.CurrentUsage/1048576.f;}
/// Which parts of Windows and of the graphics driver are loaded, and where: a crash is often in one of those.
static void boxMods(){static HMODULE h[240];DWORD n=0;if(!K32EnumProcessModules(GetCurrentProcess(),h,sizeof h,&n))return;int k=(int)std::min<size_t>(n/sizeof*h,240);if(k==box->mods)return;for(int i=0;i<k;i++){MODULEINFO m={};wchar_t w[MAX_PATH]=L"";if(!GetModuleInformation(GetCurrentProcess(),h[i],&m,sizeof m))continue;GetModuleBaseNameW(GetCurrentProcess(),h[i],w,MAX_PATH);box->mod[i].at=(uint64_t)m.lpBaseOfDll;box->mod[i].size=m.SizeOfImage;strncpy_s(box->mod[i].name,u8(w).c_str(),_TRUNCATE);}box->mods=k;}
static std::string boxPlace(const BlackBox&w,int k){char b[80];for(int i=0;i<w.mods&&i<240;i++){auto&m=w.mod[i];if(w.pc[k]>=m.at&&w.pc[k]<m.at+m.size){snprintf(b,80," %.35s+%llx",m.name,(unsigned long long)(w.pc[k]-m.at));return b;}}snprintf(b,80,w.base[k]?" ?+%llx":" %llx",(unsigned long long)(w.pc[k]-w.base[k]));return b;}
/// What the runtime said, from where it says what went wrong.
static std::string boxSaid(std::string s){size_t k=s.find("blood trap");if(k==std::string::npos)k=s.find("blood crash");if(k!=std::string::npos)s=s.substr(k);else if(s.size()>700)s=s.substr(s.size()-700);if(s.size()>700)s.resize(700);for(auto&c:s)if(c=='\r'||c=='\n')c=' ';return s;}
/// Writes down how the last one ended. `words`: what the app itself said last.
static void boxTell(const std::wstring&dir,BlackBox&w,std::string words){w.doing[199]=0;w.ver[31]=0;char b[700];double end=w.beat>0?w.beat:w.from;bool off=unixNow()-GetTickCount64()/1000.>end+1;
 std::string why=w.ended?codeName(w.code):off?"no error: the PC stopped or restarted":w.left>0&&w.left<300?"no error: most likely the PC was short of memory":"no error that the app heard of: closed from outside, as Task Manager does, or ended by Windows at once";if(w.ended&&w.code>99){snprintf(b,40," (%08X)",w.code);why+=b;}
 snprintf(b,sizeof b,"%s, built %s: closed unexpectedly after %.0f s: %s\n  %s\n  %.0f MB in use, %.0f MB by graphics, %.0f MB left on the PC\n",boxWhen(end).c_str(),w.ver,std::max(0.,end-w.from),why.c_str(),w.doing[0]?w.doing:"starting",w.used,w.gfx,w.left);std::string s=b;
 words=boxSaid(words);if(!words.empty())s+="  said: "+words+"\n";
 if(w.ended&&w.n>0){snprintf(b,60,"  at %llx, in the program at",(unsigned long long)w.at);s+=b;std::string was;int same=0;for(int k=0;k<=w.n&&k<=48;k++){std::string p=k<w.n&&k<48?boxPlace(w,k):"";if(p==was&&!p.empty()){same++;continue;}if(same)s+=" ("+std::to_string(same+1)+" times)";same=0;s+=p;was=p;}s+="\n";}
 std::wstring c=dir+L"/crashes.txt";std::string old;if(FILE*f=_wfopen(c.c_str(),L"rb")){char q[4096];for(size_t n;(n=fread(q,1,sizeof q,f))>0;)old.append(q,n);fclose(f);}
 if(old.size()>24576){old=old.substr(old.size()-16384);if(FILE*f=_wfopen(c.c_str(),L"wb")){fwrite(old.data(),1,old.size(),f);fclose(f);}}
 if(FILE*f=_wfopen(c.c_str(),L"ab")){fwrite(s.data(),1,s.size(),f);fclose(f);}if(FILE*f=_wfopen((dir+L"/crashed.txt").c_str(),L"wb")){fputs("1",f);fclose(f);}logf("%s",s.c_str());}
extern "C" void __blood_rt_trap(char,int64_t);extern "C" void boxNoTrap(char,int64_t){} // for the test below: a check of the runtime that fails
#pragma comment(linker,"/alternatename:__blood_rt_trap=boxNoTrap")
static int boxDeep(volatile int*p){volatile char a[4096];a[0]=(char)*p;return boxDeep((volatile int*)a)+a[0];}
/// `dir`: where the drawings are. The box itself stays out of that folder: it may be one that is copied to a cloud all the time.
static void boxStart(const std::wstring&dir){if(box||dir.empty())return;std::wstring at=dir;wchar_t e[MAX_PATH]=L"";if(!(testCopy()&&GetEnvironmentVariableW(L"DS_DATA",e,MAX_PATH))){PWSTR p=0;if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,0,&p))&&p){at=std::wstring(p)+(testCopy()?L"\\Drawslop-test":L"\\Drawslop");CreateDirectoryW(at.c_str(),0);}CoTaskMemFree(p);}
 HANDLE mine=0;std::wstring words;for(int k=0;k<6;k++){std::wstring p=at+L"/blackbox"+(k?std::to_wstring(k+1):L"");HANDLE f=CreateFileW(p.c_str(),GENERIC_READ|GENERIC_WRITE,0,0,mine?OPEN_EXISTING:OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)continue;
  static BlackBox was;was=BlackBox{};DWORD n=0;if(ReadFile(f,&was,sizeof was,&n,0)&&n==sizeof was&&was.magic==BOX&&was.on){std::string s;if(FILE*q=_wfopen((p+L".txt").c_str(),L"rb")){char b[4096];for(size_t m;(m=fread(b,1,sizeof b,q))>0;)s.append(b,m);fclose(q);}boxTell(dir,was,s);}
  if(mine){CloseHandle(f);DeleteFileW(p.c_str());DeleteFileW((p+L".txt").c_str());}else{mine=f;words=p+L".txt";}}
 if(!mine)return;HANDLE m=CreateFileMappingW(mine,0,PAGE_READWRITE,0,sizeof(BlackBox),0);BlackBox*b=m?(BlackBox*)MapViewOfFile(m,FILE_MAP_ALL_ACCESS,0,0,sizeof(BlackBox)):0;if(!b)return;memset(b,0,sizeof*b);b->magic=BOX;b->from=unixNow();strncpy_s(b->ver,boxBuilt().c_str(),_TRUNCATE);box=b;boxMods();boxMem();
 HANDLE w=CreateFileW(words.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(w!=INVALID_HANDLE_VALUE)SetStdHandle(STD_ERROR_HANDLE,w); // the runtime says there which check failed, in which function, at which line
 box->on=1;atexit([]{if(box)box->on=0;});boxBefore=SetUnhandledExceptionFilter(crashed);AddVectoredExceptionHandler(1,boxSpoiled);signal(SIGABRT,[](int){boxEnds(B_ABORT);});_set_invalid_parameter_handler([](const wchar_t*,const wchar_t*,const wchar_t*,unsigned,uintptr_t){boxEnds(B_CALL);abort();});_set_purecall_handler([]{boxEnds(B_CALL);abort();});
 CreateThread(0,0,[](LPVOID)->DWORD{for(int k=0;;k++){Sleep(1000);if(!box->on||box->ended)continue;boxMem();if(k%8==0)boxMods();}},0,0,0);
 // For a test: DS_CRASH=segv, abort, check, deep, heap (given back twice) or gone (without an error, as when it is closed from outside), after five seconds.
 if(testCopy()&&GetEnvironmentVariableW(L"DS_CRASH",e,MAX_PATH)){static std::wstring how=e;CreateThread(0,0,[](LPVOID)->DWORD{SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_NORMAL);Sleep(5000);int z=0;if(how==L"segv")*(volatile int*)16=1;if(how==L"abort")abort();if(how==L"check")__blood_rt_trap(4,0);if(how==L"deep")return(DWORD)boxDeep(&z);if(how==L"heap"){HANDLE h=GetProcessHeap();void*p=HeapAlloc(h,0,4000);HeapFree(h,0,p);HeapFree(h,0,p);}TerminateProcess(GetCurrentProcess(),1);return 0;},0,0,0);}}
/// Windows shuts down or somebody logs off: what comes now is no crash.
static void boxOff(){if(box){box->on=0;}}
/// What somebody is doing, in a few words; told when it changes.
API void ds_doing(const uint8_t*p,size_t n){if(!box)return;n=std::min(n,sizeof box->doing-1);memcpy(box->doing,p,n);box->doing[n]=0;}
