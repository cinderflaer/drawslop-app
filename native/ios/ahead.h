// While nothing goes on, layers that take long to paint are painted once more at 100%, a screenful at a time, and put with the views seen before.
// Zooming in then has something sharp to show at once. A layer that is being worked on waits until it has been left alone for a while.
static uint64_t aheadKey[MAXL];static uint32_t aheadAt[MAXL];static bool aheadMore;static uint32_t aheadWake; /* when there will be something to do again, 0: nothing */ static int aheadLy=-1;static float aheadM[6];static uint64_t aheadNo[MAXL]; /* what was painted ahead and not kept: not again */
static const uint32_t AHEAD_AFTER=12000; // a layer that was just drawn on is likely to be drawn on again
static void aheadOff(){aheadWake=0;A=Set();aheadLy=-1;memset(aheadKey,0,sizeof aheadKey);memset(aheadM,0,sizeof aheadM);memset(aheadNo,0,sizeof aheadNo);}
static void ahead(const DsFrame&f,const DsLayer*l,size_t nl,const DsDraw*d,size_t nd){aheadMore=false;aheadWake=0;float Z=dpi;if(pace()<=0||f.art[2]<=0||zoom(bigM)>Z*.8f)return;
 static const bool off=getenv("DS_NOAHEAD");if(off)return;
 int cx=(int)ceilf(f.art[2]*Z/M.w),cy=(int)ceilf(f.art[3]*Z/M.h);if(cx*cy>24)return;
 size_t most=oldMost()*3/5,sum=0;for(auto&o:olds)sum+=o.bytes();float ox=(cx*M.w-f.art[2]*Z)*.5f,oy=(cy*M.h-f.art[3]*Z)*.5f;
 for(size_t i=0;i<nl;i++){int t=l[i].tex%MAXL;if(!l[i].visible||!l[i].count)continue;size_t n=settled(l[i],d,nd,false),a=l[i].first;if(!n)continue;auto now=itemsOf(d,a,a+n);uint64_t key=itemsKey(now);if(aheadNo[t]==key)continue;
  if(aheadKey[t]!=key){bool first=!aheadKey[t];aheadKey[t]=key;aheadAt[t]=nowms()-(first?AHEAD_AFTER-1000:0);for(auto o=olds.begin();o!=olds.end();)if(o->ly==t&&o->key!=key)o=olds.erase(o);else++o;}
  if(uint32_t gone=nowms()-aheadAt[t];gone<AHEAD_AFTER){uint32_t at=(aheadAt[t]+AHEAD_AFTER)|1;if(!aheadWake||(int32_t)(at-aheadWake)<0)aheadWake=at;continue;}
  for(int w=0;w<cx*cy;w++){float m[6]={Z,0,roundf(ox-f.art[0]*Z-(float)(w%cx)*M.w),0,Z,roundf(oy-f.art[1]*Z-(float)(w/cx)*M.h)};bool have=false;for(auto&o:olds)have|=o.ly==t&&o.key==key&&!memcmp(o.m,m,24);if(have)continue;
   float est=0;for(size_t q=a;q<a+n;q++)est+=costOf(d[q],m,M);/* what was begun is finished: asked again in every frame, a speed that goes up and down threw it away over and over */bool mid=aheadLy==t&&!memcmp(aheadM,m,24)&&A.w==M.w&&A.h==M.h;if(!mid&&est<pace()*25)continue;Box b=paintBox(M,m,now);if(b.empty())continue;size_t need=(size_t)(b.x1-b.x0)*(b.y1-b.y0)*4;if(!mid&&sum+need>most)continue;
   aheadMore=true;if(A.w!=M.w||A.h!=M.h){size(A,M.w,M.h);aheadLy=-1;}if(aheadLy!=t){for(auto&y:A.ly)y=nil;A.job=-1;for(auto&z:A.ls)z=LState{};aheadLy=t;}DsFrame g=f;memcpy(g.m,m,24);g.grid=0;DsLayer one=l[i];one.dirty=0;
   if(memcmp(aheadM,m,24)){memcpy(aheadM,m,24);A.ls[t]=LState{};A.job=-1;}
   scene(A,g,&one,1,d,nd,false,budget(false)*.3f);if(A.ls[t].ok&&!A.ls[t].soft&&!memcmp(A.ls[t].m,m,24)&&A.ls[t].n==n){stow(A,t,f.m,1e12f,false);bool kept=false;for(auto&o:olds)kept|=o.ly==t&&o.key==key&&!memcmp(o.m,m,24);if(!kept)aheadNo[t]=key;}return;}}
 if(aheadLy>=0){aheadLy=-1;memset(aheadM,0,sizeof aheadM);A=Set();}}
