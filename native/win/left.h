// How much memory the app may still take. An export has fewer pictures under way when it is little, and comes out the same.
#pragma once
/// In MB, never 0: that would mean nobody knows. What the PC has free, what it can promise at all, and what the graphics card has room for, whichever is least.
API uint32_t ds_left(void){MEMORYSTATUSEX s={sizeof s};if(!GlobalMemoryStatusEx(&s))return 0;double left=std::min(s.ullAvailPhys,s.ullAvailPageFile)/1048576.;
 if(testCopy()){wchar_t e[40];if(GetEnvironmentVariableW(L"DS_LEFT",e,40)){PROCESS_MEMORY_COUNTERS p={sizeof p};GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof p);left=_wtof(e)-p.PagefileUsage/1048576.;}} // for a test: as on a PC that has so much for the app
 DXGI_QUERY_VIDEO_MEMORY_INFO v={};if(boxCard&&SUCCEEDED(boxCard->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&v))&&v.Budget)left=std::min(left,((double)v.Budget-(double)v.CurrentUsage)/1048576.);
 return(uint32_t)std::clamp(left,1.,1e6);}
