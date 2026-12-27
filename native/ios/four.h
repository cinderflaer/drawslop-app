// Four dabs at a time (vfour in dab.h): the switch, and what it gains on this very chip.
//  - A file called nofour.txt next to the drawings switches it off, without a new build; it is looked for at the start.
//  - Once a run, in the first quiet moment after such dabs were painted, some small, middle and large ones are painted again off screen, one by one and
//    four at a time in turns, and graphics.txt gets one line. It only tells: switching over
//    in the middle would leave two ways of rounding side by side in one picture.
#pragma once
static std::atomic<bool>fourOff{false};
static size_t fourFirst,fourThere; // which dab of its stroke the first one at hand is; how many of the stroke are in the buffer from there on, 0: only those at hand
static bool fourOn(){static const bool looked=[]{NSString*f=logP?[logP.stringByDeletingLastPathComponent stringByAppendingPathComponent:@"nofour.txt"]:nil;if(f&&[NSFileManager.defaultManager fileExistsAtPath:f]){fourOff=true;trouble("four dabs at a time: switched off by nofour.txt");}return true;}();return looked&&!fourOff;}
struct FourCase{bool there=false;float big=0;DsShape q[6];std::vector<DsVtx>v;float z=1;int lay=0;id<MTLRenderPipelineState>one,four;};static FourCase fourCase[3];static bool fourTold;static double fourAt; // small dabs, middle ones, large ones
/// Keeps a few dabs of the first strokes with small, middle and large ones that are painted this way.
static void fourSeen(const DsShape*q,const DsVtx*v,size_t n,float z,int lay,id<MTLRenderPipelineState>one,id<MTLRenderPipelineState>four){if(fourTold||n<16)return;float d=fabsf(v[n/2].w)*2*z;if(d<4)return;FourCase&c=fourCase[d<48?0:d<160?1:2];if(c.there)return;if(!fourAt)fourAt=CACurrentMediaTime();c.there=true;c.big=d;size_t m=std::min<size_t>(n,64)/4*4;v+=(n-m)/2/4*4;memcpy(c.q,q,sizeof c.q);c.v.assign(v,v+m);c.z=z;c.lay=lay;c.one=one;c.four=four;}
static void dabStateOf(id<MTLRenderCommandEncoder>e,id<MTLRenderPipelineState>p,const Con&k,id<MTLBuffer>vb,size_t at,const DsShape*q,int lay);
static void run(id<MTLRenderCommandEncoder>e,size_t from,size_t n,bool four);
static void fourPace(){if(fourTold||!fourAt||!fourOn()||CACurrentMediaTime()-fourAt<(getenv("DS_PACE")?.05:1.))return;fourTold=true;const int W=1024;Paint t=take(W,W,false);if(!t)return;
 std::string o="four dabs at a time against one by one:";static const char*const name[3]={"small","middle","large"};auto called=[]{std::lock_guard<std::mutex>g(qm);return!Q.empty();}; // the pen or a finger is there: enough
 // Ten rounds, each way in turn, one after the other, for on top of each other they can not be timed; the first two only wake the chip up. As many dabs as
 // it paints in about 6 ms, going by the pace it has shown.
 for(int s=0;s<3;s++){FourCase&c=fourCase[s];if(!c.there)continue;float big=1;for(auto&d:c.v)big=std::max(big,fabsf(d.w)*2*c.z);float most=std::clamp((pace()>0?pace():3e6f)*6/std::min(big*big,(float)W*W),16.f,4096.f);size_t each=c.v.size(),times=std::max<size_t>(1,(size_t)(most/each));if(most<each)each=std::min(each,std::max<size_t>(16,(size_t)most/4*4));
  id<MTLBuffer>b=[D newBufferWithBytes:c.v.data()length:c.v.size()*sizeof(DsVtx)options:0];if(!b)return;Con k={};k.k[0]=k.k[5]=c.z;k.k[2]=W/2-c.v[0].x*c.z;k.k[6]=W/2-c.v[0].y*c.z;k.k[8]=k.k[9]=W;k.k[10]=k.k[11]=1.f/W;double low[2]={1e9,1e9};
  for(int i=0;i<10;i++){if(called())return;int f=i&1;auto r=[MTLRenderPassDescriptor renderPassDescriptor];r.colorAttachments[0].texture=t->c;r.colorAttachments[1].texture=t->m;for(int j=0;j<2;j++){r.colorAttachments[j].loadAction=MTLLoadActionClear;r.colorAttachments[j].storeAction=MTLStoreActionStore;}
   id<MTLCommandBuffer>u=[CQ commandBuffer];id<MTLRenderCommandEncoder>e=[u renderCommandEncoderWithDescriptor:r];dabStateOf(e,f?c.four:c.one,k,b,0,c.q,c.lay);const size_t was[2]={fourFirst,fourThere};fourFirst=fourThere=0;for(size_t j=0;j<times;j++)run(e,0,each,f);fourFirst=was[0];fourThere=was[1];[e endEncoding];[u commit];[u waitUntilCompleted];
   if(u.error){trouble("four dabs at a time: could not be timed");return;}if(i>1)low[f]=std::min(low[f],(u.GPUEndTime-u.GPUStartTime)*1000);}
  char w[96];snprintf(w,sizeof w,"%s %s %.2f / %.2f ms (%zu of %.0f dots)",o.back()==':'?"":",",name[s],low[1],low[0],each*times,big);o+=w;}
 trouble(o.c_str());for(auto&c:fourCase){c.v.clear();c.one=c.four=nil;}}
