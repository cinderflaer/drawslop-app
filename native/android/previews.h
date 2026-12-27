// Small pictures of drawings, read without anybody waiting for them, as in native/ios/previews.h. Included at the end of host_win.cpp.
// ds_pic of the shared part keeps the app waiting; port.h calls it picNow, and the one here stands in front of it.
#pragma once
#include <deque>
#undef ds_pic
struct Pixels{UINT w=0,h=0;std::vector<uint8_t>b;};
/// A picture file as premultiplied RGBA, upright, its longer side at most `most`. e: of the thread that asks.
static Pixels pixels(JNIEnv*e,const std::string&path,int most){Pixels o;static jmethodID m=e->GetStaticMethodID(Me,"decode","(Ljava/lang/String;II[I)[B");auto threw=[e]{if(!e->ExceptionCheck())return false;e->ExceptionDescribe();e->ExceptionClear();return true;};
 jstring s=e->NewStringUTF(path.c_str());jintArray z=s?e->NewIntArray(2):0;jbyteArray a=z?(jbyteArray)e->CallStaticObjectMethod(Me,m,s,(jint)most,(jint)0,z):0;
 if(!threw()&&a){jint q[2]={};e->GetIntArrayRegion(z,0,2,q);const size_t n=(size_t)e->GetArrayLength(a);if(q[0]>0&&q[1]>0&&n>=(size_t)q[0]*q[1]*4){o.w=(UINT)q[0];o.h=(UINT)q[1];o.b.resize(n);e->GetByteArrayRegion(a,0,(jsize)n,(jbyte*)o.b.data());}}
 if(a)e->DeleteLocalRef(a);if(z)e->DeleteLocalRef(z);if(s)e->DeleteLocalRef(s);return o;}
/// A picture asked for ahead of time: which file, and what came of it. no: only the last one asked for a place counts.
/// Never taken down: a thread may still be reading when the app ends.
struct Coming{std::string path;uint32_t no=0;bool done=false;Pixels p;};static auto&coming=*new std::map<uint32_t,Coming>;static auto&comingM=*new std::mutex;static auto&comingC=*new std::condition_variable;static auto&comingQ=*new std::deque<std::pair<uint32_t,uint32_t>>;
static void readAlong(){JNIEnv*e=0;if(vm->AttachCurrentThread(&e,0)!=JNI_OK)return;std::unique_lock<std::mutex>g(comingM);
 for(;;){comingC.wait(g,[]{return!comingQ.empty();});auto q=comingQ.front();comingQ.pop_front();auto mine=[&]{auto i=coming.find(q.first);return i!=coming.end()&&i->second.no==q.second?&i->second:nullptr;};Coming*c=mine();if(!c)continue;
  std::string path=c->path;g.unlock();Pixels p=pixels(e,path,640);g.lock();if((c=mine())){c->p=std::move(p);c->done=true;}}}
/// -1 until it has been read; ask again with the same path. Then as ds_pic.
static int32_t picSoon(uint32_t sl,const std::string&path){static uint32_t no;Pixels p;
 {std::lock_guard<std::mutex>g(comingM);auto i=coming.find(sl);if(i!=coming.end()&&i->second.path==path){if(!i->second.done)return-1;p=std::move(i->second.p);coming.erase(i);}
  else{if(!no)for(int k=0;k<2;k++)std::thread(readAlong).detach();Coming c;c.path=path;c.no=++no;coming[sl]=std::move(c);SAFE(picV[sl]);comingQ.push_back({sl,no});comingC.notify_one();return-1;}}
 SAFE(picV[sl]);if(!p.w)return 0;D3D11_TEXTURE2D_DESC d={p.w,p.h,0,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},0,D3D11_BIND_SHADER_RESOURCE,0,D3D11_RESOURCE_MISC_GENERATE_MIPS};ID3D11Texture2D*t=0;if(FAILED(D->CreateTexture2D(&d,0,&t)))return 0;
 C->UpdateSubresource(t,0,0,p.b.data(),p.w*4,0);D->CreateShaderResourceView(t,0,&picV[sl]);SAFE(t);if(!picV[sl])return 0;C->GenerateMips(picV[sl]);return(int32_t)(p.w<<16|p.h);}
API int32_t ds_pic(uint32_t sl,const uint8_t*p,size_t n){const uint32_t at=sl&65535;if(at>255)return 0;if(picV.size()<=at)picV.resize(at+1,0);if((sl&65536)&&n)return picSoon(at,wide(p,n));{std::lock_guard<std::mutex>g(comingM);coming.erase(at);}return picNow(sl,p,n);}
