// Save, for a drawing that has its place outside the folder of the app: ds_put.
#pragma once
static bool pour(HANDLE h,const uint8_t*d,size_t m){while(m){DWORD k=(DWORD)std::min(m,(size_t)1<<20),w=0;if(!WriteFile(h,d,k,&w,0)||!w)return false;d+=w;m-=w;}if(FlushFileBuffers(h))return true;DWORD e=GetLastError();return e==ERROR_INVALID_FUNCTION||e==ERROR_NOT_SUPPORTED||e==ERROR_INVALID_PARAMETER;} // some network drives can not flush: all of it was taken
/// Writes a drawing back to a file elsewhere. A new file takes the place of the old one; where that is not allowed (a shared folder in which files may be changed but not made, a cloud program or a preview that holds the file), it is written into the file itself, as on the iPad.
API int32_t ds_put(const uint8_t*p,size_t n,const uint8_t*d,size_t m){std::wstring to=wide(p,n);if(!m||(!home.empty()&&!to.compare(0,home.size()+1,home+L"/")))return -1;std::wstring t=to+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
 HANDLE h=CreateFileW(t.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(h!=INVALID_HANDLE_VALUE){bool ok=pour(h,d,m);CloseHandle(h);if(!ok){DeleteFileW(t.c_str());return 0;} /* a full disk: the old file stays whole */
  for(int i=0;i<5;i++){if(i)Sleep(60);if(MoveFileExW(t.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 1;}DeleteFileW(t.c_str());}
 h=CreateFileW(to.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(h==INVALID_HANDLE_VALUE)return 0;LARGE_INTEGER had={},z,a={};z.QuadPart=(LONGLONG)m;
 // Room for all of it first, so that a full disk is known before anything is written over.
 bool ok=GetFileSizeEx(h,&had)&&(z.QuadPart<=had.QuadPart||(SetFilePointerEx(h,z,0,FILE_BEGIN)&&SetEndOfFile(h)));if(!ok){SetFilePointerEx(h,had,0,FILE_BEGIN);SetEndOfFile(h);CloseHandle(h);return 0;}
 ok=SetFilePointerEx(h,a,0,FILE_BEGIN)&&pour(h,d,m)&&SetEndOfFile(h);CloseHandle(h);if(!ok)logf("save: writing into the file failed, %lu",GetLastError());return ok?1:0;}
// host_win.cpp still has the plain answer (-1) on a line that the Android host shares; here it only gets another name, and nobody calls it.
#define ds_put ds_put_plain
