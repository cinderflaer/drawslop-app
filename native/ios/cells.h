// Layers that are quick to paint are painted whole, before all others. One that takes many frames comes in five pieces: first a small one where the
// fingers zoomed in, for that is where one looks; then what is above and below it, then the sides. The layers take turns, so a piece gets sharp in all
// of them before the next one is begun. Where what stands in is coarse all but the first come at half the size before that, a quarter of the work.
// A layer of thick paint is one piece: its light is worked out over whole strokes.
static const int CELLN=5;static float aimX=.5f,aimY=.5f; // where on the screen the first piece lies, 0 to 1
static Box cellAt(const Set&s,int n,bool one){if(one)return n?Box{0,0,0,0}:Box{0,0,s.w,s.h};float l=std::clamp(aimX-.15f,0.f,.7f),t=std::clamp(aimY-.2f,0.f,.6f);int x0=(int)(s.w*l),x1=(int)(s.w*(l+.3f)),y0=(int)(s.h*t),y1=(int)(s.h*(t+.4f));
 return n==0?Box{x0,y0,x1,y1}:n==1?Box{x0,0,x1,y0}:n==2?Box{x0,y1,x1,s.h}:(n==3)==(aimX<=.5f)?Box{x1,0,s.w,s.h}:Box{0,0,x0,s.h};}
/// The place that stayed where it was when the view went from `was` to `now`: between the fingers of a zoom. The middle when there is none.
static void aim(const float*was,const float*now,float w,float h){float q[8];warp(was,now,q);float a=1-q[0],b=-q[1],c=-q[4],d=1-q[5],det=a*d-b*c;aimX=aimY=.5f;if(fabsf(det)<.01f)return;float x=(q[2]*d-b*q[6])/det/w,y=(a*q[6]-c*q[2])/det/h;if(x>-.2f&&x<1.2f&&y>-.2f&&y<1.2f){aimX=std::clamp(x,0.f,1.f);aimY=std::clamp(y,0.f,1.f);}}
/// Whether a layer has any paint near `b`.
static bool paintIn(const Set&s,const LState&z,const float*m,Box b){if(b.empty())return false;Box r;for(auto&i:z.it)if(worldBox(m,i.b[0],i.b[1],i.b[2],i.b[3],204,s,r)&&!meet(grown(r,204),b).empty())return true;return false;}
/// Goes on with the cells of layer `t`, for about `left` pixels. True when some of it can be seen.
static bool cells(Set&s,const DsFrame&f,const DsDraw*d,size_t a,size_t k,int t,float&left,float most,bool turn){LState&z=s.ls[t];bool any=false;const uint64_t key=itemsKey(z.it);
 while(left>0){auto real_=[&]{return z.half||(!z.cells&&!z.one);}; // the first piece is painted as it is at once
  while(z.cells<CELLN&&(!paintIn(s,z,f.m,cellAt(s,z.cells,z.one))||(!real_()&&s.job!=t&&covered(s,t,f.m,key,cellAt(s,z.cells,z.one),.3f))))z.cells++;
  if(z.cells>=CELLN){z.cells=z.one||z.half?0:1;if(!z.half){z.half=true;return any;}z.soft=0;s.mip[t]=true;if(s.job==t)s.job=-1;return true;}
  Box b=cellAt(s,z.cells,z.one);DsFrame g=f;Box in=b;const bool real=real_();if(!real){for(int i=0;i<6;i++)g.m[i]*=.5f;in={b.x0/2-2,b.y0/2-2,(b.x1+1)/2+2,(b.y1+1)/2+2};in=meet(in,{0,0,(s.w+1)/2+2,(s.h+1)/2+2});}
  if(s.job<0){if(!turn||left<=most*.25f)return any;s.job=t;s.band=0;s.in=false;s.lost.clear();s.jobAt=0;s.part=false;s.jobCell=true;s.jobHalf=!real;memcpy(s.jobM,f.m,24);if(!s.back)s.back=tex(s.w,s.h,PF,1,true);id<MTLRenderCommandEncoder>e=onto(s.back,true);[e setScissorRect:rect(meet(in,{0,0,s.w,s.h}))];quad(e,pZero);[e endEncoding];}
  if(s.job!=t)return any;
  if(!z.one||!real){only=in;sameSpot=real;}bool all=onwards(s,con(s,g,false),g.m,d,a,k,left);only={0,0,1<<20,1<<20};sameSpot=false;if(!all)return any;
  if(!real){float w[16]={1};w[3]=1;warp(g.m,f.m,w+4);id<MTLRenderCommandEncoder>e=onto(s.ly[t],true);[e setScissorRect:rect(b)];[e setFragmentBytes:w length:64 atIndex:2];[e setFragmentTexture:s.back atIndex:0];quad(e,pWarp[0]);[e endEncoding];standIns(s,t,f.m,key,zoom(f.m)*.5f,b);s.mip[t].in(b);}
  else if(z.one){std::swap(s.back,s.ly[t]);s.mip[t]=true;}
  else{id<MTLBlitCommandEncoder>o=[cmd() blitCommandEncoder];[o copyFromTexture:s.back sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(b.x0,b.y0,0)sourceSize:MTLSizeMake(b.x1-b.x0,b.y1-b.y0,1)toTexture:s.ly[t] destinationSlice:0 destinationLevel:0 destinationOrigin:MTLOriginMake(b.x0,b.y0,0)];[o endEncoding];s.mip[t].in(b);}
  s.job=-1;z.cells++;any=true;turn=false;}
 return any;}
