// When the next frame begins: as late as it can, so that the pen is asked where it is just before that is drawn.
#pragma once
/// How long the screen the window is on shows one picture, in ms.
static double screenMs(){static double v=1000./60;HMONITOR m=MonitorFromWindow(W,MONITOR_DEFAULTTONEAREST);if(m&&m!=hzOf){hzOf=m;MONITORINFOEXW i={};i.cbSize=sizeof i;DEVMODEW d={};d.dmSize=sizeof d;
  if(GetMonitorInfoW(m,&i)&&EnumDisplaySettingsW(i.szDevice,ENUM_CURRENT_SETTINGS,&d)&&d.dmDisplayFrequency>=24)v=1000./d.dmDisplayFrequency;}return v;}
static bool freed(){return WaitForSingleObjectEx(waitObj,60,TRUE)==WAIT_OBJECT_0;}
/// Called after a frame. The swap chain starts with one place free, so waiting once after every frame let each picture queue behind the one before it: the
/// line then ran one picture of the screen further behind the pen. Where the work fits well within a picture that place is taken away; where it does not it is given
/// back, as the chip then has to work on one while the next is made. work: what the processor did for the last frame, chip: what the graphics card did, in ms.
static void paceFrame(double work,double chip){static bool spare=true,quick=false;static double mean=-1;static UINT last=0;
 // Put away nothing holds a picture back, and whatever was still unfinished went round as fast as the processor could.
 if(S&&IsIconic(W)){MsgWaitForMultipleObjectsEx(0,0,16,QS_ALLINPUT,MWMO_INPUTAVAILABLE);while(WaitForSingleObject(waitObj,0)==WAIT_OBJECT_0){}spare=false;S->GetLastPresentCount(&last);return;}
 UINT now=0;if(S&&SUCCEEDED(S->GetLastPresentCount(&now))){static int missed=0;missed=now==last?std::min(missed+1,7):0;last=now;if(missed){Sleep(8*missed);return;}} // it was not handed over, so there is nothing to wait for; short of memory it is tried less and less often
 const double one=screenMs(),sum=std::min(work+chip,one*3);mean=mean<0?one:mean+(sum-mean)*.1;if(chip>0){if(mean<one*.6)quick=true;else if(mean>one*.8)quick=false;}
 if(!quick&&!spare){spare=true;return;}
 if(!freed()){spare=true;return;} // it comes too late, and then there is one too many
 if(quick&&spare){freed();spare=false;}}
