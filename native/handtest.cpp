// Plays the hands of somebody at one window of a test copy, by messages to that window alone: the mouse, keyboard and pen of the computer are not touched.
// handtest.exe PROGRAM STEP.. : start [file], wait MS, again FILE (a second start: how it ends), drop FILE, down X Y, move X Y, up X Y, key VK, press VK, let VK, type TEXT, blur, min, back, size W H, close, leave (log off, as told to this window), stay (log off called off), kill, title
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"shell32.lib")
static std::wstring exe;static HWND W;static PROCESS_INFORMATION P;
static BOOL CALLBACK mine(HWND h,LPARAM l){DWORD id=0;GetWindowThreadProcessId(h,&id);wchar_t c[200]=L"";GetClassNameW(h,c,200);if(id==*(DWORD*)l&&!wcsncmp(c,L"Drawslop",8)){W=h;return FALSE;}return TRUE;}
static PROCESS_INFORMATION run(const wchar_t*file){std::wstring c=L"\""+exe+L"\"";if(file&&*file)c+=L" \""+std::wstring(file)+L"\"";STARTUPINFOW s={sizeof s};PROCESS_INFORMATION p={};std::vector<wchar_t>b(c.begin(),c.end());b.push_back(0);if(!CreateProcessW(exe.c_str(),b.data(),0,0,FALSE,0,0,0,&s,&p))printf("start failed %lu\n",GetLastError());return p;}
static bool alive(){DWORD c=0;return P.hProcess&&GetExitCodeProcess(P.hProcess,&c)&&c==STILL_ACTIVE;}
int wmain(int n,wchar_t**v){exe=v[1];setvbuf(stdout,0,_IONBF,0);for(int i=2;i<n;i++){std::wstring s=v[i];auto num=[&]{return i+1<n?_wtoi(v[++i]):0;};auto at=[&]{int x=num();int y=num();return MAKELPARAM(x,y);};
 if(s==L"start"){const wchar_t*f=i+1<n?v[++i]:L"";P=run(!wcscmp(f,L"-")?0:f);W=0;for(int k=0;k<300&&!W;k++){Sleep(50);EnumWindows(mine,(LPARAM)&P.dwProcessId);}printf("started, window %s\n",W?"found":"NOT found");if(!W)break;}
 else if(s==L"wait")Sleep(num());
 else if(s==L"again"){LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);const wchar_t*q=v[++i];auto p=run(!wcscmp(q,L"-")?0:q);DWORD r=WaitForSingleObject(p.hProcess,25000),c=0;GetExitCodeProcess(p.hProcess,&c);QueryPerformanceCounter(&b);HWND k=W;W=0;EnumWindows(mine,(LPARAM)&p.dwProcessId);printf("second start: %s, code %lu, after %.2f s, window of its own: %s\n",r==WAIT_OBJECT_0?"ended":"STILL RUNNING",c,(b.QuadPart-a.QuadPart)/(double)f.QuadPart,W?"YES":"no");W=k;if(r!=WAIT_OBJECT_0)TerminateProcess(p.hProcess,1);}
 else if(s==L"drop"){std::wstring q=v[++i];for(auto&c:q)if(c==L'/')c=L'\\';size_t z=sizeof(DROPFILES)+(q.size()+2)*2;HGLOBAL g=GlobalAlloc(GHND,z);auto*d=(DROPFILES*)GlobalLock(g);d->pFiles=sizeof(DROPFILES);d->fWide=TRUE;memcpy((char*)d+sizeof(DROPFILES),q.c_str(),q.size()*2);GlobalUnlock(g);printf("drop %s\n",PostMessageW(W,WM_DROPFILES,(WPARAM)g,0)?"sent":"failed");}
 else if(s==L"down"){auto l=at();PostMessageW(W,WM_LBUTTONDOWN,MK_LBUTTON,l);}else if(s==L"move"){auto l=at();PostMessageW(W,WM_MOUSEMOVE,MK_LBUTTON,l);}else if(s==L"up"){auto l=at();PostMessageW(W,WM_LBUTTONUP,0,l);}
 else if(s==L"key"){int k=num();PostMessageW(W,WM_KEYDOWN,k,1);PostMessageW(W,WM_KEYUP,k,0xC0000001);}else if(s==L"press")PostMessageW(W,WM_KEYDOWN,num(),1);else if(s==L"let")PostMessageW(W,WM_KEYUP,num(),0xC0000001);
 else if(s==L"type"){for(const wchar_t*q=v[++i];*q;q++)PostMessageW(W,WM_CHAR,*q,1);}
 else if(s==L"blur")SendMessageW(W,WM_KILLFOCUS,0,0);else if(s==L"min")ShowWindow(W,SW_SHOWMINNOACTIVE);else if(s==L"back")ShowWindow(W,SW_SHOWNOACTIVATE);
 else if(s==L"size"){int w=num(),h=num();ShowWindow(W,SW_SHOWNOACTIVATE);SetWindowPos(W,0,0,0,w,h,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOMOVE);}
 else if(s==L"leave"||s==L"stay"){DWORD_PTR r=0,q=0;LRESULT a=SendMessageTimeoutW(W,WM_QUERYENDSESSION,0,0,SMTO_NORMAL,5000,&r),b=SendMessageTimeoutW(W,WM_ENDSESSION,s==L"leave",0,SMTO_NORMAL,5000,&q);printf("Windows ends the session%s: asked %s, may %s, told %s\n",s==L"leave"?"":", then does not",a?"heard":"NO ANSWER",r?"yes":"no",b?"heard":"NO ANSWER");} // as Windows does it, to this window alone
 else if(s==L"kill"){TerminateProcess(P.hProcess,1);WaitForSingleObject(P.hProcess,5000);printf("ended at once, from outside\n");return 0;}
 else if(s==L"title"){wchar_t b[300]=L"";GetWindowTextW(W,b,300);printf("title: %ls, %s\n",b,IsIconic(W)?"put away":"open");}
 else if(s==L"close"){PostMessageW(W,WM_CLOSE,0,0);DWORD r=WaitForSingleObject(P.hProcess,15000);printf("close: %s\n",r==WAIT_OBJECT_0?"ended":"DID NOT END");}
 if(P.hProcess&&!alive()&&s!=L"close"){DWORD c=0;GetExitCodeProcess(P.hProcess,&c);printf("the program ended by itself at step %ls, code %lu\n",s.c_str(),c);return 1;}}
 if(alive())TerminateProcess(P.hProcess,1);return 0;}
