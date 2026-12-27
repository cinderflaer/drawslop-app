// Counts what a frame costs besides paint, for the Mac test host only. DS_PASSES=1 prints one line per frame: how many passes, and how many
// screens' worth of pixels they fetch, keep and copy; DS_PASSES=2 names every pass. It looks over Metal's shoulder, so the renderer knows nothing of it.
#pragma once
#if !TARGET_OS_IPHONE
#import <objc/runtime.h>
static const int passesOn=getenv("DS_PASSES")?atoi(getenv("DS_PASSES")):0;
static struct{int n,blits,mips;double load,store,copy,mip,shade,now;std::string log;}pc;
static double screens(double px){return px/std::max(1.,(double)cw*ch);}
template<class F>static void over(Class c,SEL s,F make){Method m=class_getInstanceMethod(c,s);if(!m)return;IMP was=method_getImplementation(m);method_setImplementation(m,imp_implementationWithBlock(make(was)));}
static void passLine(const char*f,...){if(passesOn<2)return;char b[300];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);pc.log+=b;}
static void countPasses(){if(!passesOn)return;id<MTLCommandBuffer>c=[CQ commandBuffer];SEL s=@selector(renderCommandEncoderWithDescriptor:);
 over(object_getClass(c),s,^(IMP was){return^id(id me,MTLRenderPassDescriptor*r){double w=0,h=0,l=0,k=0;for(int i=0;i<2;i++){auto a=r.colorAttachments[i];if(!a.texture)continue;w=r.renderTargetWidth?r.renderTargetWidth:a.texture.width;h=r.renderTargetHeight?r.renderTargetHeight:a.texture.height;double z=w*h*(a.texture.pixelFormat==MTLPixelFormatRGBA16Float?2:1);if(a.loadAction==MTLLoadActionLoad)l+=z;if(a.storeAction!=MTLStoreActionDontCare)k+=z;}
  pc.n++;pc.now=w*h;pc.load+=screens(l);pc.store+=screens(k);passLine("  pass %.0fx%.0f%s load %.2f store %.2f\n",w,h,r.stencilAttachment.texture?" 4x":"",screens(l),screens(k));return((id(*)(id,SEL,id))was)(me,s,r);};});
 id<MTLBlitCommandEncoder>b=[c blitCommandEncoder];SEL q=@selector(copyFromTexture:sourceSlice:sourceLevel:sourceOrigin:sourceSize:toTexture:destinationSlice:destinationLevel:destinationOrigin:),g=@selector(generateMipmapsForTexture:);
 over(object_getClass(b),q,^(IMP was){return^void(id me,id t,NSUInteger x,NSUInteger y,MTLOrigin o,MTLSize z,id u,NSUInteger v,NSUInteger w,MTLOrigin p){pc.blits++;pc.copy+=screens(z.width*z.height);passLine("  copy %zux%zu\n",(size_t)z.width,(size_t)z.height);((void(*)(id,SEL,id,NSUInteger,NSUInteger,MTLOrigin,MTLSize,id,NSUInteger,NSUInteger,MTLOrigin))was)(me,q,t,x,y,o,z,u,v,w,p);};});
 over(object_getClass(b),g,^(IMP was){return^void(id me,id<MTLTexture>t){pc.mips++;double a=t.width*t.height*(t.pixelFormat==MTLPixelFormatRGBA16Float?2.:1.);pc.mip+=screens(a);passLine("  mips %zux%zu\n",(size_t)t.width,(size_t)t.height);((void(*)(id,SEL,id))was)(me,g,t);};});[b endEncoding];
 MTLRenderPassDescriptor*z=[MTLRenderPassDescriptor renderPassDescriptor];z.colorAttachments[0].texture=tex(16,16,PF,1,false);id<MTLRenderCommandEncoder>e=[c renderCommandEncoderWithDescriptor:z];
 over(object_getClass(e),@selector(setScissorRect:),^(IMP was){return^void(id me,MTLScissorRect x){pc.now=x.width*x.height;passLine("   in %zu,%zu %zux%zu\n",(size_t)x.x,(size_t)x.y,(size_t)x.width,(size_t)x.height);((void(*)(id,SEL,MTLScissorRect))was)(me,@selector(setScissorRect:),x);};});
 over(object_getClass(e),@selector(drawPrimitives:vertexStart:vertexCount:),^(IMP was){return^void(id me,MTLPrimitiveType t,NSUInteger a,NSUInteger n){if(!a&&n==3){pc.shade+=screens(pc.now);passLine("   quad %.2f\n",screens(pc.now));}((void(*)(id,SEL,MTLPrimitiveType,NSUInteger,NSUInteger))was)(me,@selector(drawPrimitives:vertexStart:vertexCount:),t,a,n);};});[e endEncoding];pc={};}
static void tellPasses(){if(!passesOn)return;printf("passes %d shade %.2f load %.2f store %.2f copies %d %.2f mips %d %.2f\n%s",pc.n,pc.shade,pc.load,pc.store,pc.blits,pc.copy,pc.mips,pc.mip,pc.log.c_str());pc={};}
#endif
