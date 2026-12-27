@echo off
rem release.bat NAME : links the program for others: nothing of Visual Studio has to be on their computer, and nothing about this one is in it.
cd /d %~dp0
call env.bat
cl /nologo /c /O2 /MT /EHsc /std:c++17 /W3 /DNDEBUG native\host_win.cpp /Fo:host_win.obj || exit /b 1
rc.exe /nologo /fo app.res app.rc || exit /b 1
rem The shaders are compiled by a copy with "-test" in its name: that one never opens the folder of the real program.
set RES=
call :linked Drawslop-test-bake || exit /b 1
del shaders.bin >nul 2>&1
mkdir bake >nul 2>&1
set DS_DATA=%~dp0bake
set DS_SHADERS=%~dp0shaders.bin
start "" /wait Drawslop-test-bake.exe
set DS_SHADERS=
set DS_DATA=
if not exist shaders.bin (echo NO SHADERS & exit /b 1)
echo SHADERS RCDATA "shaders.bin"> shaders.rc
rc.exe /nologo /fo shaders.res shaders.rc || exit /b 1
set RES=shaders.res
call :linked %1 || exit /b 1
echo LINKED
exit /b 0
:linked
link.exe /nologo /OUT:%1.exe /PDBALTPATH:none /INCREMENTAL:NO host_win.obj app.res %RES% obj\*.obj /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /NODEFAULTLIB:msvcrt /NODEFAULTLIB:ucrt /NODEFAULTLIB:vcruntime /STACK:16777216 /OPT:REF kernel32.lib synchronization.lib bcrypt.lib ws2_32.lib legacy_stdio_definitions.lib libcmt.lib libucrt.lib libvcruntime.lib libcpmt.lib user32.lib gdi32.lib shell32.lib ole32.lib comdlg32.lib d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib windowscodecs.lib uuid.lib oleaut32.lib dxguid.lib advapi32.lib
exit /b %ERRORLEVEL%
