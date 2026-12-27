// When the app was closed unexpectedly it says so at the next start, and keeps a note: when, why as far as it knows, what somebody was doing, and where in
// the program. The note is in crashes.txt next to the drawings and goes nowhere. What was going on is kept in a small file that is also memory (blackbox):
// that is still there when the app is gone, also when the iPad closed it for want of memory, which nobody is told about.
// Left on purpose (another app, the home screen, locked): `on` is 0 then, and being closed after that is nothing special.
#include <execinfo.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <sys/mman.h>
#include <csignal>
struct BlackBox{uint32_t magic;volatile int32_t on,sig,n,low;double from,beat;float left,gfx;uint64_t slide,at,pc[40];char doing[200],ver[24];};
static BlackBox*box;static const uint32_t BOX=0xD5B0C001;
/// Only writes to memory that is there already: nothing else is safe in here. After that the iPad makes its own report, as if this was not here.
static void crashed(int s,siginfo_t*i,void*){if(box&&!box->sig){box->sig=s;box->at=i?(uint64_t)i->si_addr:0;void*p[40];int n=backtrace(p,40);for(int k=0;k<n&&k<40;k++)box->pc[k]=(uint64_t)p[k];box->n=n;}signal(s,SIG_DFL);if(!i||i->si_code<=0)raise(s);}
static const char*sigName(int s){switch(s){case SIGSEGV:return"SIGSEGV, memory that is not there";case SIGBUS:return"SIGBUS, memory that is not there";case SIGABRT:return"SIGABRT, the app stopped itself";case SIGTRAP:return"SIGTRAP, a check failed";case SIGILL:return"SIGILL, a check failed";case SIGFPE:return"SIGFPE, a sum that can not be done";}return"signal";}
static void boxMem(){if(!box)return;box->beat=CFAbsoluteTimeGetCurrent();if(D)box->gfx=D.currentAllocatedSize/1048576.f;
#if TARGET_OS_IPHONE
 box->left=os_proc_available_memory()/1048576.f;
#endif
}
/// `dir`: where the drawings are.
static void boxStart(NSString*dir){if(box||!dir)return;NSString*p=[dir stringByAppendingPathComponent:@"blackbox"],*told=[dir stringByAppendingPathComponent:@"crashed.txt"];
 int f=open(p.fileSystemRepresentation,O_RDWR|O_CREAT,0644);if(f<0)return;BlackBox was={};bool had=read(f,&was,sizeof was)==(ssize_t)sizeof was&&was.magic==BOX;
 if(ftruncate(f,sizeof(BlackBox))){close(f);return;}void*m=mmap(nullptr,sizeof(BlackBox),PROT_READ|PROT_WRITE,MAP_SHARED,f,0);close(f);if(m==MAP_FAILED)return;box=(BlackBox*)m;
 if(had&&(was.on||was.sig)){was.doing[199]=0;was.ver[23]=0;NSString*why=was.sig?@(sigName(was.sig)):was.low||(was.left>0&&was.left<200)?@"no error: most likely the iPad was short of memory":@"no error: closed from outside, or the iPad stopped";
  NSMutableString*s=[NSMutableString stringWithFormat:@"%@, version %s: closed unexpectedly after %.0f s: %@\n  %s\n  %.0f MB in use by graphics, %.0f MB left for the app%s\n",[NSDateFormatter localizedStringFromDate:[NSDate dateWithTimeIntervalSinceReferenceDate:was.beat>0?was.beat:was.from] dateStyle:NSDateFormatterShortStyle timeStyle:NSDateFormatterMediumStyle],was.ver,std::max(0.,was.beat-was.from),why,was.doing[0]?was.doing:"starting",was.gfx,was.left,was.low?", the iPad had warned":""];
  if(was.sig&&was.n>0){[s appendFormat:@"  at %llx, in the program at",was.at];for(int k=0;k<was.n&&k<40;k++)[s appendFormat:@" %llx",was.pc[k]-was.slide];[s appendString:@"\n"];}
  NSString*c=[dir stringByAppendingPathComponent:@"crashes.txt"];NSData*o=[NSData dataWithContentsOfFile:c];if(o.length>24576)[[o subdataWithRange:NSMakeRange(o.length-16384,16384)]writeToFile:c atomically:YES];
  if(FILE*q=fopen(c.fileSystemRepresentation,"a")){fputs(s.UTF8String,q);fclose(q);}[@"1" writeToFile:told atomically:YES encoding:NSUTF8StringEncoding error:nil];NSLog(@"%@",s);}
 *box=BlackBox{};box->magic=BOX;box->slide=(uint64_t)_dyld_get_image_vmaddr_slide(0);box->from=CFAbsoluteTimeGetCurrent();NSString*v=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];strlcpy(box->ver,v?v.UTF8String:"?",sizeof box->ver);boxMem();box->on=1;
 struct sigaction a={};a.sa_sigaction=crashed;a.sa_flags=SA_SIGINFO|SA_ONSTACK;for(int s:{SIGSEGV,SIGBUS,SIGABRT,SIGTRAP,SIGILL,SIGFPE})sigaction(s,&a,nullptr);
 static dispatch_source_t t=dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER,0,0,dispatch_get_global_queue(QOS_CLASS_UTILITY,0));dispatch_source_set_timer(t,DISPATCH_TIME_NOW,2*NSEC_PER_SEC,NSEC_PER_SEC);dispatch_source_set_event_handler(t,^{if(box->on)boxMem();});dispatch_resume(t);
 // For a test: DS_CRASH=segv, abort or gone (without an error, as when memory runs out), after five seconds.
 if(const char*z=getenv("DS_CRASH")){std::string w=z;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_global_queue(QOS_CLASS_DEFAULT,0),^{if(w=="segv")*(volatile int*)16=1;if(w=="abort")abort();kill(getpid(),SIGKILL);});}}
/// In the app and somebody may draw, or not.
static void boxOn(bool on){if(box){box->on=on;boxMem();}}
/// What somebody is doing, in a few words; told when it changes.
API void ds_doing(const uint8_t*p,size_t n){if(!box)return;n=std::min(n,sizeof box->doing-1);memcpy(box->doing,p,n);box->doing[n]=0;}
