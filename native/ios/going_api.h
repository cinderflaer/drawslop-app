API int32_t ds_region_go(const DsFrame*f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd){@autoreleasepool{int w=(int)f->w,h=(int)f->h;if(w<1||h<1||w>4096||h>4096||!vbS||!active||bad)return 0;
#if !TARGET_OS_IPHONE
 away();static int calls;const char*t=getenv("DS_TRIP");if(t&&(atoi(t)<2||++calls%atoi(t)==0))return 0;
#endif
 id<MTLBuffer>b=[D newBufferWithLength:(NSUInteger)w*h*4 options:MTLResourceStorageModeShared];if(!b)return 0;
 // Long strokes are cut in passes by how much work there is so far: each piece starts from nothing, or the cuts fall elsewhere than in ds_region().
 FastWait wait_;float before=work;work=0;stamp++;roomR(w,h,nl>1);
 // A layer that is not dirty goes on where the last piece ended: the same place, and more strokes.
 bool on=nl==1&&!l->dirty&&R.ls[l->tex%MAXL].ok&&!memcmp(R.ls[l->tex%MAXL].m,f->m,24);toCome=nl==1;scene(R,*f,l,nl,d,nd,!on,1e12f);toCome=false;twoLaid=0;work+=before;
 id<MTLBlitCommandEncoder>e=[cmd() blitCommandEncoder];[e copyFromTexture:R.ac sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)sourceSize:MTLSizeMake(w,h,1)toBuffer:b destinationOffset:0 destinationBytesPerRow:w*4 destinationBytesPerImage:(NSUInteger)w*h*4];[e endEncoding];
 going[++goingN]={cmd(),b,w,h};goingPx+=(size_t)w*h;if(goingPx>2000000||work>slice()*.25f){send(nil);goingPx=0;}return goingN;}}
/// Works ahead for a piece whose draws from `from` on are new: about `left` brush pixels, and waits for that. First what its smudges carry and the paint under them; then, when what is
/// new is one heavy stroke, that stroke, in the same portions the screen paints it in, dot for dot the same. Says what to go on with, -1: that was the last of it, -2: nothing had
/// to be done. With nothing `left` it only says whether a smudge still has to be worked out. It never goes back: what is carried may be gone again already where memory is short.
static const int32_t STROKE_NEXT=1<<30;
API int32_t ds_region_ahead(const DsFrame*f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd,int32_t from,float left){@autoreleasepool{int w=(int)f->w,h=(int)f->h;if(nl!=1||from<0||w<1||h<1||w>4096||h>4096||!vbS||!active||bad)return -2;
 const float enough=left;const size_t k=std::min<size_t>(l->count,nd),a=from&~STROKE_NEXT;layerAt=0;layerEnd=nd;stamp++;bool did=false,more=false;int32_t to=from;FastWait wait_;
 if(!(from&STROKE_NEXT)){for(size_t i=a;i<k&&!more;i++){if(d[i].kind!=7||!d[i].count||d[i].src||carries.count(keyOf(d,i)))continue;to=(int32_t)i;if(left<=0){more=true;break;}did=true;more=!carryAhead(d,i,left);}
  if(enough<=0)return more?to:-2;}
 if(!more){size_t q=a;while(q<k&&d[q].kind==8)q++;const DsDraw*y=q+1<k&&d[q+1].kind==5&&d[q+1].count?&d[q+1]:nullptr;
  if(q<k&&q+(y?2:1)==k&&d[q].count&&!d[q].src&&(d[q].kind==4||(d[q].kind==7&&!d[q].more))){roomR(w,h,false);Con c=con(R,*f,false);const LState&z=R.ls[l->tex%MAXL];id<MTLTexture>on=R.ly[l->tex%MAXL];
   const float zz=zoom(f->m),all=(d[q].cost+(y?y->cost:0))*256.f*zz*zz;to=(int32_t)a|STROKE_NEXT;
   if(all>enough||(from&STROKE_NEXT)){if(left<=0)more=true;
    else if(d[q].kind==4){did=true;more=!fill(R,c,f->m,d[q],y,left);}
    else if(!l->dirty&&on&&z.ok&&z.n==q&&!memcmp(z.m,f->m,24)&&carries.count(keyOf(d,q))){uint64_t u=keyOf(d,q);if(u!=layOf){laying[5]={};layOf=u;}did=true;more=!mixAhead(R,c,f->m,d[q],d,q,on,laying[5],true,left,true);}}}}
 if(did&&!finish())return -1;return more?to:did?-1:-2;}}
/// Waits for a piece and copies w x h pixels of it, from x, y on, to where they belong: from byte `at` on, `row` bytes from one line to the next. 0: it got lost.
API int32_t ds_region_get(int32_t id,uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint64_t at,uint64_t row,uint8_t*o,size_t n){@autoreleasepool{auto i=going.find(id);if(i==going.end())return 0;Going g=i->second;going.erase(i);
 if(CB==g.c){send(nil);goingPx=0;}[g.c waitUntilCompleted];asSlow(g.c);if(g.c.error||bad||x+w>(uint32_t)g.w||y+h>(uint32_t)g.h||(h&&at+(h-1)*row+w*4>n))return 0;
 for(uint32_t v=0;v<h;v++){const uint8_t*__restrict q=(const uint8_t*)g.b.contents+((size_t)(y+v)*g.w+x)*4;uint8_t*__restrict p=o+at+v*row;for(uint32_t u=0;u<w;u++){p[u*4]=q[u*4+2];p[u*4+1]=q[u*4+1];p[u*4+2]=q[u*4];p[u*4+3]=q[u*4+3];}}return 1;}}
