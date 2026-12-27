// What a finished mixing or smudging stroke carries is worked out once, step by step along it. A long one takes the chip of an older iPad half a
// second, so it is done a bit every frame: the canvas and the brush stay as they are in between, the steps and their order are the same.
#pragma once
/// A stroke whose steps are under way: up to `at` they are done.
struct Mixing{uint64_t key=0,used=0;Carried c;Sim sim;std::vector<Step>st;size_t at=0;uint32_t row=0;float sg=0;std::shared_ptr<Base>b;id<MTLTexture>on;};static Mixing mixNow;
/// Sets out the steps of a stroke. False when there is nothing to carry, or (baseWait) when what lies under it is not painted yet.
static bool carryPlan(const DsDraw*d,size_t q,uint64_t key,Mixing&w){
 const DsDraw&x=d[q];if(x.start+(size_t)x.count>nS)return false;const DsVtx*v=pointsAt(x.start,x.count);std::vector<Step>st;steps(v,x.count,0,st,parts(x.row&0x3fffffff));if(st.empty())return false;
 uint32_t row=x.row&0x3fffffff;const DsShape&X=rows()[row+4];auto c=std::make_shared<Carry>();float sg=X.c1[3];int N=(int)X.c1[2],o[4];c->f=1;for(;;){cellBox(x,sg,N,o);int W=4096/N;if((size_t)(o[2]-o[0])*(o[3]-o[1])<=CELLS&&o[2]-o[0]<=8192&&o[3]-o[1]<=8192&&(st.back().state/W+1)*N<=8192)break;if(N<=16)break;N/=2;sg/=2;c->f/=2;}
 if(o[2]-o[0]>8192)o[2]=o[0]+8192;if(o[3]-o[1]>8192)o[3]=o[1]+8192;
 auto b=baseOf(d,q,sg,o,layerEnd);if(!b)return false;c->rough=b->rough;int S=st.back().state+1;c->N=N;c->cols=std::min(S,4096/N);c->t=squares(c->cols*N,std::min(8192,((S-1)/c->cols+1)*N));if(!c->t||!prepSim(w.sim,o[0],o[1],o[2]-o[0],o[3]-o[1]))return false;
 w.key=key;w.used=stamp;w.c=c;w.st=std::move(st);w.at=0;w.row=row;w.sg=sg;w.b=b;w.on=met(*b,d,q);return true;}
/// The next `n` steps; true when those were the last, and what is carried is kept.
static bool carrySteps(Mixing&w,size_t n){size_t e=std::min(w.st.size(),w.at+n);if(e>w.at)simulate(w.sim,*w.c,std::vector<Step>(w.st.begin()+w.at,w.st.begin()+e),w.row,w.sg,w.on,w.b->x,w.b->y,!w.at);work+=(e-w.at)*std::max(500.f,(float)w.c->N*w.c->N);w.at=e;if(e<w.st.size())return false;w.c->used=stamp;carries[w.key]=w.c;lighten();return true;}
static Carried carryOf(const DsDraw*d,size_t q){uint64_t key=keyOf(d,q);auto h=carries.find(key);if(h!=carries.end()){h->second->used=stamp;rough|=h->second->rough;return h->second;}
 float*was=baseLeft;baseLeft=nullptr;Carried c;if(mixNow.key==key){Mixing w=std::move(mixNow);mixNow={};carrySteps(w,~(size_t)0>>1);c=w.c;}
 else{Mixing w;w.sim=std::move(scratch);scratch=Sim{};if(carryPlan(d,q,key,w)){carrySteps(w,~(size_t)0>>1);c=w.c;}scratch=std::move(w.sim);}
 baseLeft=was;if(c)rough|=c->rough;return c;}
/// Goes on with what draw `q` carries for about `left` pixels, taken off it. True once it is known, or can't be.
static bool carryAhead(const DsDraw*d,size_t q,float&left){if(!d[q].count||!vbS)return true;uint64_t key=keyOf(d,q);if(carries.count(key))return true;if(left<=0)return false;
 if(mixNow.key!=key){Mixing w;float*was=baseLeft;baseLeft=&left;baseWait=false;bool ok=carryPlan(d,q,key,w);baseLeft=was;if(!ok){bool wait=baseWait;return !wait;}mixNow=std::move(w);}
 mixNow.used=stamp;float per=std::max(500.f,(float)mixNow.c->N*mixNow.c->N);size_t n=std::max<size_t>(1,(size_t)(std::max(left,0.f)/per)); /* never less than one, but no more than its share: a step of a wide brush is a lot */ n=std::min(n,mixNow.st.size()-mixNow.at);left-=n*per;if(work>slice())breathe();if(!carrySteps(mixNow,n))return false;mixNow={};return true;}
