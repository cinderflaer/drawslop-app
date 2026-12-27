// A group that keeps its own ground (kind 10): the next `count` draws are painted on a sheet of their own and laid down in one go. What stays inside paint,
// rubs out or smudges in it knows nothing of what lies under it. As run() in native/ios/host_ios.mm. Here there is one picture to paint in, msT: what was
// in it is put aside, the group is painted, and both go back one over the other.
#pragma once
static const uint32_t GROUND=10;
/// Where a group that begins at `q` ends; for any other draw the next one.
static size_t pastGround(const DsDraw*d,size_t q,size_t end){return std::min(end,d[q].kind==GROUND?q+1+(size_t)d[q].count:q+1);}
/// A picture for a file that comes in bits may be cut within such a group: the rest of it, painted by itself, would know the paint under the group. So the
/// group waits for the bit that has all of it.
static size_t beforeGround(const DsDraw*d,size_t a,size_t c,size_t nd){for(size_t q=a;q<c;q=pastGround(d,q,c))if(d[q].kind==GROUND){size_t z=pastGround(d,q,nd);if(z>c&&z==q+1+(size_t)d[q].count)return q;}return c;}
struct Sheet{UINT w=0,h=0;bool busy=false;ID3D11Texture2D*t[2]={};ID3D11ShaderResourceView*v[2]={};void drop(){for(int i=0;i<2;i++){SAFE(v[i]);SAFE(t[i]);}w=h=0;}};static Sheet sheets[3];static int sheetI;
/// Two pictures as large as the one that is being painted: what lies under the group, and the group.
static Sheet*sheetFor(){Sheet*o=0;for(auto&s:sheets)if(s.t[0]&&!s.busy&&s.w==tw&&s.h==th)o=&s;if(o)return o;for(int i=0;i<3&&!o;i++){Sheet&s=sheets[sheetI++%3];if(!s.busy)o=&s;}if(!o)return 0;o->drop();
 for(int i=0;i<2;i++){D3D11_TEXTURE2D_DESC d={tw,th,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE};if(FAILED(D->CreateTexture2D(&d,0,&o->t[i]))||FAILED(D->CreateShaderResourceView(o->t[i],0,&o->v[i]))){o->drop();return 0;}}o->w=tw;o->h=th;return o;}
static void sheetsGone(){for(auto&s:sheets)s.drop();}
/// Draws picture `v` over what is in msT.
static void lay(ID3D11ShaderResourceView*v){ID3D11ShaderResourceView*nul[8]={};C->PSSetShaderResources(0,8,nul);C->OMSetRenderTargets(1,&msR,dsV);C->PSSetShaderResources(0,1,&v);C->OMSetBlendState(bOver,0,~0u);C->OMSetDepthStencilState(dOff,0);C->VSSetShader(vsq,0,0);C->PSSetShader(psld,0,0);C->Draw(3,0);C->PSSetShaderResources(0,1,nul);}
static void ground(const DsFrame*f,const DsDraw*d,size_t q,size_t z){D3D11_RECT r,all={0,0,(LONG)tw,(LONG)th};if(q+1>=z||!screenBox(f->m,d[q].x0,d[q].y0,d[q].x1,d[q].y1,r))return;if(!inPart(r)){if(loose)settle();return;}
 const size_t at=layerAt,end=layerEnd;Sheet*s=sheetFor();layerAt=q+1;layerEnd=z;
 if(!s){scant=true;logf("no memory for a group with its own ground");run(f,d,q+1,z);layerAt=at;layerEnd=end;return;} // better seen a little wrong than not at all; a file is not made like this
 s->busy=true;ID3D11ShaderResourceView*nul[8]={};C->PSSetShaderResources(0,8,nul);finish(s->t[0]);begin(0,0,0);again(f);run(f,d,q+1,z);layerAt=at;layerEnd=end;
 C->PSSetShaderResources(0,8,nul);finish(s->t[1]);again(f);C->RSSetScissorRects(1,&all);begin(s->v[0],f->m,f->m);
 lay(s->v[1]);
 s->busy=false;if((size_t)tw*th>9000000)s->drop();} // those are for files and for what smudges stand on: not worth keeping
