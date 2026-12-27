// A group with its own ground that is too much for one frame is painted a bit every frame, like a layer, and laid down when it is whole: as ownGround() in
// native/ios/portions.h. Its target keeps all samples meanwhile (see Slow), so the picture is the one that painting in one go gives, see ground().
#pragma once
struct Growing{uint64_t key=0;size_t at=0;UINT w=0,h=0;ID3D11Texture2D*t=0;ID3D11ShaderResourceView*v=0;Slow s;void drop(){s.drop();SAFE(v);SAFE(t);key=0;at=0;w=h=0;}};static Growing growing[2]; // for the screen and for the navigator: they take turns
/// Goes on with the group at `q` for about `left` pixels. True once it is whole; then `out` is its picture, or nothing when there was no memory to do it this way.
static bool groupAhead(const DsFrame*f,const DsDraw*d,size_t q,size_t z,float&left,Growing*&out){Growing&g=growing[inNav];out=0;D3D11_RECT r;if(!screenBox(f->m,d[q].x0,d[q].y0,d[q].x1,d[q].y1,r)&&!unknownMix(d,q,z))return true;/* out of sight: ground() leaves it out as well. What its smudges carry is still worked out, or the layer would never count as known */
 float size[2]={(float)tw,(float)th};uint64_t key=hash(size,8,hash(f->m,24));for(size_t i=q;i<z;i++)key=(key^idAt(d,i))*1099511628211ull;key|=1;
 if(g.w!=tw||g.h!=th){g.drop();resolved(g.t,g.v);g.w=tw;g.h=th;}if(!g.v||!g.s.ready()){g.drop();return true;}if(g.key!=key){g.key=key;g.at=0;}
 const size_t at=layerAt,end=layerEnd,from=q+1;layerAt=from;layerEnd=z;bool on=false,begun=g.at>0;auto up=[&]{if(!on)g.s.swap();on=true;again(f);if(begun)onward();else begin(0,0,0);begun=true;};
 while(from+g.at<z&&left>0){size_t x=from+g.at,e=x;while(e<z&&d[e].kind==8)e++;
  if(e<z&&d[e].kind==7&&d[e].count){bool known=carryAhead(d,e,left);again(f);if(!known||left<=0)break;}
  if(e==x&&d[e].kind==4&&d[e].count&&!d[e].src&&!(d[e].more&2)&&drawCost(d[e],f->m)>left*.4f){const bool two=e+1<z&&d[e+1].kind==5;const DsDraw*y=two&&d[e+1].count?&d[e+1]:0;if(!fillAhead(f,d[e],y,left))break;up();if(loose)settle();fillDone(f,d[e],y);g.at=e+1+two-from;continue;}
  up();e=portion(d,x,z,f->m,left);run(f,d,x,e);g.at=e-from;}
 const bool whole=from+g.at>=z;if(whole){up();finish(g.t);out=&g;}if(on)g.s.swap();layerAt=at;layerEnd=end;return whole;}
