// The pictures ds_export makes, on their way to a file. Android packs them in Java, see savePng there.
#pragma once
/// Lets go of all that was made as large as the file.
static void fileGone(){C->ClearState();drop();for(auto&b:befs)if(b.w!=cw||b.h!=ch){SAFE(b.v);SAFE(b.t);b.w=b.h=0;}for(auto&q:sheets)if(!q.busy&&(q.w!=cw||q.h!=ch))q.drop();C->Flush();}
/// What the list of layers shows of hidden layers. Nobody paints those again before they are shown, so a file puts their pictures aside and the next frame takes them back:
/// after every PNG or JPG their little pictures were empty.
static struct{UINT w=0,h=0;ID3D11Texture2D*t[MAXL]={};ID3D11ShaderResourceView*v[MAXL]={};LState z[MAXL]={};}hid;
static void hiddenGone(){for(int t=0;t<MAXL;t++){SAFE(hid.v[t]);SAFE(hid.t[t]);}}
static void hiddenAside(){if(!tw)return;/* a file was made just before: they are aside already */hiddenGone();hid.w=tw;hid.h=th;for(auto&q:ll){const int t=q.tex%MAXL;if(q.visible||!lyT[t]||!lyV[t])continue;std::swap(hid.t[t],lyT[t]);std::swap(hid.v[t],lyV[t]);hid.z[t]=ls[t];}}
static void hiddenBack(){if(hid.w==tw&&hid.h==th)for(int t=0;t<MAXL;t++)if(hid.v[t]){SAFE(lyV[t]);SAFE(lyT[t]);std::swap(hid.t[t],lyT[t]);std::swap(hid.v[t],lyV[t]);ls[t]=hid.z[t];ls[t].ok=false;}hiddenGone();}
#ifdef _WIN32
#include <atomic>
#include <thread>
static IWICImagingFactory*wic();
/// Writes a picture the processor can read to a file, straight colour. As a JPG when quality is above 0; dpi 0 leaves the print size unsaid.
/// A few lines at a time, so it needs no second picture as large. Whole or not at all: what was there under this name stays until the new one is complete.
/// Touches nothing of the graphics, so any thread may do it; `no` stops it.
static bool written(const std::wstring&path,const D3D11_MAPPED_SUBRESOURCE&mp,UINT w,UINT h,float dpi,float quality,const std::atomic<bool>*no=0){
 const std::wstring part=path+L".new";const bool jpg=quality>0;bool ok=false;IWICStream*st=0;IWICBitmapEncoder*en=0;IWICBitmapFrameEncode*fr=0;IPropertyBag2*pb=0;wic()->CreateStream(&st);
 if(st&&SUCCEEDED(st->InitializeFromFilename(part.c_str(),GENERIC_WRITE))&&SUCCEEDED(wic()->CreateEncoder(jpg?GUID_ContainerFormatJpeg:GUID_ContainerFormatPng,0,&en))&&SUCCEEDED(en->Initialize(st,WICBitmapEncoderNoCache))&&SUCCEEDED(en->CreateNewFrame(&fr,&pb))){
  if(jpg&&pb){PROPBAG2 k={};wchar_t kn[]=L"ImageQuality";k.pstrName=kn;VARIANT v;VariantInit(&v);v.vt=VT_R4;v.fltVal=quality;pb->Write(1,&k,&v);}
  WICPixelFormatGUID g=jpg?GUID_WICPixelFormat24bppBGR:GUID_WICPixelFormat32bppBGRA;ok=SUCCEEDED(fr->Initialize(jpg?pb:0))&&SUCCEEDED(fr->SetSize(w,h));if(ok&&dpi>0)fr->SetResolution(dpi,dpi);ok=ok&&SUCCEEDED(fr->SetPixelFormat(&g));
  if(ok&&jpg){wchar_t dir[MAX_PATH];IWICColorContext*cc=0;UINT k=GetSystemDirectoryW(dir,MAX_PATH);if(k&&k<MAX_PATH&&SUCCEEDED(wic()->CreateColorContext(&cc))&&SUCCEEDED(cc->InitializeFromFilename((std::wstring(dir)+L"\\spool\\drivers\\color\\sRGB Color Space Profile.icm").c_str())))fr->SetColorContexts(1,&cc);SAFE(cc);} // says it is sRGB, as on the iPad
  const UINT row=jpg?(w*3+3)/4*4:w*4,some=64;std::vector<uint8_t>o((size_t)row*some);
  for(UINT y=0;y<h&&ok;y+=some){if(no&&*no){ok=false;break;}const UINT k=std::min(some,h-y);for(UINT j=0;j<k;j++){const uint8_t*q=(const uint8_t*)mp.pData+(size_t)(y+j)*mp.RowPitch;uint8_t*z=&o[(size_t)j*row];for(UINT x=0;x<w;x++,q+=4,z+=jpg?3:4){float al=q[3]/255.f;for(int c=0;c<3;c++)z[2-c]=al>0?(uint8_t)std::min(255.f,q[c]/al+.5f):0;if(!jpg)z[3]=q[3];}}ok=SUCCEEDED(fr->WritePixels(k,row,row*k,o.data()));}
  ok=ok&&SUCCEEDED(fr->Commit())&&SUCCEEDED(en->Commit());}
 SAFE(pb);SAFE(fr);SAFE(en);SAFE(st);const auto stopped=[&]{return no&&*no;};
 // A cloud program or a virus scanner may hold the old file for a moment; one that keeps it open may still let it be written into.
 if(ok&&stopped())ok=false;else if(ok){ok=false;for(int i=0;i<5&&!ok&&!stopped();i++){if(i)Sleep(60);ok=MoveFileExW(part.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING);}ULARGE_INTEGER room={};if(!ok&&!stopped()&&GetDiskFreeSpaceExW(path.substr(0,path.find_last_of(L"/\\")+1).c_str(),&room,0,0)&&room.QuadPart>(uint64_t)w*h*5&&CopyFileW(part.c_str(),path.c_str(),FALSE)){ok=true;DeleteFileW(part.c_str());}} // only with room for all of it: a full disk must not cost the old one
 if(!ok){if(!stopped())logf("picture %ux%u not written, error %lu",w,h,GetLastError());DeleteFileW(part.c_str());}return ok;}
static int packed(const std::wstring&path,ID3D11Texture2D*t,UINT w,UINT h,float dpi,float quality){D3D11_MAPPED_SUBRESOURCE mp;if(!t||!wic()||FAILED(C->Map(t,0,D3D11_MAP_READ,0,&mp)))return 0;const bool ok=written(path,mp,w,h,dpi,quality);C->Unmap(t,0);return ok;}
/// A finished picture that is written on a thread of its own, so the app goes on listening and Cancel works meanwhile. how: 0 under way, 1 written, 2 failed.
static struct{std::thread t;ID3D11Texture2D*from=0;std::atomic<int>how{0};std::atomic<bool>no{false};}outNow;
/// Not wanted any more, or done with. What was not complete yet leaves no trace.
static void fileStop(){if(!outNow.from)return;outNow.no=true;if(outNow.t.joinable())outNow.t.join();C->Unmap(outNow.from,0);SAFE(outNow.from);}
/// Takes the picture over and begins. 101: under way, and 0 when it can not.
static int32_t fileOut(const std::wstring&path,ID3D11Texture2D*from,UINT w,UINT h,float dpi,float quality){D3D11_MAPPED_SUBRESOURCE mp;fileStop();if(!wic()||FAILED(C->Map(from,0,D3D11_MAP_READ,0,&mp)))return 0;outNow.from=from;outNow.how=0;outNow.no=false;
 static bool once=false;if(!once){once=true;atexit([]{outNow.no=true;if(outNow.t.joinable())outNow.t.join();});} // the app is closed meanwhile
 outNow.t=std::thread([=]{const bool com=SUCCEEDED(CoInitializeEx(0,COINIT_MULTITHREADED));outNow.how=written(path,mp,w,h,dpi,quality,&outNow.no)?1:2;if(com)CoUninitialize();});return 101;}
/// How it stands: 101 under way, 1 the file is there, 0 it failed, -1 nothing is being written.
static int32_t fileOn(){if(!outNow.from)return -1;const int q=outNow.how;if(!q)return 101;fileStop();return q==1;}
static ID3D11Texture2D*staged(UINT w,UINT h){D3D11_TEXTURE2D_DESC d={w,h,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ};ID3D11Texture2D*t=0;D->CreateTexture2D(&d,0,&t);return t;}
/// How many lines of a picture are painted at a time: all of them when there is room, else bands with a rim that is thrown away, as on the iPad.
static const UINT BAND_RIM=48;API uint32_t ds_left(void);
static UINT bandOf(UINT w,UINT h,const std::vector<DsLayer>&v){double each=ms*8+45;for(auto&l:v)if(l.visible)each+=5.4;const double line=w*each/1048576,left=ds_left()*.8;if(!ds_left()||line*h<=left)return h;return std::min(h,(UINT)std::max(256.,left/line-2*BAND_RIM));}
#else
static void fileStop(){}
static int32_t fileOn(){return -1;}
#endif
