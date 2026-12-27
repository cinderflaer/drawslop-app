// Many mirror images of a wide brush cost more than a frame has. The one under the pen is painted every frame; the others take turns and keep what
// they showed meanwhile: a little behind the pen, but as sharp as ever and never wrong. When the pen stands still all of them are there at once.
#pragma once
// How far they may trail, all in this one place: up to so many images, at most so many frames. And how much of the chip's time they may take together.
static const struct{size_t images;int behind;}TRAIL[]={{4,0},{8,1},{16,2},{~(size_t)0,3}};
static const double TRAIL_MS=5;
static int trail(size_t n){for(auto&t:TRAIL)if(n<=t.images)return t.behind;return 0;}
struct Shown{Stroke o;bool ok=false;uint32_t n=0,n2=0,row=0;};static std::vector<Shown>lastOf; // what each image showed last
static size_t liveTurn=1;static bool liveOwes;static int shownAt; // whose turn it is; some are behind: another frame is wanted; at which size
static void prepareAll(Set&s,const Con&c,const float*m,const DsDraw*d,size_t k,size_t b,bool same,std::vector<const Stroke*>&v){
 struct One{size_t q,slot;const DsDraw*y;};static std::vector<One>all;all.clear();size_t at=liveSlot;for(size_t q=k;q<b;q++){if(d[q].kind!=4||!d[q].count)continue;const DsDraw*y=q+1<b&&d[q+1].kind==5&&d[q+1].count?&d[q+1]:nullptr;all.push_back({q,at,y});at+=y?2:1;}
 size_t n=all.size();same=same&&lastOf.size()==n&&shownAt==thinBy;if(!same){lastOf.clear();lastOf.resize(n);liveTurn=1;}shownAt=thinBy;double most=pace()*TRAIL_MS,spent=0;liveOwes=false;
 // Can it stay as it was, and is that all there is of it?
 auto kept=[&](size_t i){const One&a=all[i];const DsDraw&x=d[a.q];const Shown&h=lastOf[i];return same&&runOf(x)&&(!a.y||runOf(*a.y))&&h.row==x.row&&h.n&&(h.n2!=0)==(a.y!=nullptr)&&a.slot<accs.size()&&!accs[a.slot].anew;};
 auto calm=[&](size_t i){const One&a=all[i];const DsDraw&x=d[a.q];const Shown&h=lastOf[i];if(!kept(i)||h.n!=x.count)return false;Run*r=runOf(x),*r2=a.y?runOf(*a.y):nullptr;return r->same>=r->v.size()&&(!a.y||(h.n2==a.y->count&&r2->same>=r2->v.size()));};
 auto show=[&](size_t i){if(calm(i))return;const One&a=all[i];const DsDraw&x=d[a.q];Shown&h=lastOf[i];h.o=Stroke{};liveSlot=a.slot;float was=work;h.ok=prepare(s,c,m,x,a.y,h.o);spent+=work<was?most:work-was; /* sent off halfway: more than a frame's worth */ h.n=x.count;h.n2=a.y?a.y->count:0;h.row=x.row;};
 if(n){bool still=calm(0);show(0);int late=trail(n);size_t others=n-1,must=still||!late?others:(others+late)/(late+1),near_=0;auto full=[&]{return most>0&&spent>=most;};
  if(late&&!still){auto end=[&](size_t i){Run*r=runOf(d[all[i].q]);return r&&!r->v.empty()?&r->v.back():nullptr;};const DsVtx*p=end(0);float best=1e30f;for(size_t i=1;p&&i<n;i++)if(const DsVtx*q=end(i)){float e=hypotf(q->x-p->x,q->y-p->y);if(e<best){best=e;near_=i;}}}
  size_t j=0;for(;j<others;j++){if(j==must&&near_&&!full())show(near_); /* the one next to the pen is where the eye is */ size_t i=1+(liveTurn-1+j)%others;if(j>=must&&full()&&kept(i))break;show(i);}
  for(size_t i=j;i<others;i++)if(!calm(1+(liveTurn-1+i)%others))liveOwes=true;if(others)liveTurn=1+(liveTurn-1+j)%others;}
 liveSlot=at;for(auto&h:lastOf)if(h.ok)v.push_back(&h.o);}
