// Layer pictures as large as their paint. The large picture of a layer is made once and then only looked at, so once nothing has changed on it for a
// moment it is cut down to where it has paint. Whoever wants to paint on it gets it whole again. Cuts lie on a grid of 64 dots, so their smaller
// copies come out dot for dot as those of the whole picture.
#pragma once
struct Cut{id<MTLTexture>t;Box at={0,0,0,0};bool none=false;/* there is no paint at all */};static Cut cutK[MAXL];static uint32_t cutGen[MAXL],cutAt[MAXL];static id<MTLTexture>cutSpare;
static Box paintOf(const Set&s,int t,const float*m);
static const bool noCut=getenv("DS_NOCUT");
static bool hasK(int t){return K.ly[t]||cutK[t].t||cutK[t].none;}
static void uncutK(){for(auto&c:cutK)c=Cut{};memset(cutGen,0,sizeof cutGen);cutSpare=nil;}
/// The large picture of layer t to paint on.
static void wholeK(int t){Cut&c=cutK[t];if(!c.t&&!c.none)return;id<MTLTexture>x=cutSpare;cutSpare=nil;if(!x||(int)x.width!=K.w||(int)x.height!=K.h)x=tex(K.w,K.h,PF,1,true);if(!x)return;id<MTLRenderCommandEncoder>e=onto(x,false);[e endEncoding];
 if(c.t){id<MTLBlitCommandEncoder>b=[cmd() blitCommandEncoder];[b copyFromTexture:c.t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)sourceSize:MTLSizeMake(c.t.width,c.t.height,1)toTexture:x destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(c.at.x0,c.at.y0,0)];[b endEncoding];}
 K.ly[t]=x;K.mip[t].v=true;c=Cut{};}
/// Cuts down one large picture that has been left alone for a second. True when there is more to do.
static bool cutOne(){if(noCut||!K.w)return false;bool more=false;uint32_t now=nowms();for(int t=0;t<MAXL;t++){if(!K.ly[t])continue;if(cutGen[t]!=K.mip[t].gen){cutAt[t]=cutGen[t]?now:now-1000;cutGen[t]=K.mip[t].gen;} /* just made: at once. Changed: it may well change again */const LState&z=K.ls[t];if(!z.ok||z.soft||!z.over.empty()||K.job==t||K.dirt[t])continue;if(now-cutAt[t]<1000){more=true;continue;}
  Box b=paintOf(K,t,z.m);Cut c;if(b.empty())c.none=true;else{b={b.x0&~63,b.y0&~63,std::min(K.w,(b.x1+63)&~63),std::min(K.h,(b.y1+63)&~63)};if(b.x0<=0&&b.y0<=0&&b.x1>=K.w&&b.y1>=K.h)continue;c.at=b;c.t=tex(b.x1-b.x0,b.y1-b.y0,PF,1,true);if(!c.t)return false;
   id<MTLBlitCommandEncoder>o=[cmd() blitCommandEncoder];[o copyFromTexture:K.ly[t] sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(b.x0,b.y0,0)sourceSize:MTLSizeMake(b.x1-b.x0,b.y1-b.y0,1)toTexture:c.t destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];[o generateMipmapsForTexture:c.t];[o endEncoding];}K.mip[t].v=false;
  if(!cutSpare)cutSpare=K.ly[t];K.ly[t]=nil;cutK[t]=c;return true;}
 if(!more)cutSpare=nil;return more;}
/// Shows the large picture of a layer through encoder `e`; w: the view, as warp() gives it. The quads that follow draw it.
static bool showK(id<MTLRenderCommandEncoder>e,int t,float*w){const Cut&c=cutK[t];if(c.none)return false;if(c.t){w[6]-=c.at.x0;w[10]-=c.at.y0;}[e setFragmentBytes:w length:64 atIndex:2];[e setFragmentTexture:c.t?c.t:K.ly[t] atIndex:0];return true;}
