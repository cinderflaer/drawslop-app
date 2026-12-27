// When the app was closed unexpectedly it says so at the next start, and keeps a note: when, why as far as it knows, what somebody was doing, and where in
// the program. As native/ios/crash.h: what was going on is kept in a small file that is also memory (blackbox), which is still there when the app is gone.
// The note is in crashes.txt next to the drawings and goes nowhere. Why Android ended the app it tells itself afterwards, see Ends.java.
// Left on purpose (another app, the home screen, locked): `on` is 0 then, and being closed after that is nothing special.
#pragma once
#include <cerrno>
#include <fcntl.h>
#include <link.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/ucontext.h>
#include <ctime>
#include <mutex>
#include <string>
struct BlackBox{uint32_t magic;volatile int32_t on,sig,n,pid;double from,beat;float left,used;uint64_t at,base,end,pc[48];char doing[200],ver[40];};
static BlackBox*box;static const uint32_t BOX=0xD5B0C201;static const int B_CHECK=100;static std::string boxDir;static std::mutex boxMu;static bool boxFront=true; // in front, also when that was told before there was a box; Android tells it on its own thread
static char boxMaps[400];static struct sigaction boxSys[32];static const int BOX_SIGS[]={SIGSEGV,SIGBUS,SIGABRT,SIGTRAP,SIGILL,SIGFPE};
static double boxNow(){timespec t;clock_gettime(CLOCK_REALTIME,&t);return(double)t.tv_sec+t.tv_nsec/1e9;}
/// A return address without the signature newer chips put in it.
static uint64_t boxBare(uint64_t p){register uint64_t x30 asm("x30")=p;asm("hint #7":"+r"(x30));return x30;}
/// Who called whom, from the frame at fp on. Asks the system for the memory, so that a spoiled stack does no more harm.
static void boxWalk(uint64_t pc,uint64_t lr,uint64_t fp){int n=0;if(pc)box->pc[n++]=pc;if(lr)box->pc[n++]=lr;while(n<48&&fp&&!(fp&15)){uint64_t q[2]={};iovec a={q,16},b={(void*)fp,16};if(syscall(__NR_process_vm_readv,getpid(),&a,1ul,&b,1ul,0ul)!=16||!q[1])break;uint64_t r=boxBare(q[1]);if(!(n==2&&r==lr))box->pc[n++]=r;if(q[0]<=fp)break;fp=q[0];}box->n=n;}
/// Which files lie where in memory right now: the places only mean something with that.
static void boxWhere(){int a=open("/proc/self/maps",O_RDONLY|O_CLOEXEC),b=open(boxMaps,O_WRONLY|O_CREAT|O_TRUNC|O_CLOEXEC,0600);static char q[4096];if(a>=0&&b>=0)for(ssize_t n;(n=read(a,q,sizeof q))>0;)if(write(b,q,(size_t)n)!=n)break;if(a>=0)close(a);if(b>=0)close(b);}
/// After this Android makes its own report, as if this was not here.
static void crashed(int s,siginfo_t*i,void*u){if(box&&!box->sig){box->sig=s;box->at=i&&i->si_code>0?(uint64_t)i->si_addr:0;auto&m=((ucontext_t*)u)->uc_mcontext;boxWalk(m.pc,boxBare(m.regs[30]),m.regs[29]);boxWhere();}sigaction(s,&boxSys[s],nullptr);if(!i||i->si_code<=0)syscall(__NR_tgkill,getpid(),gettid(),s);}
/// A check of the app itself that fails ends it with _exit: no signal. So that is written down here; 0 is the end of the app as it should be.
extern "C" __attribute__((noreturn)) void _exit(int c){if(c&&box&&!box->sig){box->sig=B_CHECK;boxWalk(0,boxBare((uint64_t)__builtin_return_address(0)),(uint64_t)__builtin_frame_address(0));boxWhere();}for(;;)syscall(__NR_exit_group,c);}
/// Before the app's own part begins: whom Android had in mind for these.
static void boxSystem(){for(int s:BOX_SIGS)sigaction(s,nullptr,&boxSys[s]);}
static std::string boxText(const std::string&p){std::string s;if(FILE*f=fopen(p.c_str(),"rb")){char q[4096];for(size_t n;(n=fread(q,1,sizeof q,f))>0;)s.append(q,n);fclose(f);}return s;}
static std::string boxWhen(double t){time_t s=(time_t)t;tm q={};localtime_r(&s,&q);char b[40];strftime(b,40,"%Y-%m-%d %H:%M:%S",&q);return b;}
static const char*sigName(int s){switch(s){case SIGSEGV:return"SIGSEGV, memory that is not there";case SIGBUS:return"SIGBUS, memory that is not there";case SIGABRT:return"SIGABRT, the app stopped itself";case SIGTRAP:return"SIGTRAP, a check failed";case SIGILL:return"SIGILL, a check failed";case SIGFPE:return"SIGFPE, a sum that can not be done";case B_CHECK:return"a check failed, the app stopped itself";}return"signal";}
static void boxMem(){if(!box)return;box->beat=boxNow();if(FILE*f=fopen("/proc/meminfo","r")){char b[200];long k;while(fgets(b,sizeof b,f))if(sscanf(b,"MemAvailable: %ld",&k)==1){box->left=(float)k/1024;break;}fclose(f);}long a,r;if(FILE*f=fopen("/proc/self/statm","r")){if(fscanf(f,"%ld %ld",&a,&r)==2)box->used=(float)r*(float)sysconf(_SC_PAGESIZE)/1048576;fclose(f);}}
/// The places as file and distance into it, which `llvm-addr2line -e libdrawslop.so` understands.
static std::string boxPlaces(const BlackBox&w,const std::string&maps){std::string r;for(int k=0;k<w.n&&k<48;k++){unsigned long long p=w.pc[k];char b[200];snprintf(b,sizeof b," %llx",p);if(p>=w.base&&p<w.end){snprintf(b,sizeof b," libdrawslop.so+%llx",p-(unsigned long long)w.base);r+=b;continue;}for(size_t i=0;i<maps.size();){size_t e=maps.find('\n',i);if(e==std::string::npos)e=maps.size();std::string l=maps.substr(i,e-i);i=e+1;unsigned long long x,y,o;int at=0;if(sscanf(l.c_str(),"%llx-%llx %*s %llx %*s %*s %n",&x,&y,&o,&at)<3||p<x||p>=y)continue;const char*f=at&&(size_t)at<l.size()?l.c_str()+at:"?";if(const char*q=strrchr(f,'/'))f=q+1;snprintf(b,sizeof b," %.60s+%llx",f,p-x+o);break;}r+=b;}return r;}
static std::string boxVer;struct Ended{int why=0,status=0;std::string said;};static std::map<int,Ended>boxEnded; // what Android says of the last times the app ended, by process
static std::string whyWord(const Ended&e,float left){switch(e.why){case 0:return"no error: closed from outside, or the tablet stopped";case 1:return"the app ended itself";case 2:return"no error: closed from outside, signal "+std::to_string(e.status)+(e.status==9&&left>0&&left<700?", most likely for want of memory":"");case 3:return"no error: the tablet was short of memory and closed it";case 4:return"an error on the Java side";case 5:return"an error in the program";case 6:return"it did not answer any more and was closed";case 7:return"it could not start";case 9:return"no error: closed for taking too much";case 12:return"no error: something it needs was closed";}return"no error: closed by Android, reason "+std::to_string(e.why);}
/// What the runtime said, from where it says what went wrong.
static std::string boxSaid(std::string s){size_t k=s.find("blood trap");if(k==std::string::npos)k=s.find("blood crash");if(k!=std::string::npos)s=s.substr(k);else if(s.size()>700)s=s.substr(s.size()-700);if(s.size()>700)s.resize(700);for(auto&c:s)if(c=='\r'||c=='\n')c=' ';return s;}
/// Writes down how the last one ended.
static void boxTell(BlackBox&w,std::string words){Ended e;auto i=boxEnded.find((int)w.pid);if(i!=boxEnded.end())e=i->second;
 bool meant=e.why==8||e.why==10||e.why==11||e.why==15||e.why==16; // stopped in the settings, a new version, a right taken away: somebody wanted that
 if(!w.sig&&(meant||(!w.on&&e.why!=4&&e.why!=6)))return;w.doing[199]=0;w.ver[39]=0;double end=w.beat>0?w.beat:w.from;std::string why=w.sig?sigName(w.sig):whyWord(e,w.left);if(!e.said.empty()&&(!w.sig||w.sig==SIGABRT))why+=" ("+e.said.substr(0,300)+")";
 char b[900];snprintf(b,sizeof b,"%s, version %s: closed unexpectedly after %.0f s: ",boxWhen(end).c_str(),w.ver,std::max(0.,end-w.from));std::string s=b+why;snprintf(b,sizeof b,"\n  %s\n  %.0f MB in use, %.0f MB left on the tablet\n",w.doing[0]?w.doing:"starting",w.used,w.left);s+=b;
 words=boxSaid(words);if(!words.empty())s+="  said: "+words+"\n";
 if(w.sig&&w.n>0){snprintf(b,60,"  at %llx, in the program at",(unsigned long long)w.at);s+=b+boxPlaces(w,boxText(boxMaps))+"\n";}
 std::string c=boxDir+"/crashes.txt",old=boxText(c);if(old.size()>24576){old=old.substr(old.size()-16384);if(FILE*f=fopen(c.c_str(),"wb")){fwrite(old.data(),1,old.size(),f);fclose(f);}}
 if(FILE*f=fopen(c.c_str(),"ab")){fwrite(s.data(),1,s.size(),f);fclose(f);}if(FILE*f=fopen((boxDir+"/crashed.txt").c_str(),"wb")){fputs("1",f);fclose(f);}logf("%s",s.c_str());}
extern "C" void __blood_rt_trap(char,int64_t); // for the test below: a check of the runtime that fails
/// `dir`: where the drawings are. Whether somebody has the app in front of them is what boxOn was told last, not what the caller saw before all this.
static void boxStart(const std::string&dir,bool){if(box||dir.empty())return;boxDir=dir;snprintf(boxMaps,sizeof boxMaps,"%s/blackbox.maps",dir.c_str());std::string p=dir+"/blackbox",said=p+".txt";
 int f=open(p.c_str(),O_RDWR|O_CREAT|O_CLOEXEC,0600);if(f<0)return;static BlackBox was;bool had=read(f,&was,sizeof was)==(ssize_t)sizeof was&&was.magic==BOX;
 // Room for it first: on a full tablet the memory below would be there, but the first word written into it would end the app, at every start.
 int full=posix_fallocate(f,0,4096);if(full==ENOSPC||full==EDQUOT||(full&&ftruncate(f,4096))){close(f);return;}
 if(had)boxTell(was,boxText(said));unlink(boxMaps);
 void*m=mmap(nullptr,sizeof(BlackBox),PROT_READ|PROT_WRITE,MAP_SHARED,f,0);close(f);if(m==MAP_FAILED)return;memset(m,0,sizeof(BlackBox));auto b=(BlackBox*)m;b->magic=BOX;b->pid=getpid();b->from=boxNow();dl_iterate_phdr([](dl_phdr_info*i,size_t,void*o){auto b=(BlackBox*)o;uint64_t me=(uint64_t)&boxNow;for(int k=0;k<i->dlpi_phnum;k++){auto&h=i->dlpi_phdr[k];uint64_t a=i->dlpi_addr+h.p_vaddr;if(h.p_type==PT_LOAD&&me>=a&&me<a+h.p_memsz){b->base=i->dlpi_addr;b->end=a+h.p_memsz;return 1;}}return 0;},b);strlcpy(b->ver,boxVer.c_str(),sizeof b->ver);box=b;boxMem();
 int e=open(said.c_str(),O_WRONLY|O_CREAT|O_TRUNC|O_APPEND|O_CLOEXEC,0600);if(e>=0){dup2(e,2);close(e);} // the runtime says there which check failed, in which function, at which line
 {std::lock_guard<std::mutex>g(boxMu);box->on=boxFront;}struct sigaction a={};a.sa_sigaction=crashed;a.sa_flags=SA_SIGINFO|SA_ONSTACK;for(int s:BOX_SIGS)sigaction(s,&a,nullptr);
 std::thread([]{for(;;){sleep(1);if(box->on&&!box->sig)boxMem();}}).detach();
 // For a test: DS_CRASH=segv, abort, check or gone (without an error, as when memory runs out), after five seconds.
 if(const char*z=getenv("DS_CRASH")){std::string w=z;std::thread([w]{sleep(5);if(w=="segv")*(volatile int*)16=1;if(w=="abort")abort();if(w=="check")__blood_rt_trap(4,0);if(w!="none")kill(getpid(),SIGKILL);}).detach();}}
/// Something that made the app start again although it did not fail itself: a line in the same note, and the same words at the next start.
static void boxNote(const char*what){if(!box)return;std::string s=boxWhen(boxNow())+", version "+box->ver+": "+what+"\n  "+(box->doing[0]?box->doing:"starting")+"\n";if(FILE*f=fopen((boxDir+"/crashes.txt").c_str(),"ab")){fwrite(s.data(),1,s.size(),f);fclose(f);}if(FILE*f=fopen((boxDir+"/crashed.txt").c_str(),"wb")){fputs("1",f);fclose(f);}}
/// In the app and somebody may draw, or not.
static void boxOn(bool on){{std::lock_guard<std::mutex>g(boxMu);boxFront=on;if(box)box->on=on;}boxMem();}
/// What somebody is doing, in a few words; told when it changes.
API void ds_doing(const uint8_t*p,size_t n){if(!box)return;n=std::min(n,sizeof box->doing-1);memcpy(box->doing,p,n);box->doing[n]=0;}
/// From Ends.java, before the app's own part begins: "process|reason|status|what Android said", a line each, and the version.
J(void,ended)(JNIEnv*e,jobject,jstring list,jstring ver,jstring crash){auto get=[&](jstring s){std::string r;if(s){const char*c=e->GetStringUTFChars(s,0);r=c;e->ReleaseStringUTFChars(s,c);}return r;};boxVer=get(ver);std::string l=get(list),z=get(crash);if(!z.empty())setenv("DS_CRASH",z.c_str(),1);
 for(size_t i=0;i<l.size();){size_t k=l.find('\n',i);if(k==std::string::npos)k=l.size();std::string q=l.substr(i,k-i);i=k+1;int p,w,s,at=0;if(sscanf(q.c_str(),"%d|%d|%d|%n",&p,&w,&s,&at)>=3&&at&&!boxEnded.count(p))boxEnded[p]={w,s,q.substr((size_t)at)};}}
