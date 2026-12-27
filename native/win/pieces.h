// Pieces for the exports: many are asked for before the first is fetched. The chip paints them in that order while the app goes on; only who fetches one waits.
// A layer that is not dirty goes on where the last piece ended: the same place, and more strokes.
#pragma once
struct Going{UINT w,h;ID3D11Texture2D*t;};static std::map<int32_t,Going>going;static int32_t goingN;static std::vector<Going>idle_;
/// A picture the processor can read, one used before when there is one of this size.
static ID3D11Texture2D*readable(UINT w,UINT h){for(size_t i=0;i<idle_.size();i++)if(idle_[i].w==w&&idle_[i].h==h){ID3D11Texture2D*t=idle_[i].t;idle_.erase(idle_.begin()+i);return t;}D3D11_TEXTURE2D_DESC d={w,h,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ};ID3D11Texture2D*t=0;D->CreateTexture2D(&d,0,&t);return t;}
static void readDone(UINT w,UINT h,ID3D11Texture2D*t){if(idle_.size()>=6){SAFE(idle_[0].t);idle_.erase(idle_.begin());}idle_.push_back({w,h,t});}
static TS rg=[]{TS t={};t.old=true;return t;}();
static void piecesGone(){for(auto&g:going)SAFE(g.second.t);going.clear();for(auto&g:idle_)SAFE(g.t);idle_.clear();}
/// Paints it and has it copied to where the processor can read it. Nobody has waited yet.
static ID3D11Texture2D*piece(const DsFrame*f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd){UINT w=(UINT)f->w,h=(UINT)f->h;if(!w||!h||w>4096||h>4096||!vbS)return 0;stamp++;auto oj=job;swapset(rg);inNav=true;struct Back{decltype(oj)&j;~Back(){swapset(rg);inNav=false;job=j;}}back{oj};if(tw!=w||th!=h){tw=w;th=h;texs();}
 int a=scene(f,l,nl,d,nd,true);if(!acT[a])return 0;ID3D11Texture2D*t=readable(w,h);if(t)C->CopyResource(t,acT[a]);return t;}
API int32_t ds_region(const DsFrame*f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd,uint8_t*o,size_t n){if(!n){swapset(rg);drop();for(auto&q:ls)q.ok=false;tw=th=0;swapset(rg);piecesGone();return 0;}UINT w=(UINT)f->w,h=(UINT)f->h;if(n<(size_t)w*h*4)return 0;
 ID3D11Texture2D*t=piece(f,l,nl,d,nd);if(!t)return 0;D3D11_MAPPED_SUBRESOURCE m;int ok=0;if(SUCCEEDED(C->Map(t,0,D3D11_MAP_READ,0,&m))){for(UINT y=0;y<h;y++)memcpy(o+(size_t)y*w*4,(uint8_t*)m.pData+(size_t)y*m.RowPitch,(size_t)w*4);C->Unmap(t,0);ok=1;}readDone(w,h,t);return ok;}
API int32_t ds_region_go(const DsFrame*f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd){toCome=goOn=nl==1;ID3D11Texture2D*t=piece(f,l,nl,d,nd);toCome=goOn=false;if(!t)return 0;C->Flush();going[++goingN]={(UINT)f->w,(UINT)f->h,t};return goingN;}
API int32_t ds_region_get(int32_t id,uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint64_t at,uint64_t row,uint8_t*o,size_t n){auto i=going.find(id);if(i==going.end())return 0;Going g=i->second;going.erase(i);D3D11_MAPPED_SUBRESOURCE m;
 bool ok=x+w<=g.w&&y+h<=g.h&&!(h&&at+(h-1)*row+w*4>n);if(ok&&w&&h){ok=SUCCEEDED(C->Map(g.t,0,D3D11_MAP_READ,0,&m));if(ok){for(uint32_t v=0;v<h;v++)memcpy(o+at+v*row,(uint8_t*)m.pData+(size_t)(y+v)*m.RowPitch+x*4,w*4);C->Unmap(g.t,0);}}readDone(g.w,g.h,g.t);return ok;}
