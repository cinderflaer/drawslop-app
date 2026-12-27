// What is picked moves as a picture of its own, for Windows and Android: the small sister of native/ios/hand.h. The app sends a layer something is picked
// on once more in two parts (see ds_hands in host.h). Both go through scene() as layers of their own, in places of lyT no layer uses, so what is heavy is
// painted a bit every frame there. Then the two are laid over each other and stand for the layer, until that is right by itself. As long as what stays is
// not painted the picture the layer has stands in for it, with what was picked taken out. So it follows from the first pull on and stays where it is put
// down. Only moving, turning and resizing: with a slider or a bent corner the layer itself is painted, as before.
#pragma once
struct Hand{int of=-1,took=-1,rest=-1;UINT state=0,how=0;float mv[6]={1,0,0,0,1,0},gone[6]={1,0,0,0,1,0};bool show=false,coarse=false;const DsLayer*t=0,*r=0;/* the two parts of this frame */
 ID3D11Texture2D*sumT=0;ID3D11ShaderResourceView*sumV=0;ID3D11RenderTargetView*sumR=0;float sumM[6];bool swapped=false;LState kept;void drop(){SAFE(sumR);SAFE(sumV);SAFE(sumT);show=false;}};
static std::vector<Hand>heldV;static bool handShown=false;/* handSheet, in host_win.cpp: the part with erasers is painted on a full sheet, and what is left of that is what they leave */
static struct{ID3D11Texture2D*t=0;float m[6];}handGood[MAXL]; // the last whole picture of a layer: it stays that while the next one is painted behind it
static ID3D11BlendState*bKeep;static ID3D11Texture2D*handT;static ID3D11ShaderResourceView*handV;static ID3D11RenderTargetView*handR; // keeps as much as the source is there; room for a smudge
static void handMul(const float*a,const float*b,float*o){float r[6]={a[0]*b[0]+a[1]*b[3],a[0]*b[1]+a[1]*b[4],a[0]*b[2]+a[1]*b[5]+a[2],a[3]*b[0]+a[4]*b[3],a[3]*b[1]+a[4]*b[4],a[3]*b[2]+a[4]*b[5]+a[5]};memcpy(o,r,24);} // a after b
static void handBack(const float*m,float*o){float d=m[0]*m[4]-m[1]*m[3];if(fabsf(d)<1e-12f)d=1e-12f;float v[6]={m[4]/d,-m[1]/d,0,-m[3]/d,m[0]/d,0};v[2]=-(v[0]*m[2]+v[1]*m[5]);v[5]=-(v[3]*m[2]+v[4]*m[5]);memcpy(o,v,24);}
static void handOne(float*m){for(int i=0;i<6;i++)m[i]=i==0||i==4;}
static bool handRoom(ID3D11Texture2D*&t,ID3D11ShaderResourceView*&v,ID3D11RenderTargetView*&r){if(!t)resolved(t,v);if(t&&!r){D3D11_RENDER_TARGET_VIEW_DESC q={};q.Format=DXGI_FORMAT_R8G8B8A8_UNORM;q.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2D;D->CreateRenderTargetView(t,&q,&r);}return t&&v&&r;}
static UINT handCount(const DsLayer&l,size_t nd){return(UINT)(std::min<size_t>(l.first+l.count,nd)-std::min<size_t>(l.first,nd));}
/// Lays a picture that shows view `was` on `to` as it lies in view `now`.
static void handLay(ID3D11ShaderResourceView*v,const float*was,const float*now,ID3D11RenderTargetView*to,ID3D11BlendState*b,const D3D11_RECT&r){if(r.right<=r.left||r.bottom<=r.top)return;ID3D11ShaderResourceView*nul[8]={};C->PSSetShaderResources(0,8,nul);const bool same=!memcmp(was,now,24);if(!same){float k[12]={};warp(was,now,k+4);comC(k,12);}
 C->OMSetRenderTargets(1,&to,0);C->PSSetShaderResources(0,1,&v);C->OMSetDepthStencilState(dOff,0);C->RSSetScissorRects(1,&r);C->OMSetBlendState(b,0,~0u);C->VSSetShader(vsq,0,0);C->PSSetShader(same?psld:pswp,0,0);C->Draw(3,0);C->PSSetShaderResources(0,1,nul);C->OMSetRenderTargets(0,0,0);C->OMSetBlendState(bNone,0,~0u);D3D11_RECT all={0,0,(LONG)tw,(LONG)th};C->RSSetScissorRects(1,&all);}
/// Place t is another one's from now on: nothing that is remembered of its picture counts any more.
static void handClean(int t){ls[t].ok=false;items[t].clear();wideGone(t);if(job.t==t)job.t=-1;}
static void handFree(int t){handClean(t);handHas[t]=false;SAFE(lyV[t]);SAFE(lyT[t]);}
struct HandIn{const DsLayer*&l;size_t&nl;const DsLayer*l0;size_t n0;std::vector<DsLayer>real,v;bool on=false;
 /// The part there is nothing of yet is painted at once, as sharp as goes in about a frame. What is sharp follows behind it.
 void coarse(Hand&h,const DsFrame*f,const DsLayer&x,const DsDraw*d,size_t nd){const UINT a=x.first,b=a+handCount(x,nd);float u=1;const float most=mayDo(d,nd)*1.5f;auto cost=[&](float u){float m[6],c=0;for(int i=0;i<6;i++)m[i]=f->m[i]*u;for(UINT q=a;q<b;q++)c+=drawCost(d[q],m);return c;};while(u>.12f&&cost(u)>most)u*=.8f;if(cost(u)>most*3||unknownMix(d,a,b))return;
  layerTex(h.took);if(!lyT[h.took])return;DsFrame g=*f;for(int i=0;i<6;i++)g.m[i]*=u;cbuf(cbF,&g,false);layerAt=a;layerEnd=b;handSheet=h.how==3;begin(0,0,0);drawRun(&g,d,a,b);finish(lyT[h.took]);handSheet=0;cbuf(cbF,f,false);LState&z=ls[h.took];z.n=b-a;memcpy(z.m,g.m,24);z.ok=true;z.due=true;h.coarse=u<1;}
 /// Takes the parts out of the list and puts them back as layers: what is in the hand before all others, what stays after them.
 HandIn(const DsFrame*f,const DsLayer*&l_,size_t&nl_,const DsDraw*d,size_t nd,bool plain_):l(l_),nl(nl_),l0(l_),n0(nl_){bool any=false;for(size_t i=0;i<nl;i++)any|=l[i].part!=0;if(!any&&(plain_||heldV.empty()))return;for(size_t i=0;i<nl;i++)if(!l[i].part)real.push_back(l[i]);l=real.data();nl=real.size();if(plain_)return;
  static UINT w,hh;if(w!=tw||hh!=th){w=tw;hh=th;for(auto&h:heldV){for(int t:{h.took,h.rest})if(t>=0)handFree(t);h.drop();}heldV.clear();for(auto&g:handGood)g.t=0;SAFE(handR);SAFE(handV);SAFE(handT);}
  std::vector<Hand>was;was.swap(heldV);std::vector<const DsLayer*>parts;for(size_t i=0;i<n0;i++)if(l0[i].part)parts.push_back(&l0[i]);
  for(auto*p:parts){const int t=(int)(p->tex%MAXL);if(p->state>3&&p->part==2)continue;Hand*h=0;for(auto&q:heldV)if(q.of==t)h=&q;if(!h){if(p->part!=2)continue;heldV.push_back({});h=&heldV.back();for(auto&q:was)if(q.of==t){*h=q;q.of=-1;}h->of=t;h->t=h->r=0;}
   if(p->part==2){h->t=p;h->state=p->state;h->how=p->how&255;memcpy(h->mv,p->mv,24);}else h->r=p;}
  // Another thing is picked, or nothing, while the last one is only right in the picture of the two: the layer gets that, or it would be seen at its old place again.
  auto pass=[&](Hand&h){if(!h.show||!h.sumT||!lyT[h.of]||ls[h.of].ok)return;C->OMSetRenderTargets(0,0,0);C->CopyResource(lyT[h.of],h.sumT);memcpy(ls[h.of].m,h.sumM,24);ls[h.of].due=true;items[h.of].clear();handGood[h.of].t=lyT[h.of];memcpy(handGood[h.of].m,h.sumM,24);handOne(h.gone);h.show=false;};
  for(auto&q:was)if(q.of>=0){pass(q);for(int t:{q.took,q.rest})if(t>=0)handFree(t);q.drop();}
  if(heldV.empty()){SAFE(handR);SAFE(handV);SAFE(handT);return;}on=true;
  bool used[MAXL]={};for(auto&x:real)used[x.tex%MAXL]=true;for(auto&h:heldV)for(int*t:{&h.took,&h.rest})if(*t>=0){if(used[*t]){handClean(*t);handHas[*t]=false;*t=-1;}else used[*t]=true;}
  // No place free (a drawing full of layers): that layer is painted as before, without the hand.
  for(size_t i=0;i<heldV.size();){Hand&h=heldV[i];bool room=true;for(int*t:{&h.took,&h.rest})if(*t<0){int k=MAXL-1;while(k>=0&&used[k])k--;if(k<0){room=false;break;}used[k]=true;*t=k;handClean(k);handHas[k]=true;}if(room){i++;continue;}
   for(int t:{h.took,h.rest})if(t>=0){handFree(t);used[t]=false;}h.drop();heldV.erase(heldV.begin()+(long)i);}
  std::vector<DsLayer>last;for(auto&h:heldV){auto part=[&](const DsLayer&p,int t){DsLayer x=p;x.tex=(uint32_t)t;x.visible=1;x.clip=0;x.part=0;x.grain=0;return x;};DsLayer x=part(*h.t,h.took);LState&z=ls[h.took];
   if(h.state==2){ // put down: the same picture, seen as the strokes lie now
    float b[6];handBack(h.mv,b);handMul(h.gone,b,h.gone);handMul(z.m,b,z.m);items[h.took].clear();x.dirty=0;handOne(h.mv);}
   else if(x.dirty){pass(h);z.ok=false;items[h.took].clear();}
   if(!z.ok&&h.state==1){coarse(h,f,x,d,nd);x.dirty=0;}
   if(h.r){DsLayer y=part(*h.r,h.rest);last.push_back(y);}v.push_back(x);}
  v.insert(v.end(),real.begin(),real.end());v.insert(v.end(),last.begin(),last.end());l=v.data();nl=v.size();}
 /// Before layer `t` is painted: whether it is erasers by themselves.
 static void at(int t){handSheet=0;for(auto&h:heldV)if(h.took==t&&h.how==3)handSheet=1;}
 /// All that this frame could paint is painted: puts the parts together, and in place of their layers for the rest of the frame.
 void lay(const DsFrame*f,const DsDraw*d,size_t nd,bool&changed){handSheet=0;for(size_t i=0;i<real.size();i++){int t=(int)(real[i].tex%MAXL);if(ls[t].ok){handGood[t].t=lyT[t];memcpy(handGood[t].m,ls[t].m,24);}}l=real.empty()?l0:real.data();nl=real.empty()?n0:real.size();bool any=false;
  if(on){if(!bKeep){D3D11_BLEND_DESC b={};b.RenderTarget[0]={TRUE,D3D11_BLEND_ZERO,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_OP_ADD,D3D11_BLEND_ZERO,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_OP_ADD,15};D->CreateBlendState(&b,&bKeep);}
   for(auto&h:heldV){const DsLayer*x=0;for(auto&q:real)if((int)(q.tex%MAXL)==h.of)x=&q;const LState&z=ls[h.took],&y=ls[h.of];UINT n=0;if(x){n=handCount(*x,nd);while(n&&d[x->first+n-1].src)n--;}const bool right=x&&y.ok&&y.n==n&&!memcmp(y.m,f->m,24);if(right)handOne(h.gone);if(z.ok&&!memcmp(z.m,f->m,24))h.coarse=false;
    const bool part=z.ok&&lyV[h.took],rest=h.r&&ls[h.rest].ok&&lyV[h.rest]&&!memcmp(ls[h.rest].m,f->m,24)&&ls[h.rest].n==handCount(*h.r,nd),whole=!h.r,face=lyV[h.of]&&handGood[h.of].t==lyT[h.of]&&!memcmp(handGood[h.of].m,y.m,24);
    h.show=x&&x->visible&&part&&(rest||whole||face)&&(h.state==1||!right)&&(h.how<4||face)&&handRoom(h.sumT,h.sumV,h.sumR);if(!h.show)continue;any=true;
    float now[6];if(h.state==1)handMul(f->m,h.mv,now);else memcpy(now,f->m,24);auto box=[&](const float*m){float a=1e9f,b=1e9f,c=-1e9f,e=-1e9f;for(UINT q=h.t->first;q<h.t->first+h.t->count&&q<nd;q++){a=std::min(a,d[q].x0);b=std::min(b,d[q].y0);c=std::max(c,d[q].x1);e=std::max(e,d[q].y1);}D3D11_RECT r={0,0,0,0};if(c>a&&screenBox(m,a,b,c,e,r)){const LONG k=h.coarse?24:8;r={std::max<LONG>(r.left-k,0),std::max<LONG>(r.top-k,0),std::min<LONG>(r.right+k,(LONG)tw),std::min<LONG>(r.bottom+k,(LONG)th)};}return r;};
    const D3D11_RECT all={0,0,(LONG)tw,(LONG)th},to=box(now);float none[4]={};ID3D11ShaderResourceView*nul[8]={};C->PSSetShaderResources(0,8,nul);C->ClearRenderTargetView(h.sumR,none);sharp(h.took);
    if(rest)handLay(lyV[h.rest],ls[h.rest].m,f->m,h.sumR,bNone,all);else if(!whole){sharp(h.of);handLay(lyV[h.of],y.m,f->m,h.sumR,bNone,all);if(h.how==0){float old[6];handMul(f->m,h.gone,old);const D3D11_RECT q=box(old);for(int i=h.coarse?4:1;i--;)handLay(lyV[h.took],z.m,old,h.sumR,bZap,q);}} // a coarse picture is paler than the strokes are
    if(h.how==4){ // a smudge: the paint of the layer from where it was, as far as its brush went
     if(handRoom(handT,handV,handR)){float at[6];handMul(y.m,h.gone,at);C->ClearRenderTargetView(handR,none);handLay(lyV[h.of],at,now,handR,bNone,to);handLay(lyV[h.took],z.m,now,handR,bKeep,to);handLay(handV,f->m,f->m,h.sumR,bOver,to);}}
    else handLay(lyV[h.took],z.m,now,h.sumR,h.how==1?bAtop:h.how==2?bZap:h.how==3?bKeep:bOver,to);
    memcpy(h.sumM,f->m,24);std::swap(lyV[h.of],h.sumV);h.kept=ls[h.of];h.swapped=true;memcpy(ls[h.of].m,f->m,24);ls[h.of].due=false;}}
  if(any||handShown)changed=true;handShown=any;}
 ~HandIn(){handSheet=0;for(auto&h:heldV)if(h.swapped){std::swap(lyV[h.of],h.sumV);ls[h.of]=h.kept;h.swapped=false;}}};
