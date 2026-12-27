// Pictures for files: layers are painted one after the other and laid down at once. Until now every layer had a picture of its own in the full size of
// the export, all at the same time: sixty layers of 2400 x 2400 came to 1.8 GB. Now it is one, and one more for a layer that others are clipped to.
#pragma once
static void flat(Set&s,const DsFrame&f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd){Con c=con(s,f,false);s.drawn=true;s.job=-1;
 {id<MTLRenderCommandEncoder>e=[cmd() renderCommandEncoderWithDescriptor:pass(s.ac)];[e setFragmentBytes:&c length:sizeof c atIndex:1];quad(e,pArt);if(photoT&&f.photo_a>0){float k[16]={};memcpy(k,f.photo,16);k[4]=f.photo_a;[e setFragmentBytes:k length:64 atIndex:2];[e setFragmentTexture:photoT atIndex:0];quad(e,pPhoto);}[e endEncoding];}
 id<MTLTexture>one=nil,under=nil;bool base=false;uint32_t baseG=0;
 for(size_t i=0;i<nl;i++){const DsLayer&q=l[i];bool on=q.visible&&q.count;if(!q.clip){base=on;baseG=q.grain;}if(!on||(q.clip&&!base))continue;
  bool held=false;if(!q.clip)for(size_t j=i+1;j<nl&&l[j].clip&&!held;j++)held=l[j].visible==1&&l[j].count;if(q.visible==2&&!held)continue;
  id<MTLTexture>__strong&t=held?under:one;if(!t)t=tex(s.w,s.h,PF,1,false);size_t a=q.first,k=std::min<size_t>(a+q.count,nd);while(k>a&&d[k-1].src==1)k--;layerAt=a;layerEnd=k;run(s,c,f.m,d,a,k,t,false);if(q.visible==2)continue;
  float w[16]={q.opacity,(float)q.blend,(float)(q.clip?1:0),0},pal[4];w[7]=q.grain;w[11]=q.clip?baseG:0;for(int j=0;j<4;j++)pal[j]=q.ink[j]>0xffffff?-1.f:(float)q.ink[j];id<MTLTexture>b=q.clip?under:t;
  auto r=pass(s.ac);r.colorAttachments[0].loadAction=MTLLoadActionLoad;id<MTLRenderCommandEncoder>e=nil;
#if TARGET_OS_SIMULATOR
  id<MTLTexture>u=soFar(s.ac);e=[cmd() renderCommandEncoderWithDescriptor:r];[e setFragmentTexture:u atIndex:3];
#else
  e=[cmd() renderCommandEncoderWithDescriptor:r];
#endif
  [e setFragmentBytes:&c length:sizeof c atIndex:1];[e setFragmentBytes:pal length:16 atIndex:3];if(grV.size()>255&&grV[255])[e setFragmentTexture:grV[255]atIndex:4];[e setFragmentBytes:w length:64 atIndex:2];[e setFragmentTexture:t atIndex:0];[e setFragmentTexture:t atIndex:1];[e setFragmentTexture:b atIndex:2];quad(e,pComp);[e endEncoding];if(work>slice()*.5f)breathe();}
 if(sheetT&&f.sheet[0]>0&&f.sheet[1]>0){float k[4]={f.sheet[0],f.sheet[1],f.sheet[2],(float)sheetG};auto r=pass(s.ac);r.colorAttachments[0].loadAction=MTLLoadActionLoad;id<MTLRenderCommandEncoder>e=[cmd() renderCommandEncoderWithDescriptor:r];[e setFragmentBytes:&c length:sizeof c atIndex:1];[e setFragmentBytes:k length:16 atIndex:2];[e setFragmentTexture:sheetT atIndex:0];quad(e,pSheet);[e endEncoding];}}
