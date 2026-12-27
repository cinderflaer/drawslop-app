// How much memory the app may still take. An export has fewer pictures under way when it is little, and comes out the same.
#pragma once
#include <malloc.h>
static float leftFloor=0; // below this many MB Android begins to close apps (from Ends.java)
/// In MB, never 0: that would mean nobody knows. What the tablet has free above the point where Android closes apps.
/// What the app let go of, the allocator keeps for a while, and it counts as used: an export asks for it back first when it gets tight, as on the iPad.
static uint32_t leftNow(void){double left=0;if(FILE*f=fopen("/proc/meminfo","r")){char b[200];long k;while(fgets(b,sizeof b,f))if(sscanf(b,"MemAvailable: %ld",&k)==1){left=k/1024.;break;}fclose(f);}if(left<=0)return 0;left-=leftFloor;
 if(getenv("DS_SCRIPT"))if(const char*z=getenv("DS_LEFT")){long a,r=0;if(FILE*f=fopen("/proc/self/statm","r")){if(fscanf(f,"%ld %ld",&a,&r)!=2)r=0;fclose(f);}left=atof(z)-(double)r*(double)sysconf(_SC_PAGESIZE)/1048576;} // for a test: as on a tablet that has so much for the app
 return(uint32_t)std::clamp(left,1.,1e6);}
API uint32_t ds_left(void){uint32_t l=leftNow();static double at=-1e9;if(l&&l<900&&exporting&&tick()-at>1000){at=tick();mallopt(M_PURGE,0);l=leftNow();}return l;}
J(void,floor)(JNIEnv*,jobject,jfloat mb,jfloat test){leftFloor=mb;if(test>0)setenv("DS_LEFT",std::to_string(test).c_str(),1);}
