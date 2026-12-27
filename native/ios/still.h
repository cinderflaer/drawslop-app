// When a frame would look exactly like the one on the screen, the screen is left alone: no pass over all of it, no new picture to wait for. That is so
// in every frame that only works something out for later. Everything the last pass of ds_frame() reads is told apart here.
#pragma once
static uint64_t othersNo,rowsNo; // changes in tips, grains, water and pictures of the interface; in the table of looks
static void rowsSame(const DsShape*s,size_t n){static std::vector<DsShape>was;if(was.size()==n&&(!n||!memcmp(was.data(),s,n*sizeof(DsShape))))return;was.assign(s,s+n);rowsNo++;}
static struct{std::vector<DsVtx>u;std::vector<DsUi>c;DsFrame f;uint64_t k=0;bool ok=false;std::vector<id<MTLTexture>>pics;}onScreen; // pics: held on to, so another picture is never taken for one of them
static void notShown(){onScreen.ok=false;}
// A layer that sleeps (tiles.h) is what it was: falling asleep and waking up change nothing. Only its thumbnail comes from the small picture then, so
// one that was drawn from there is drawn again when that changes. 0: it was drawn from the layer itself, else from the small picture, number and all.
static uint32_t thumbOf[MAXL];static bool thumbSlept; // thumbSlept: a thumbnail on the screen is still that of the layer when it was awake
static bool asShown(const DsFrame&f0,const DsVtx*u,size_t nu,const DsUi*c,size_t nc,bool held){static const bool off=getenv("DS_NOSTILL");DsFrame f=f0;f.time=f.nav=0;bool small=held;uint64_t k[10]={laidNo[0],othersNo,rowsNo,(uint64_t)matGen<<32|photoG,tileGen,lostN,(uint64_t)M.w<<32|(uint32_t)M.h,(uint64_t)held<<1|seen.mip,madeN,turnT!=nil},h;
 bool redo=false;thumbSlept=false;std::vector<id<MTLTexture>>pics={grainT,photoT,atlasT};for(size_t i=0;i<nc;i++){if(c[i].kind==20)pics.push_back(c[i].tex<picT.size()?picT[c[i].tex]:nil);small|=c[i].kind==5;if(c[i].kind==2){int t=c[i].tex%MAXL;k[0]=(k[0]^(hasM(t)?M.mip[t].gen+1ull:0))*1099511628211ull;if(!M.ly[t]){if(!thumbOf[t])thumbSlept=true;else if(thumbOf[t]!=N.mip[t].gen+1)redo=true;}k[0]=hash(M.ls[t].m,24,k[0]);}}
 h=hash(k,sizeof k);if(held)h=hash(seen.m,24,h);if(small)h=(h^laidNo[1])*1099511628211ull;auto&w=onScreen;
 if(w.ok&&!redo&&!off&&!odd()&&h==w.k&&w.pics==pics&&w.u.size()==nu&&w.c.size()==nc&&!memcmp(&f,&w.f,sizeof f)&&(!nc||!memcmp(c,w.c.data(),nc*sizeof *c))&&(!nu||!memcmp(u,w.u.data(),nu*sizeof *u)))return true;
 for(size_t i=0;i<nc;i++)if(c[i].kind==2){int t=c[i].tex%MAXL;thumbOf[t]=M.ly[t]?0:N.mip[t].gen+1;}
 w.u.assign(u,u+nu);w.c.assign(c,c+nc);w.f=f;w.k=h;w.pics=std::move(pics);w.ok=true;return false;}
#if TARGET_OS_IPHONE
static bool checkStill(id<MTLTexture>){return false;}
#else
/// With DS_CHECK=1 a frame that would be left out is drawn all the same, and compared with what was on the screen: called before it without, and after it with what it drew.
static bool checkStill(id<MTLTexture>to){static const bool on=getenv("DS_CHECK");static id<MTLTexture>was;static size_t n,bad_;if(!on||!shot||thumbSlept)return false;if(!to){was=tex((int)shot.width,(int)shot.height,PF,1,false);id<MTLBlitCommandEncoder>e=[cmd() blitCommandEncoder];[e copyFromTexture:shot toTexture:was];[e endEncoding];return true;}
 size_t w=to.width,h=to.height,B=w*h*4;id<MTLBuffer>b[2];id<MTLBlitCommandEncoder>e=[cmd() blitCommandEncoder];for(int i=0;i<2;i++){b[i]=[D newBufferWithLength:B options:MTLResourceStorageModeShared];[e copyFromTexture:i?to:was sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)sourceSize:MTLSizeMake(w,h,1)toBuffer:b[i] destinationOffset:0 destinationBytesPerRow:w*4 destinationBytesPerImage:B];}[e endEncoding];finish();
 n++;if(memcmp(b[0].contents,b[1].contents,B)){bad_++;printf("CHECK still: a frame left out would have looked DIFFERENT\n");}if(n%50==0)printf("CHECK still: %zu frames left out, %zu of them wrong\n",n,bad_);return true;}
#endif
