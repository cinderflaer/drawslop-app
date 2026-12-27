// What was cut, rubbed out or undone is mostly a small part of a layer. That part alone is painted again, and a layer where nothing changed not at all: as on the
// iPad (differs() and `only` in host_ios.mm). Without it every cut made a heavy layer start over, and nothing of it was seen until the pen was lifted.
// Only for layers that are too much for one frame: the others are painted whole, as ever.
#pragma once
/// What is on the picture of a layer, told apart by everything that says how it looks and where it lies.
struct Item{uint64_t id;float b[4];};static std::vector<Item>items[MAXL];
static void itemsGone(){for(auto&v:items)v.clear();}
static Item itemOf(const DsDraw*d,size_t q){const DsDraw&x=d[q];Item o={hash(&x,sizeof x,x.kind==7?keyOf(d,q):idAt(d,q)),{x.x0,x.y0,x.x1,x.y1}};return o;}
static void grow(D3D11_RECT&r,LONG p){r.left=std::max<LONG>(0,r.left-p);r.top=std::max<LONG>(0,r.top-p);r.right=std::min((LONG)tw,r.right+p);r.bottom=std::min((LONG)th,r.bottom+p);}
/// Where the picture with `was` on it differs from one with `now`: empty when nowhere. False when that can't be told, for what stayed has another order.
static bool differs(const std::vector<Item>&was,const std::vector<Item>&now,const float*m,D3D11_RECT&o){std::vector<uint64_t>p,q,u,v;for(auto&i:was)p.push_back(i.id);for(auto&i:now)q.push_back(i.id);std::sort(p.begin(),p.end());std::sort(q.begin(),q.end());o={(LONG)tw,(LONG)th,0,0};
 auto add=[&](const Item&i){D3D11_RECT r;if(!screenBox(m,i.b[0],i.b[1],i.b[2],i.b[3],r))return;grow(r,8);o.left=std::min(o.left,r.left);o.top=std::min(o.top,r.top);o.right=std::max(o.right,r.right);o.bottom=std::max(o.bottom,r.bottom);};
 for(auto&i:was)if(std::binary_search(q.begin(),q.end(),i.id))u.push_back(i.id);else add(i);for(auto&i:now)if(std::binary_search(p.begin(),p.end(),i.id))v.push_back(i.id);else add(i);return u==v;}
/// Rough work for draw `x` when only that part is painted.
static float partCost(const DsDraw&x,const float*m){D3D11_RECT r;if(!x.count||x.kind==8||!screenBox(m,x.x0,x.y0,x.x1,x.y1,r)||!inPart(r))return 0;if(x.kind!=4&&x.kind!=5)return drawCost(x,m);const float z=fabsf(m[0]*m[4]-m[1]*m[3]),all=std::max(1.f,(x.x1-x.x0)*(x.y1-x.y0)*z);
 if(x.kind==4)partOf(x.row,m,r);const float in=(float)std::max<LONG>(0,r.right-r.left)*std::max<LONG>(0,r.bottom-r.top);return x.cost*256.f*z*std::min(1.f,in/all)+x.count*40.f+in*2+60000;}
/// Brings the picture of layer `t` up to date, draws a to c of `d`, when only a part of it changed and that is no more than `left`. False: paint it whole.
static bool mendPart(const DsFrame*f,const DsDraw*d,UINT a,UINT c,int t,float&left,bool&changed){LState&z=ls[t];if(!z.ok||memcmp(z.m,f->m,24)||items[t].size()!=z.n)return false;
 float est=0;for(UINT q=a;q<c;q++){est+=drawCost(d[q],f->m);if(d[q].kind==9)return false;}if(est<=left&&!unknownMix(d,a,c))return false;
 std::vector<Item>now;now.reserve(c-a);for(UINT q=a;q<c;q++)now.push_back(itemOf(d,q));D3D11_RECT r;if(!differs(items[t],now,f->m,r))return false;
 if(r.right>r.left&&r.bottom>r.top){if(unknownMix(d,a,c))return false;part=r;partly=true;struct Off{~Off(){partly=false;}}off;est=0;for(UINT q=a;q<c;q++){est+=partCost(d[q],f->m);D3D11_RECT v;if(d[q].kind==8&&screenBox(f->m,d[q].x0,d[q].y0,d[q].x1,d[q].y1,v)&&inPart(v))est+=tw*(float)th;}if(est>left)return false;
  resolved(ex.backT,ex.backV);if(!ex.backT)return false;left-=est;again(f);begin(0,0,0);drawRun(f,d,a,c);finish(ex.backT);D3D11_BOX b={(UINT)r.left,(UINT)r.top,0,(UINT)r.right,(UINT)r.bottom,1};C->CopySubresourceRegion(lyT[t],0,r.left,r.top,0,ex.backT,0,&b);z.due=changed=true;}
 z.n=c-a;items[t]=std::move(now);if(job.t==t)job.t=-1;return true;}
/// Keeps what is on a layer that is up to date. Draws that were there already stay as they are until the app says that it changed.
static void noteItems(const DsDraw*d,UINT a,UINT c,int t){auto&v=items[t];v.resize(std::min<size_t>(v.size(),c-a));for(UINT q=a+(UINT)v.size();q<c;q++)v.push_back(itemOf(d,q));}
