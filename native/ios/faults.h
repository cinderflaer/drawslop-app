// Faults on purpose, for the Mac test host only: on the iPad all of this is empty.
// DS_FAULT=kind@frame[,kind@frame...], frames counted from 1 (the log says which frame is which with DS_WATCH):
//  geo   the last pass gets more triangles than the chip can hold, a real failed frame ("too much geometry"), as giant brushes can cause on an old chip
//  layer the same in the first pass from then on that paints a layer, so what later frames build on is lost as well
//  none  no picture to draw in came in time   size  it came in another size
// DS_WATCH=1 looks at every frame on "the screen" and tells how much of the interface and of the canvas changed since the one before.
// DS_DEEP=1 lets frames overlap as on the iPad, instead of waiting for each.
#pragma once
#if TARGET_OS_IPHONE
static void faultFrame(const DsVtx*,size_t,const DsVtx*,size_t){}
static void faultPass(id<MTLRenderCommandEncoder>){}
static void faultLayer(id<MTLRenderCommandEncoder>){}
static bool odd(){return false;}
#else
static int frameNo;static std::vector<std::pair<std::string,int>>faults;static const bool watching=getenv("DS_WATCH"),deep=getenv("DS_DEEP");
static bool odd(){return watching||!faults.empty();} // every frame counts then
static bool fault(const char*k){for(auto&f:faults)if(f.first==k&&f.second==frameNo)return true;return false;}
static void faultFrame(const DsVtx*a,size_t n,const DsVtx*b,size_t m){static bool once=false;if(!once){once=true;const char*s=getenv("DS_FAULT");char k[32];int f,u;while(s&&sscanf(s,"%31[^@]@%d%n",k,&f,&u)==2){faults.push_back({k,f});s+=u;if(*s==',')s++;}}
 frameNo++;if(!watching)return;size_t bad=0;for(int j=0;j<2;j++){const DsVtx*v=j?b:a;size_t c=j?m:n;for(size_t i=0;i<c;i++){const float*q=&v[i].x;for(int z=0;z<7;z++)if(!std::isfinite(q[z])||fabsf(q[z])>1e8f){bad++;break;}}}if(bad)printf("watch frame %d: %zu vertices are not numbers\n",frameNo,bad);}
/// Fills the pass with triangles over the whole picture: beyond what can be kept for it, the chip gives up on the command buffer.
static void flood(id<MTLRenderCommandEncoder>e){static id<MTLRenderPipelineState>p;if(!p){NSError*x=nil;id<MTLLibrary>l=[D newLibraryWithSource:@"#include <metal_stdlib>\nusing namespace metal;struct P{float4 p[[position]];float4 a,b,c;};vertex P v(uint i[[vertex_id]]){uint t=i/3,k=i%3;float x=float(t%997)/997*2-1;P o;o.p=float4(k==0?x:k==1?x+.6:-x,k==0?-1:k==1?1:.9,0,1);o.a=o.b=o.c=o.p;return o;}fragment float4 f(P i[[stage_in]]){return i.a*1e-9;}" options:nil error:&x];p=pipe(l,@"v",@"f",4,false,1,&x);}
 [e setRenderPipelineState:p];[e setDepthStencilState:dOff];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:4500000];}
static void faultPass(id<MTLRenderCommandEncoder>e){if(fault("geo"))flood(e);}
static void faultLayer(id<MTLRenderCommandEncoder>e){for(auto&f:faults)if(f.first=="layer"&&frameNo>=f.second){f.second=1<<30;printf("watch frame %d: layer spoiled\n",frameNo);flood(e);}}
/// The next picture to draw in, one of three as on the iPad. In a test it starts out as noise: what is not drawn over is seen.
static id<MTLTexture>screen(int w,int h){static id<MTLTexture>s[3];static int at;if(fault("none"))return nil;if(fault("size"))w-=64;if(!watching)at=0;else at=(at+1)%3;if(!s[at]||(int)s[at].width!=w||(int)s[at].height!=h)s[at]=tex(w,h,PF,1,false);
 if(watching||!faults.empty()){id<MTLCommandBuffer>c=[CQ commandBuffer];MTLRenderPassDescriptor*r=[MTLRenderPassDescriptor renderPassDescriptor];r.colorAttachments[0].texture=s[at];r.colorAttachments[0].loadAction=MTLLoadActionClear;r.colorAttachments[0].clearColor=MTLClearColorMake(1,.75,.95,1);r.colorAttachments[0].storeAction=MTLStoreActionStore;[[c renderCommandEncoderWithDescriptor:r]endEncoding];[c commit];}return s[at];}
/// Compares what is on the screen with the frame before: the bars along the top and the left, and the rest.
static bool png(NSString*,id<MTLTexture>,bool,float=0,float=0);
/// DS_WATCH_PICS=folder keeps a picture of each flash and of the frame before it.
static void watch(){if(!watching||!shot)return;static std::vector<uint32_t>was;int w=(int)shot.width,h=(int)shot.height;id<MTLBuffer>b=[D newBufferWithLength:(NSUInteger)w*h*4 options:MTLResourceStorageModeShared];id<MTLCommandBuffer>c=[CQ commandBuffer];id<MTLBlitCommandEncoder>e=[c blitCommandEncoder];[e copyFromTexture:shot sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)sourceSize:MTLSizeMake(w,h,1)toBuffer:b destinationOffset:0 destinationBytesPerRow:w*4 destinationBytesPerImage:(NSUInteger)w*h*4];[e endEncoding];[c commit];[c waitUntilCompleted];
 const uint32_t*q=(const uint32_t*)b.contents;if(was.size()==(size_t)w*h){size_t n[2]={},d[2]={};for(int y=0;y<h;y+=2)for(int x=0;x<w;x+=2){int k=y<96||x<96?0:1;uint32_t i=q[(size_t)y*w+x],j=was[(size_t)y*w+x];int m=0;for(int z=0;z<24;z+=8)m=std::max(m,abs((int)(i>>z&255)-(int)(j>>z&255)));n[k]++;d[k]+=m>24;}double a=100.*d[0]/n[0],g=100.*d[1]/n[1];if(a>50||g>90){if(const char*o=getenv("DS_WATCH_PICS")){static int k;if(k++<8)png([NSString stringWithFormat:@"%s/flash%d.png",o,frameNo],shot,false);}printf("watch frame %d: FLASH, interface %.0f%% canvas %.0f%% changed\n",frameNo,a,g);}else if(getenv("DS_WATCH")[0]=='2')printf("watch frame %d: interface %.1f%% canvas %.1f%%\n",frameNo,a,g);}else if(was.size())printf("watch frame %d: FLASH, the picture has another size\n",frameNo);was.assign(q,q+(size_t)w*h);}
#endif
