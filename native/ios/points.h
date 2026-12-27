// The points of all strokes, once: the app writes them, the CPU reads them back and the chip draws from them, all in the same memory. There used to
// be four copies (the chip's own buffer with room to spare, the piece that carried them there, the places of the dabs, the dabs of mixing strokes).
// A stretch of addresses is set aside; only what is used of it takes memory. More room is a new buffer over the same memory: nothing is copied.
#pragma once
#include <sys/mman.h>
#include <unistd.h>
static const size_t P_BLOCK=256; // points; who uses what is kept per block
static DsVtx*pBase;static size_t pRoom,pTrim=~(size_t)0; // pRoom: how many points fit in the addresses set aside. pTrim: nothing from here on is used any more
static std::vector<uint32_t>pUsed;static uint32_t pNow=1;static std::atomic<uint32_t>pDone{0}; // the last frame that draws from a block, the frame at hand, and the last one the chip is through with
struct Later{size_t at,n;id<MTLBuffer>from;uint64_t seq;};static std::deque<Later>laterP; // points on their way: a frame still being drawn needs the old ones first
static size_t pageOf(size_t b){static const size_t p=(size_t)getpagesize();return(b+p-1)/p*p;}
static void busyP(size_t at,size_t n){if(!n)return;size_t e=(at+n-1)/P_BLOCK;if(pUsed.size()<=e)pUsed.resize(e+e/4+64);for(size_t i=at/P_BLOCK;i<=e;i++)pUsed[i]=pNow;}
static bool idleP(size_t at,size_t n){size_t e=std::min(pUsed.size(),(at+n-1)/P_BLOCK+1);uint32_t d=pDone;for(size_t i=at/P_BLOCK;i<e;i++)if(pUsed[i]>d)return false;return true;}
/// The points from `at` on as they are now, also when they are still on their way.
static const DsVtx*pointsAt(size_t at,size_t n=1){while(!laterP.empty()&&laterP.front().seq<=done)laterP.pop_front();for(size_t i=laterP.size();i-->0;){const Later&l=laterP[i];if(l.at<=at&&at+n<=l.at+l.n)return(const DsVtx*)l.from.contents+(at-l.at);}return pBase+at;}
static bool overP(size_t points){size_t len=pageOf(points*sizeof(DsVtx));if(D.maxBufferLength<len)return false;id<MTLBuffer>b=[D newBufferWithBytesNoCopy:pBase length:len options:MTLResourceStorageModeShared deallocator:nil];if(!b)return false;vbS=b;nS=len/sizeof(DsVtx);return true;}
static bool roomP(size_t need){if(need<=nS)return true;
 if(need>pRoom){size_t want=std::max<size_t>(need*2,(size_t)1<<25);void*m=MAP_FAILED;for(;want>=need&&m==MAP_FAILED;)if((m=mmap(nullptr,pageOf(want*sizeof(DsVtx)),PROT_READ|PROT_WRITE,MAP_ANON|MAP_PRIVATE,-1,0))==MAP_FAILED){if(want==need)break;want=std::max(need,want/2);}if(m==MAP_FAILED)return false;
  if(pBase){finish();while(!laterP.empty()&&laterP.front().seq<=done)laterP.pop_front();memcpy(m,pBase,nS*sizeof(DsVtx));size_t was=pageOf(pRoom*sizeof(DsVtx));void*o=pBase;pBase=(DsVtx*)m;pRoom=want;vbS=nil;bool ok=overP(std::max(need+need/8,(size_t)1<<18));munmap(o,was);return ok;}
  pBase=(DsVtx*)m;pRoom=want;}
 size_t to=std::min(pRoom,std::max(need+std::clamp<size_t>(need/8,1u<<16,1u<<20),(size_t)1<<16));return overP(to)||overP(need);}
/// Gives back what lies past the last point in use, once the chip is through with everything.
static void trimP(){while(!laterP.empty()&&laterP.front().seq<=done)laterP.pop_front();if(pTrim==~(size_t)0||!pBase||pDone+1<pNow||!laterP.empty())return;size_t to=pageOf(std::max(pTrim+pTrim/16,(size_t)1<<16)*sizeof(DsVtx)),was=pageOf(nS*sizeof(DsVtx));pTrim=~(size_t)0;if(to>=was)return;if(overP(to/sizeof(DsVtx)))mmap((char*)pBase+to,was-to,PROT_READ|PROT_WRITE,MAP_ANON|MAP_PRIVATE|MAP_FIXED,-1,0);}
