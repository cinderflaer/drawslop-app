// What the Windows side has in native/win/shade.h: there shaders are compiled on other threads and kept in a file. Here the driver keeps them, and they are made on the spot.
#pragma once
#include <functional>
static double sinceStart(){return tick()-t0_;}
static std::string startNote;static void startStep(const char*what){char b[64];snprintf(b,64,"%s%s %.0f",startNote.empty()?"":", ",what,sinceStart());startNote+=b;}
static bool shadeNew=false;
static void shade(const std::string&s,const char*e,const char*t,bool,std::function<void(ID3DBlob*)>f){ID3DBlob*b=comp(s,e,t,0);if(b){f(b);b->Release();}}
static void shadeGo(){}static bool shadeDone(int){return true;}static void shadeWait(int){}static void shadeEnd(){}static void shadeWrite(){}
// A test copy that runs behind other windows, with the screen off: only on Windows.
static const bool dark_=false,backTest=false;
static bool opening=false; // no layers are shown yet
static uint32_t touched;   // when something was last done with the app: a frame does less work while somebody draws
static void follow(const float*){} // the colour of the window's title bar
static const HRESULT DXGI_STATUS_OCCLUDED=0x087A0001;
