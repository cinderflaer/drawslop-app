// Small pictures of drawings, read without anybody waiting for them, as in native/ios/previews.h. Included by host_win.cpp.
#pragma once
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
struct Pixels{UINT w=0,h=0;std::vector<uint8_t>b;};
/// A picture file as premultiplied pixels, upright, its longer side at most `most`; any thread may ask, each with a factory of its own.
/// The file is read whole first and stays free meanwhile: the drawing may be renamed, deleted or painted again just now.
/// Somebody else may hold it just after it was written, such as a virus scanner: tried again for a moment, or the card would stay without a picture.
static Pixels pixels(IWICImagingFactory*F,const std::wstring&path,float most){Pixels o;if(!F)return o;HANDLE f=INVALID_HANDLE_VALUE;for(int i=0;i<5;i++){if(i)Sleep(60);f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(f!=INVALID_HANDLE_VALUE)break;const DWORD e=GetLastError();if(e!=ERROR_SHARING_VIOLATION&&e!=ERROR_ACCESS_DENIED)break;}if(f==INVALID_HANDLE_VALUE)return o;
 LARGE_INTEGER z={};DWORD got=0;std::vector<uint8_t>in;bool ok=GetFileSizeEx(f,&z)&&z.QuadPart>0&&z.QuadPart<(64<<20);if(ok){in.resize((size_t)z.QuadPart);ok=ReadFile(f,in.data(),(DWORD)in.size(),&got,0)&&got==in.size();}CloseHandle(f);if(!ok)return o;
 IWICStream*st=0;IWICBitmapDecoder*de=0;IWICBitmapFrameDecode*fr=0;IWICFormatConverter*cv=0;IWICBitmapScaler*sc=0;IWICBitmapFlipRotator*ro=0;IWICBitmap*bm=0;UINT w=0,h=0;F->CreateStream(&st);
 if(st&&SUCCEEDED(st->InitializeFromMemory(in.data(),(DWORD)in.size()))&&SUCCEEDED(F->CreateDecoderFromStream(st,0,WICDecodeMetadataCacheOnLoad,&de)))de->GetFrame(0,&fr);if(fr)fr->GetSize(&w,&h);
 if(w&&h){float k=std::min(1.f,most/std::max(w,h));w=std::max(1u,(UINT)(w*k+.5f));h=std::max(1u,(UINT)(h*k+.5f));F->CreateFormatConverter(&cv);F->CreateBitmapScaler(&sc);F->CreateBitmapFlipRotator(&ro);
  if(cv&&sc&&ro&&SUCCEEDED(sc->Initialize(fr,w,h,WICBitmapInterpolationModeFant))&&SUCCEEDED(cv->Initialize(sc,GUID_WICPixelFormat32bppPRGBA,WICBitmapDitherTypeNone,0,0,WICBitmapPaletteTypeCustom))&&SUCCEEDED(F->CreateBitmapFromSource(cv,WICBitmapCacheOnLoad,&bm))&&SUCCEEDED(ro->Initialize(bm,upright(fr)))&&SUCCEEDED(ro->GetSize(&w,&h))){
   o.b.resize((size_t)w*h*4);if(SUCCEEDED(ro->CopyPixels(0,w*4,(UINT)o.b.size(),o.b.data()))){o.w=w;o.h=h;}}}
 SAFE(ro);SAFE(bm);SAFE(cv);SAFE(sc);SAFE(fr);SAFE(de);SAFE(st);return o;}
/// A picture asked for ahead of time: which file, and what came of it. no: only the last one asked for a place counts.
/// Never taken down: a thread may still be reading when the app closes.
struct Coming{std::wstring path;uint32_t no=0;bool done=false;Pixels p;};static auto&coming=*new std::map<uint32_t,Coming>;static auto&comingM=*new std::mutex;static auto&comingC=*new std::condition_variable;static auto&comingQ=*new std::deque<std::pair<uint32_t,uint32_t>>;
static void forget(uint32_t sl){std::lock_guard<std::mutex>g(comingM);coming.erase(sl);}
static void readAlong(){CoInitializeEx(0,COINIT_MULTITHREADED);IWICImagingFactory*F=0;CoCreateInstance(CLSID_WICImagingFactory,0,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&F));std::unique_lock<std::mutex>g(comingM);
 for(;;){comingC.wait(g,[]{return!comingQ.empty();});auto q=comingQ.front();comingQ.pop_front();auto mine=[&]{auto i=coming.find(q.first);return i!=coming.end()&&i->second.no==q.second?&i->second:nullptr;};Coming*c=mine();if(!c)continue;
  std::wstring path=c->path;g.unlock();Pixels p=pixels(F,path,640);g.lock();if((c=mine())){c->p=std::move(p);c->done=true;}}}
/// -1 until it has been read; ask again with the same path. Then as ds_pic.
static int32_t picSoon(uint32_t sl,const std::wstring&path){static uint32_t no;Pixels p;
 {std::lock_guard<std::mutex>g(comingM);auto i=coming.find(sl);if(i!=coming.end()&&i->second.path==path){if(!i->second.done)return-1;p=std::move(i->second.p);coming.erase(i);}
  else{if(!no)for(int k=0;k<2;k++)std::thread(readAlong).detach();Coming c;c.path=path;c.no=++no;coming[sl]=std::move(c);SAFE(picV[sl]);comingQ.push_back({sl,no});comingC.notify_one();return-1;}}
 SAFE(picV[sl]);if(!p.w||!p.h)return 0;D3D11_TEXTURE2D_DESC d={p.w,p.h,0,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,D3D11_RESOURCE_MISC_GENERATE_MIPS};ID3D11Texture2D*t=0;if(FAILED(D->CreateTexture2D(&d,0,&t)))return 0;
 C->UpdateSubresource(t,0,0,p.b.data(),p.w*4,0);D->CreateShaderResourceView(t,0,&picV[sl]);SAFE(t);if(!picV[sl])return 0;C->GenerateMips(picV[sl]);return(int32_t)(p.w<<16|p.h);}
#undef ds_pic
/// With 65536 nobody waits for the picture; all others are read at once.
API int32_t ds_pic(uint32_t sl,const uint8_t*p,size_t n){const uint32_t at=sl&65535;if(at>255)return 0;if(picV.size()<=at)picV.resize(at+1,0);if((sl&65536)&&n)return picSoon(at,wide(p,n));forget(at);return picNow(sl,p,n);}
