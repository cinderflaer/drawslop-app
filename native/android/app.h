// The Android side of the app: window, pen, keyboard, files and pictures. Java (app/drawslop/Main.java) asks the system, this passes it on.
#pragma once
#include <jni.h>
#include <android/native_window_jni.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#define J(r,n) extern "C" JNIEXPORT r JNICALL Java_app_drawslop_Main_##n
extern "C" int blood_main(int,char**,char**);extern char**environ;
static JavaVM*vm;static jobject me;static jclass Me;static JNIEnv*E;/* of the app's own thread */static std::mutex mu;static std::condition_variable cv;static std::vector<DsEv>inbox;static std::string docs,handed;
static ANativeWindow*win,*nextWin;static bool winDue,winDone;static bool asleep;static UINT nextW,nextH;static EGLSurface eP;static std::atomic<bool>typing_{false};
static void post(const DsEv&e){{std::lock_guard<std::mutex>g(mu);inbox.push_back(e);}cv.notify_all();}
// ---- pictures and letters, made by Android
static std::vector<uint8_t>bytesOf(jbyteArray a){std::vector<uint8_t>v;if(a){v.resize((size_t)E->GetArrayLength(a));E->GetByteArrayRegion(a,0,(jsize)v.size(),(jbyte*)v.data());E->DeleteLocalRef(a);}return v;}
static bool threw(){if(!E->ExceptionCheck())return false;E->ExceptionDescribe();E->ExceptionClear();return true;}
/// A picture file, upright, colour times cover, RGBA. how 0: its longer side at most `most`; 1: exactly most x most; 2: its longer side is `most`; 3: its shorter side is.
static std::vector<uint8_t>decode(const uint8_t*p,size_t n,int most,int how,int&w,int&h){static jmethodID m=E->GetStaticMethodID(Me,"decode","(Ljava/lang/String;II[I)[B");jstring s=E->NewStringUTF(wide(p,n).c_str());jintArray z=E->NewIntArray(2);auto a=(jbyteArray)E->CallStaticObjectMethod(Me,m,s,most,how,z);if(threw())a=0;jint q[2]={};E->GetIntArrayRegion(z,0,2,q);w=q[0];h=q[1];auto v=bytesOf(a);E->DeleteLocalRef(s);E->DeleteLocalRef(z);if(v.size()<(size_t)w*h*4)v.clear();return v;}
static void fonts(){SAFE(atlasV);static jmethodID m=E->GetStaticMethodID(Me,"letters","(IF[F)[B");jfloatArray q=E->NewFloatArray(FONTS*95*7);auto v=bytesOf((jbyteArray)E->CallStaticObjectMethod(Me,m,(jint)AT,(jfloat)dpi,q));if(threw()||v.size()<AT*AT)return;std::vector<float>g(FONTS*95*7);E->GetFloatArrayRegion(q,0,(jsize)g.size(),g.data());E->DeleteLocalRef(q);
 for(int i=0;i<FONTS*95;i++){const float*z=&g[(size_t)i*7];glyphs[i]={z[0],z[1],z[2],z[3],z[4],z[5],-2,0,z[6]};}D3D11_TEXTURE2D_DESC d={AT,AT,1,1,DXGI_FORMAT_R8_UNORM,{1,0},0,D3D11_BIND_SHADER_RESOURCE,0,0};D3D11_SUBRESOURCE_DATA sd={v.data(),AT};ID3D11Texture2D*t=0;D->CreateTexture2D(&d,&sd,&t);D->CreateShaderResourceView(t,0,&atlasV);SAFE(t);}
static int savePng(const std::string&path,ID3D11Texture2D*from,UINT w,UINT h,float res,float quality){D3D11_TEXTURE2D_DESC d={w,h,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};ID3D11Texture2D*t=0;D->CreateTexture2D(&d,0,&t);if(!t)return 0;C->CopyResource(t,from);static jmethodID m=E->GetStaticMethodID(Me,"encode","(Ljava/lang/String;Ljava/nio/ByteBuffer;IIFF)Z");jstring s=E->NewStringUTF(path.c_str());jobject b=E->NewDirectByteBuffer(t->cpu.data(),(jlong)t->cpu.size());bool ok=E->CallStaticBooleanMethod(Me,m,s,b,(jint)w,(jint)h,(jfloat)res,(jfloat)quality);if(threw())ok=false;E->DeleteLocalRef(s);E->DeleteLocalRef(b);SAFE(t);return ok;}
static int32_t picture(const uint8_t*p,size_t n,float most,ID3D11ShaderResourceView*&v,float*o){SAFE(v);if(!n)return 0;int w,h;auto b=decode(p,n,(int)most,0,w,h);if(b.empty())return 0;D3D11_TEXTURE2D_DESC d={(UINT)w,(UINT)h,0,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},0,D3D11_BIND_SHADER_RESOURCE,0,D3D11_RESOURCE_MISC_GENERATE_MIPS};ID3D11Texture2D*t=0;if(FAILED(D->CreateTexture2D(&d,0,&t)))return 0;C->UpdateSubresource(t,0,0,b.data(),(UINT)w*4,0);D->CreateShaderResourceView(t,0,&v);SAFE(t);C->GenerateMips(v);o[0]=(float)w;o[1]=(float)h;return 1;}
API int32_t ds_texture(const uint8_t*p,size_t n){if(!n){weave();return 1;}int w,h;auto b=decode(p,n,1024,1,w,h);if(b.empty())return 0;grain(b.data(),1024);return 1;}
API int32_t ds_grey(const uint8_t*p,size_t n,uint32_t most,uint8_t*o,size_t m,float*z,size_t k){if(k<2||most<8||most>4096)return 0;int w,h;auto b=decode(p,n,(int)most,0,w,h);if(b.empty()||(size_t)w*h>m)return 0;for(size_t i=0;i<(size_t)w*h;i++){const uint8_t*c=&b[i*4];o[i]=(uint8_t)std::min(255.f,.299f*c[0]+.587f*c[1]+.114f*c[2]+255-c[3]+.5f);}z[0]=(float)w;z[1]=(float)h;return 1;}
API int32_t ds_image(uint32_t kind,const uint8_t*p,size_t n,uint8_t*o,size_t m){const int z=512;if(m<(size_t)z*z)return 0;int w,h;auto b=decode(p,n,z,kind?3:2,w,h);if(b.empty())return 0;auto lin=[](float c){return c<.04045f?c/12.92f:powf((c+.055f)/1.055f,2.4f);};int ox=(w-z)/2,oy=(h-z)/2;
 for(int y=0;y<z;y++)for(int x=0;x<z;x++){int sx=x+ox,sy=y+oy;float v=255;if(sx>=0&&sy>=0&&sx<w&&sy<h){const uint8_t*q=&b[((size_t)sy*w+sx)*4];if(q[3]){float a=q[3]/255.f,i=1/(255*a),l=.0606f*lin(std::min(1.f,q[2]*i))+.7169f*lin(std::min(1.f,q[1]*i))+.2225f*lin(std::min(1.f,q[0]*i));v=(l<.0031308f?l*12.92f:1.055f*powf(l,1/2.4f)-.055f)*255*a+255*(1-a);}}o[y*z+x]=(uint8_t)std::min(255.f,v+.5f);}return 1;}
API int64_t ds_shader(const uint8_t*s,size_t n,uint8_t*e,size_t m){auto bare=[](const std::string&a){std::string r;for(char c:a)if((unsigned char)c>32)r+=c;return r;};std::string a=bare(wide(s,n));if(a.find(bare("float n=fbm(p*.02*s.scale+s.seed);"))!=std::string::npos||a.empty())return 0;return out("Brush shaders of your own don't work on Android yet",e,m);}
// ---- window
static bool fixed; // a test asks for the pixels of another tablet: DS_SIZE=2224x1668x2
static void takeWindow(){ // on the app's thread
 std::unique_lock<std::mutex>g(mu);if(!winDue)return;winDue=false;ANativeWindow*w=nextWin;nextWin=0;UINT a=nextW,b=nextH;g.unlock();eglMakeCurrent(eD,eP,eP,eC);if(eS){eglDestroySurface(eD,eS);eS=0;}if(win){ANativeWindow_release(win);win=0;}
 if(w){win=w;eS=eglCreateWindowSurface(eD,eF,w,0);if(!eS)logf("window %x",eglGetError());else{eglMakeCurrent(eD,eS,eS,eC);eglSwapInterval(eD,script?0:1);}if(!fixed&&(a!=cw||b!=ch)){cw=a;ch=b;sized=true;}DsEv e={};e.kind=8;e.x=(float)cw;e.y=(float)ch;e.t=nowms();post(e);}
 g.lock();winDone=true;g.unlock();cv.notify_all();}
static bool openWindow(){eD=eglGetDisplay(EGL_DEFAULT_DISPLAY);eglInitialize(eD,0,0);const EGLint a[]={EGL_RENDERABLE_TYPE,0x40,EGL_SURFACE_TYPE,EGL_WINDOW_BIT|EGL_PBUFFER_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE},k[]={0x3098,3,0x30FB,2,EGL_NONE},s[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};EGLint n=0;if(!eglChooseConfig(eD,a,&eF,1,&n)||!n)return false;eC=eglCreateContext(eD,eF,0,k);if(!eC){logf("OpenGL ES 3.2 is missing: %x",eglGetError());return false;}eP=eglCreatePbufferSurface(eD,eF,s);eglMakeCurrent(eD,eP,eP,eC);
 dualSrc=has("GL_EXT_blend_func_extended");fetchKind=has("GL_EXT_shader_framebuffer_fetch")?1:has("GL_ARM_shader_framebuffer_fetch")?2:0;logf("graphics %s, %s; mixing %s",glGetString(GL_RENDERER),glGetString(GL_VERSION),dualSrc?"blend":fetchKind?"fetch":"MISSING");
 if(const char*f=getenv("DS_SCRIPT"))script=fopen((docs+"/"+f).c_str(),"r");D=new ID3D11Device;C=new ID3D11DeviceContext;S=new IDXGISwapChain2;S->D=D;takeWindow();if(const char*z=getenv("DS_SIZE"))if(sscanf(z,"%ux%ux%f",&cw,&ch,&dpi)==3)fixed=true;S->ResizeBuffers(0,cw,ch,0,0);tw=th=0;std::lock_guard<std::mutex>g(mu);if(fixed)inbox.clear();return true;}
// ---- events. A test script has the lines the other hosts take: "kind dev id flags x y p [key [tilt x, tilt y]]", "wait MS", "snap FILE", "stat NAME", "size W H SCALE"; made for a view 2224 wide.
static double left_;static std::vector<double>cpuT,wayT,gapT;
static void stat(const char*n){static const char*N[]={"app","until shown","interval"};int i=0;for(auto*v:{&cpuT,&wayT,&gapT}){std::sort(v->begin(),v->end());double q=0;for(double x:*v)q+=x;size_t k=v->size();logf("BENCH %s %s: %zu frames, mean %.2f, 95%% %.2f, worst %.2f ms",n,N[i++],k,k?q/(double)k:0,k?(*v)[k*95/100]:0,k?v->back():0);v->clear();}}
/// Pen points come four at a time, as from a pen that tells its place 240 times a second.
static bool scripted(DsEv*o,size_t room,int64_t&got){static double hold,last;got=0;QueryPerformanceCounter(&woke);if(shown){shown=false;double a=tick();cpuT.push_back(a-left_-cpums);static int nth;if(++nth%16==0){glFinish();wayT.push_back(tick()-left_);}if(last&&a-last<200)gapT.push_back(a-last);last=a;}char b[512],f[400];
 // It begins once the drawing is open and painted, as on the Mac.
 {static bool go,came;static const double from=tick();if(!go){came|=ll.empty();bool late=tick()-from>90000;if((!came||ll.empty()||pending)&&!late){left_=tick();return true;}go=true;logf(late?"BENCH begins although the drawing is NOT OPEN":"BENCH begins, open and painted after %.1f s",(tick()-from)/1000);}}
 if(hold>tick()){left_=tick();return true;}
 for(long at;at=ftell(script),fgets(b,sizeof b,script);){DsEv e={};float t;if(got&&!strchr("0123456789",b[0])){fseek(script,at,SEEK_SET);left_=tick();return true;}if(sscanf(b,"wait %f",&t)==1){hold=tick()+t;left_=tick();return true;}if(sscanf(b,"stat %399s",f)==1){stat(f);continue;}if(sscanf(b,"snap %399[^\r\n]",f)==1){const char*q=strrchr(f,'/');if(S&&S->t)savePng(docs+"/bench/"+(q?q+1:f),S->t,cw,ch);continue;}
  UINT w,h;if(sscanf(b,"size %u %u %f",&w,&h,&t)==3){rescale(t);cw=w;ch=h;sized=true;e.kind=8;e.x=(float)w;e.y=(float)h;e.t=nowms();o[0]=e;got=1;return true;}
  if(sscanf(b,"%u %u %u %u %f %f %f %u %f %f",&e.kind,&e.dev,&e.id,&e.flags,&e.x,&e.y,&e.p,&e.key,&e.tx,&e.ty)>=7){e.x*=(float)cw/2224;e.y*=(float)cw/2224;e.t=nowms();o[got++]=e;if(e.kind==2&&got<4&&(size_t)got<room)continue;left_=tick();return true;}}
 if(got)return true;fclose(script);script=0;logf("BENCH done");return true;}
API int64_t ds_pump(DsEv*o,size_t n,uint32_t wait){takeWindow();{int64_t g;if(script&&scripted(o,n,g))return g;}shown=false;
 std::unique_lock<std::mutex>g(mu);auto due=[]{return !inbox.empty()||winDue;};if(inbox.empty()&&wait)cv.wait_for(g,std::chrono::milliseconds(wait),due);
 while(asleep&&inbox.empty()){if(winDue){g.unlock();takeWindow();g.lock();continue;}cv.wait(g);} // put away: nothing to draw, nothing to do
 size_t k=std::min(n,inbox.size());memcpy(o,inbox.data(),k*sizeof(DsEv));inbox.erase(inbox.begin(),inbox.begin()+(long)k);g.unlock();takeWindow();QueryPerformanceCounter(&woke);return(int64_t)k;}
/// What has happened by now, without ever waiting: for work that holds the app up, see listens() in exports.blood. The window may be taken away meanwhile, and Android waits for that.
API int64_t ds_peek(DsEv*o,size_t n){takeWindow();if(script)return 0;std::lock_guard<std::mutex>g(mu);size_t k=std::min(n,inbox.size());memcpy(o,inbox.data(),k*sizeof(DsEv));inbox.erase(inbox.begin(),inbox.begin()+(long)k);return(int64_t)k;}
/// One line in the log for every export: what it was, how long it took, how large the file is. Without a name one begins.
API void ds_export_log(const uint8_t*p,size_t n,const uint8_t*path,size_t m){static double from;if(!n){from=tick();return;}struct stat a={};if(m)::stat(wide(path,m).c_str(),&a);logf("export %.*s: %.2f s, %.2f MB file",(int)n,(const char*)p,(tick()-from)/1000,(double)a.st_size/1048576);}
/// What somebody is doing, for a note after a crash. Not kept here yet.
API void ds_doing(const uint8_t*,size_t){}
// ---- files
static std::string answer;static bool answered;
API int64_t ds_dialog(uint32_t k,uint8_t*o,size_t n){size_t z=0;while(z<n&&o[z])z++;{std::lock_guard<std::mutex>g(mu);answered=false;}static jmethodID m=E->GetMethodID(Me,"ask","(ILjava/lang/String;)V");jstring s=E->NewStringUTF(wide(o,z).c_str());E->CallVoidMethod(me,m,(jint)std::min(k,10u),s);E->DeleteLocalRef(s);if(threw())return 0;
 std::unique_lock<std::mutex>g(mu);while(!answered){if(winDue){g.unlock();takeWindow();g.lock();continue;}cv.wait(g);}std::string r=answer;g.unlock();return out(r,o,n);}
static void tell(const char*what,const std::string&s){jmethodID m=E->GetMethodID(Me,what,"(Ljava/lang/String;)V");jstring j=E->NewStringUTF(s.c_str());E->CallVoidMethod(me,m,j);E->DeleteLocalRef(j);threw();}
/// How much of the picture is painted, for a bar while a drawing opens: as on Windows not known here.
API float ds_painted(void){return 1;}
API void ds_reveal(const uint8_t*p,size_t n){(void)p;(void)n;}
API int32_t ds_share(const uint8_t*p,size_t n){if(!n)return 1;std::string s=wide(p,n);if(access(s.c_str(),R_OK))return 0;tell("share",s);return 1;}
/// Writes a drawing back to where it was picked, see Files.java. -1: a file of the app itself. Without data the copy here becomes what the file is now.
API int32_t ds_put(const uint8_t*p,size_t n,const uint8_t*d,size_t m){std::string f=wide(p,n);if(!f.compare(0,docs.size()+1,docs+"/"))return -1;static jmethodID j=E->GetMethodID(Me,"put","(Ljava/lang/String;Ljava/nio/ByteBuffer;)I");jstring s=E->NewStringUTF(f.c_str());jobject b=m?E->NewDirectByteBuffer((void*)d,(jlong)m):0;jint r=E->CallIntMethod(me,j,s,b);if(threw())r=0;E->DeleteLocalRef(s);if(b)E->DeleteLocalRef(b);return r;}
API int64_t ds_opened(uint8_t*o,size_t n){std::lock_guard<std::mutex>g(mu);std::string s=handed;handed="";return out(s,o,n);}
API int64_t ds_datadir(uint8_t*o,size_t n){if(!getenv("DS_SCRIPT"))return out(docs,o,n);std::string t=docs+"/bench";mkdir(t.c_str(),0700);if(!getenv("DS_KEEP"))unlink((t+"/autosave.slop").c_str());return out(t,o,n);}
API int64_t ds_files(const uint8_t*p,size_t n,uint8_t*o,size_t m){std::string d=wide(p,n),r;std::vector<std::string>v;if(DIR*h=opendir(d.c_str())){while(dirent*e=readdir(h)){struct stat s;std::string f=e->d_name;if(f[0]!='.'&&!::stat((d+"/"+f).c_str(),&s)&&S_ISREG(s.st_mode))v.push_back(f);}closedir(h);}std::sort(v.begin(),v.end());for(auto&f:v)r+=f+"\n";return out(r,o,m);}
API uint64_t ds_mtime(const uint8_t*p,size_t n){struct stat s;if(::stat(wide(p,n).c_str(),&s))return 0;return(uint64_t)s.st_mtim.tv_sec*1000000000ull+(uint64_t)s.st_mtim.tv_nsec;}
API void ds_cursor(uint32_t k){(void)k;}API int32_t ds_fullscreen(void){return 0;}API void ds_title(const uint8_t*p,size_t n){(void)p;(void)n;}
API void ds_typing(uint32_t on){typing_=on!=0;static jmethodID m=E->GetMethodID(Me,"typing","(I)V");E->CallVoidMethod(me,m,(jint)on);threw();}
// ---- called by Java, on its own thread
J(void,start)(JNIEnv*e,jobject o,jstring dir,jfloat scale,jstring play,jboolean keep){if(keep){setenv("DS_KEEP","1",1);setenv("DS_SIZE","2224x1668x2",1);}e->GetJavaVM(&vm);const char*c=e->GetStringUTFChars(dir,0);docs=c;e->ReleaseStringUTFChars(dir,c);if(play){c=e->GetStringUTFChars(play,0);setenv("DS_SCRIPT",c,1);e->ReleaseStringUTFChars(play,c);}dpi=scale;me=e->NewGlobalRef(o);Me=(jclass)e->NewGlobalRef(e->GetObjectClass(o));
 pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,16u<<20);pthread_t t;pthread_create(&t,&a,[](void*)->void*{vm->AttachCurrentThread(&E,0);{std::unique_lock<std::mutex>g(mu);cv.wait(g,[]{return winDue&&nextWin;});}static char n[]="drawslop";char*v[]={n,0};int r=blood_main(1,v,environ);logf("app loop ended %d",r);_exit(0);return 0;},0);}
J(void,window)(JNIEnv*e,jobject,jobject s,jint w,jint h){std::unique_lock<std::mutex>g(mu);if(nextWin)ANativeWindow_release(nextWin);nextWin=s?ANativeWindow_fromSurface(e,s):0;if(s){nextW=(UINT)w;nextH=(UINT)h;}winDue=true;winDone=false;cv.notify_all();if(!s)cv.wait_for(g,std::chrono::seconds(3),[]{return winDone;});}
J(void,away)(JNIEnv*,jobject,jboolean y){if(y){DsEv e={};e.kind=12;e.t=nowms();post(e);}{std::lock_guard<std::mutex>g(mu);asleep=y;}cv.notify_all();}
/// v: x, y, pressure, tilt x, tilt y in turn per point; t: when, in the milliseconds of uptime.
J(void,points)(JNIEnv*e,jobject,jint kind,jint dev,jint id,jint flags,jfloatArray v,jlongArray t,jint n){jfloat f[5*256];jlong q[256];n=std::min(n,256);e->GetFloatArrayRegion(v,0,n*5,f);e->GetLongArrayRegion(t,0,n,q);{std::lock_guard<std::mutex>g(mu);for(int i=0;i<n;i++){DsEv o={};o.kind=(uint32_t)(kind==3&&i<n-1?2:kind);o.dev=(uint32_t)dev;o.id=(uint32_t)id;o.flags=(uint32_t)flags;o.x=f[i*5];o.y=f[i*5+1];o.p=f[i*5+2];o.tx=f[i*5+3];o.ty=f[i*5+4];o.t=(uint32_t)std::max(0.,(double)q[i]-t0_);inbox.push_back(o);}}cv.notify_all();}
J(void,key)(JNIEnv*,jobject,jint kind,jint k,jint flags){DsEv e={};e.kind=(uint32_t)kind;e.key=(uint32_t)k;e.flags=(uint32_t)flags;e.t=nowms();post(e);}
J(void,answer)(JNIEnv*e,jobject,jstring s){std::string r;if(s){const char*c=e->GetStringUTFChars(s,0);r=c;e->ReleaseStringUTFChars(s,c);}{std::lock_guard<std::mutex>g(mu);answer=r;answered=true;}cv.notify_all();}
J(void,settle)(JNIEnv*,jclass){sync();}
J(void,hand)(JNIEnv*e,jobject,jstring s){const char*c=e->GetStringUTFChars(s,0);{std::lock_guard<std::mutex>g(mu);handed=c;}e->ReleaseStringUTFChars(s,c);push(14,0,0,0,0,0,0);}
