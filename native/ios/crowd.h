// Room for the buffers of the stroke under the pen. Each mirror image has its own, as large as the part of the screen it covers.
#pragma once
static bool crowded;static int thinBy; // crowded: one of them did not fit; thinBy: how many times the live stroke is kept at half the size
static size_t accMost(){
#if TARGET_OS_IPHONE
 static size_t most;static uint64_t at=~0ull;if(at==~0ull||stamp-at>60){at=stamp;most=std::clamp<size_t>(os_proc_available_memory()/5,ACC_LEAST,384u<<20);}return most;
#else
 static const size_t most=(size_t)(getenv("DS_LIVE")?atoi(getenv("DS_LIVE")):384)<<20;return most; // DS_LIVE=128 is an iPad that is short of memory
#endif
}
/// A buffer at half the size.
static Part halved(const Part&f,bool mip){Part t;if(!f.p)return t;bool slim=f.p->lean;auto half=[](int v){return v>=0?v/2:-((1-v)/2);};Box b={half(f.at.x0),half(f.at.y0),0,0};int w=(std::min(f.at.x1-f.at.x0,f.p->w)+3)/2,h=(std::min(f.at.y1-f.at.y0,f.p->h)+3)/2;t.p=slim?takeLean(w,h):take(w,h,mip);if(!t.p)return t;t.at={b.x0,b.y0,b.x0+t.p->w,b.y0+t.p->h};t.p->last=stamp;
 auto r=[MTLRenderPassDescriptor renderPassDescriptor];r.colorAttachments[0].texture=t.p->c;r.colorAttachments[1].texture=t.p->m;for(int i=0;i<2;i++){r.colorAttachments[i].loadAction=MTLLoadActionClear;r.colorAttachments[i].clearColor=MTLClearColorMake(0,0,0,0);r.colorAttachments[i].storeAction=MTLStoreActionStore;}
 Con k={};k.k[8]=t.p->w;k.k[9]=t.p->h;k.k[10]=1.f/t.p->w;k.k[11]=1.f/t.p->h;float q[4]={0,0,(float)t.p->w,(float)t.p->h};int o[2]={2*b.x0-f.at.x0,2*b.y0-f.at.y0};
 id<MTLRenderCommandEncoder>e=[cmd() renderCommandEncoderWithDescriptor:r];[e setRenderPipelineState:slim?pHalfL:pHalf];[e setVertexBytes:q length:16 atIndex:0];[e setVertexBytes:&k length:sizeof k atIndex:1];[e setFragmentBytes:o length:8 atIndex:2];[e setFragmentTexture:f.p->ink() atIndex:0];[e setFragmentTexture:f.p->top() atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];[e endEncoding];if(mip)mips(t.p->c);return t;}
/// From now on the live stroke is kept that small. What is painted of it goes along.
static void thinned(int by){if(by==thinBy)return;if(by==thinBy+1)for(auto&a:accs){bool mip=a.p.p?a.p.p->mip:a.old.p?a.old.p->mip:a.mid.p?a.mid.p->mip:false;auto small=[](Box b){return b.empty()?Box{0,0,0,0}:Box{(int)floorf(b.x0*.5f)-1,(int)floorf(b.y0*.5f)-1,(int)ceilf(b.x1*.5f)+1,(int)ceilf(b.y1*.5f)+1};};
  for(Part*p:{&a.p,&a.old,&a.mid})if(p->p)*p=halved(*p,mip);auto in=[&](Box b,const Part&p){b=small(b);return p.p?meet(b,p.at):Box{0,0,0,0};};a.at=in(a.at,a.p);a.had=in(a.had,a.old);a.has=in(a.has,a.mid);for(float&x:a.view)x*=.5f;a.g=Cells{};a.anew=true;}
 thinBy=by;}
