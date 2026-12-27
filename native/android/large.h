// A picture for a file. A large one is painted in bands, as on the iPad: with all it takes to paint, one of 8192 x 8192 asks for over 3 GB in one go, and
// Android then closes the app, or the picture stays empty. A band has a rim that is thrown away; rims are whole squares of 64, so the smaller copies fall the same.
#pragma once
API uint32_t ds_left(void);
static const UINT RIM=64;
/// How many lines go in one go. n: roughly how many pictures of 4 bytes a dot are there at once.
static UINT bandOf(UINT w,UINT h,const std::vector<DsLayer>&v){double n=2*ms+12;for(auto&l:v)if(l.visible)n+=1.4;double left=ds_left();
 // What smudges carry and what lies under them comes on top of it.
 for(auto&x:ld)if(left>0&&x.kind==7&&x.count){size_t has=0;for(auto&p:carries)has+=p.second->bytes();left=std::max(1.,left-400-(double)(std::max(has,(size_t)320<<20)-has)/1048576);break;}
 double file=(double)w*h*8/1048576,most=left>0?std::clamp(left-file-300,128.,1200.):600,k=most*1048576/(w*4.*n);
 return k>=h?h:std::max(256u,((UINT)k&~63u)>2*RIM?((UINT)k&~63u)-2*RIM:0u);}
/// Whether all that was asked of the chip could be done.
static bool glFine(){return !gone()&&!lacking&&!scant&&!torn;}
/// The picture, where the processor can read it, or 0: never one with something missing. What it was painted with is gone by then: packing takes room too.
static ID3D11Texture2D*large(const DsFrame&f,const std::vector<DsLayer>&v,UINT w,UINT h){if(glGone)return 0;D3D11_TEXTURE2D_DESC d={w,h,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};ID3D11Texture2D*o=0;D->CreateTexture2D(&d,0,&o);if(!o)return 0;
 for(UINT band=bandOf(w,h,v);;){const bool cut=band<h;if(cut)basesGone(0);tw=w;th=cut?band+2*RIM:h;glFine();lacking=scant=torn=false;texs();bool ok=glFine();
  for(UINT y=0;ok&&y<h;y+=band){const UINT top=y?y-RIM:0;DsFrame g=f;g.m[5]-=(float)top;g.h=(float)th;stamp++;int a=scene(&g,v.data(),v.size(),ld.data(),ld.size(),true);
   D3D11_BOX b={0,y-top,0,w,y-top+std::min(band,h-y),1};C->CopySubresourceRegion(o,0,0,y,0,acT[a],0,&b);ok=glFine();}
  fileGone();torn=false;if(!ok)carries.clear();/* what smudges carry may miss something too, and takes room */for(auto&q:ls)q.ok=false;job.t=-1;tw=th=0;if(cut||!ok){basesGone(0);sheetsGone();for(auto&b:befs){SAFE(b.v);SAFE(b.t);}}if(ok)return o;
  const UINT was=std::min(band,h);logf("picture %ux%u: no room for %u lines at a time",w,h,was);if(was<=256||gone()){SAFE(o);return 0;}band=std::max(256u,was/2&~63u);}}
