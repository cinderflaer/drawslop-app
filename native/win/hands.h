// What hands do on Windows besides pen, finger and mouse on the page: one Drawslop at a time, files that are double-clicked or dropped, what happens
// when Windows takes something away, the title bar, a keyboard on the glass. Comes in after push() and before the window procedure of host_win.cpp.
#pragma once

// ---- one at a time
// Two of them would write the same autosave, and the last one to close would win. A second start hands its files to the first, brings that up, and ends.
static const ULONG_PTR ASK=0x504f4c53; // "SLOP": the kind of message that carries a file
static std::vector<std::wstring>asked; // files to open, in the order they came
static bool known(const std::wstring&p){size_t d=p.find_last_of(L'.');if(d==std::wstring::npos)return false;std::wstring e=p.substr(d+1);static const wchar_t*K[]={L"slop",L"svg",L"ai",L"abr",L"slopbrush",L"png",L"jpg",L"jpeg",L"bmp",L"tif",L"tiff"};for(auto k:K)if(!_wcsicmp(e.c_str(),k))return true;return false;}
static void ask(std::wstring p){if(p.empty()||p.size()>1000||!known(p)||asked.size()>63)return;DWORD a=GetFileAttributesW(p.c_str());if(a==INVALID_FILE_ATTRIBUTES||(a&FILE_ATTRIBUTE_DIRECTORY))return;for(auto&c:p)if(c==L'\\')c=L'/';asked.push_back(p);}
/// The files this program was started with, with their whole path: the one that is running has another folder at hand.
static std::vector<std::wstring>given(){std::vector<std::wstring>o;int c=0;LPWSTR*v=CommandLineToArgvW(GetCommandLineW(),&c);if(!v)return o;for(int i=1;i<c;i++){wchar_t b[1024];DWORD k=GetFullPathNameW(v[i],1024,b,0);if(k&&k<1024&&known(b))o.push_back(b);}LocalFree(v);return o;}
/// Which Drawslop this is: the real one, or a test copy with the folder it works in. Only the same one counts as the same.
static std::wstring self(){wchar_t b[MAX_PATH]=L"";GetModuleFileNameW(0,b,MAX_PATH);std::wstring s=b;size_t a=s.find_last_of(L"\\/");s=s.substr(a==std::wstring::npos?0:a+1);a=s.find_last_of(L'.');if(a!=std::wstring::npos)s.resize(a);for(auto&c:s)c=(wchar_t)towlower(c);
 if(testCopy()){wchar_t d[MAX_PATH];if(GetEnvironmentVariableW(L"DS_DATA",d,MAX_PATH)){uint32_t h=2166136261u;for(wchar_t*q=d;*q;q++)h=(h^towlower(*q))*16777619u;s+=std::to_wstring(h);}}return s;}
static const wchar_t*className(){static std::wstring n=self()==L"drawslop"?L"Drawslop":L"Drawslop "+self();return n.c_str();}
/// False when another one runs already: that has the files now, and this one is to end without a window.
static bool firstOne(){if(script||GetEnvironmentVariableW(L"DS_SHADERS",0,0)>0)return true;HANDLE m=CreateMutexW(0,FALSE,(L"Local\\Drawslop-"+self()).c_str());if(!m||GetLastError()!=ERROR_ALREADY_EXISTS){for(auto&p:given())ask(p);return true;} // the handle stays open as long as this runs
 HWND o=0;for(int i=0;i<300&&!(o=FindWindowW(className(),0));i++){if(WaitForSingleObject(m,0)==WAIT_ABANDONED)return true;Sleep(100);} // it may still be starting
 bool heard=o!=0; /* a large drawing that opens can keep it busy: a minute, not the five seconds Windows allows */ if(o){DWORD id=0;GetWindowThreadProcessId(o,&id);AllowSetForegroundWindow(id);auto v=given();v.push_back(L"");/* nothing to open: only come up */ for(auto&p:v){COPYDATASTRUCT c={ASK,(DWORD)((p.size()+1)*2),(void*)p.c_str()};DWORD_PTR r=0;heard=heard&&SendMessageTimeoutW(o,WM_COPYDATA,0,(LPARAM)&c,SMTO_NORMAL,60000,&r);}}
 if(!heard)MessageBoxW(0,L"Drawslop is already open, but it does not answer. Wait a moment, or close it in Task Manager and start it again.",L"Drawslop",MB_ICONWARNING|MB_SETFOREGROUND);return false;}

// ---- the title bar goes with the interface
static void barColour(bool light){static int was=-1;if(was==(int)light)return;was=light;BOOL dark=!light;DwmSetWindowAttribute(W,20,&dark,4);COLORREF bar=light?RGB(0xf6,0xf6,0xf7):RGB(0x1c,0x1c,0x1f),ink=light?RGB(0x26,0x26,0x2a):RGB(0xec,0xec,0xee);DwmSetWindowAttribute(W,35,&bar,4);DwmSetWindowAttribute(W,36,&ink,4);}
/// The colour around the page tells which of the two interfaces is on.
static void follow(const float*desk){barColour(desk[0]+desk[1]+desk[2]>1.5f);}

// ---- a keyboard on the glass
// Shown when the app wants text and nothing but a finger or pen is at hand. Windows shows its own for the fields of other programs, but these are drawn.
static uint32_t lastDev; // what touched the window last: 0 mouse, 1 pen, 2 finger
// The few things of WinRT it takes; its own headers are not in the build.
struct Inspect:IUnknown{virtual HRESULT STDMETHODCALLTYPE a(ULONG*,IID**)=0;virtual HRESULT STDMETHODCALLTYPE b(void**)=0;virtual HRESULT STDMETHODCALLTYPE c(int*)=0;};typedef struct WinText_*WinText;struct WinTextRoom{void*p[3];};
struct PaneInterop:Inspect{virtual HRESULT STDMETHODCALLTYPE GetForWindow(HWND,REFIID,void**)=0;};
struct Pane2:Inspect{virtual HRESULT STDMETHODCALLTYPE TryShow(unsigned char*)=0;virtual HRESULT STDMETHODCALLTYPE TryHide(unsigned char*)=0;};
static void glassKeys(bool on){typedef HRESULT(WINAPI*Make)(PCWSTR,UINT32,void*,WinText*);typedef HRESULT(WINAPI*Get)(WinText,REFIID,void**);static const IID INTEROP={0x75CF2C57,0x9195,0x4931,{0x83,0x32,0xF0,0xB4,0x09,0xE9,0x16,0xAF}},PANE2={0x8A6B3F26,0x7090,0x4793,{0x94,0x4C,0xC3,0xF2,0xCD,0xE2,0x62,0x76}};
 static bool tried;static Pane2*p;if(!tried){tried=true;HMODULE c=LoadLibraryW(L"combase.dll");Make mk=c?(Make)GetProcAddress(c,"WindowsCreateStringReference"):0;Get gt=c?(Get)GetProcAddress(c,"RoGetActivationFactory"):0;if(mk&&gt){static const wchar_t N[]=L"Windows.UI.ViewManagement.InputPane";WinTextRoom h;WinText s=0;PaneInterop*f=0;if(SUCCEEDED(mk(N,(UINT32)wcslen(N),&h,&s))&&SUCCEEDED(gt(s,INTEROP,(void**)&f))&&f){f->GetForWindow(W,PANE2,(void**)&p);f->Release();}}if(!p)logf("no keyboard on the glass");}
 unsigned char did=0;if(p){if(on)p->TryShow(&did);else p->TryHide(&did);}}

/// What the window hears besides drawing. True when it was dealt with here; `r` is the answer.
static bool hands(HWND h,UINT m,WPARAM w,LPARAM l,LRESULT&r){r=0;switch(m){
 // Windows took a touch back: the side of a hand, or a finger where the pen is. It is not a finger that lifts: that would be a tap.
 case WM_POINTERUP:if(!IS_POINTER_CANCELED_WPARAM(w))return false;/* fall through */
 case WM_POINTERCAPTURECHANGED:{POINTER_INPUT_TYPE t=PT_POINTER;UINT id=GET_POINTERID_WPARAM(w);if(!GetPointerType(id,&t))t=lastDev==1?PT_PEN:lastDev==2?PT_TOUCH:PT_MOUSE;push(11,t==PT_PEN?1:t==PT_TOUCH?2:0,id,0,0,0,0);return true;}
 case WM_POINTERDOWN:{POINTER_INPUT_TYPE t;if(GetPointerType(GET_POINTERID_WPARAM(w),&t))lastDev=t==PT_PEN?1:t==PT_TOUCH?2:0;return false;}
 // The keyboard went to another window: nobody will tell that the space bar was let go.
 case WM_KILLFOCUS:push(6,0,0,0,0,0,0);Q.back().key=VK_SPACE;return false;
 // Put away: saved, as a tablet does when the app goes to the background. Shutting down is in host_win.cpp.
 case WM_SIZE:if(w==SIZE_MINIMIZED)push(12,0,0,0,0,0,0);return false;
 case WM_COPYDATA:{const COPYDATASTRUCT*c=(const COPYDATASTRUCT*)l;if(!c||c->dwData!=ASK||!c->lpData||c->cbData<2||c->cbData>2100||(c->cbData&1))return false;const wchar_t*p=(const wchar_t*)c->lpData;if(p[c->cbData/2-1])return false;ask(p);if(IsIconic(h))ShowWindow(h,SW_RESTORE);SetForegroundWindow(h);r=TRUE;return true;}
 case WM_DROPFILES:{HDROP d=(HDROP)w;UINT n=DragQueryFileW(d,0xffffffff,0,0);for(UINT i=0;i<n;i++){wchar_t b[1024];if(DragQueryFileW(d,i,b,1024))ask(b);}DragFinish(d);SetForegroundWindow(h);return true;}
 }return false;}
