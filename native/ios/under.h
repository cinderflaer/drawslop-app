// Paint of the stroke under the pen that is there already goes into the same pass as the dabs that come over it. On empty ground laying it over
// is the same as copying it, to the bit, and the chip fetches and keeps the new end once instead of four times.
#pragma once
struct Under{const Part*p;Box b;};static std::vector<Under>under; // for the next paint(), lowest first
static Box onBoth(const Part&f,const Part&t,Box b){return meet(b,meet({f.at.x0,f.at.y0,f.at.x0+f.p->w,f.at.y0+f.p->h},{t.at.x0,t.at.y0,t.at.x0+t.p->w,t.at.y0+t.p->h}));}
static void joinIn(id<MTLRenderCommandEncoder>e,const Part&f,const Part&t,Box b,const Con&c){b=onBoth(f,t,b);if(b.empty())return;Con k=c;k.k[8]=t.p->w;k.k[9]=t.p->h;k.k[10]=1.f/t.p->w;k.k[11]=1.f/t.p->h;float q[4]={(float)(b.x0-t.at.x0),(float)(b.y0-t.at.y0),(float)(b.x1-t.at.x0),(float)(b.y1-t.at.y0)};int o[2]={t.at.x0-f.at.x0,t.at.y0-f.at.y0};
 [e setViewport:MTLViewport{0,0,(double)t.p->w,(double)t.p->h,0,1}];[e setRenderPipelineState:t.p->lean?pLean:pJoin];[e setVertexBytes:q length:16 atIndex:0];[e setVertexBytes:&k length:sizeof k atIndex:1];[e setFragmentBytes:o length:8 atIndex:2];[e setFragmentTexture:f.p->c atIndex:0];[e setFragmentTexture:f.p->m atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
