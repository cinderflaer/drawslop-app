@echo off
cd /d %~dp0
call env.bat
cl /nologo /c /O2 /MD /EHsc /std:c++17 /W3 native\host_win.cpp /Fo:host_win.obj || exit /b 1
rc.exe /nologo /fo app.res native\app.rc || exit /b 1
rem A running copy keeps working: Windows lets it be renamed, and the next start picks up the new build.
del Drawslop-old*.exe >nul 2>&1
set OUT=%1
if "%OUT%"=="" set OUT=Drawslop
if exist %OUT%.exe ren %OUT%.exe Drawslop-old%RANDOM%.exe
set RES=
call :linked || exit /b 1
rem The shaders are compiled now, by the program itself, and put into it: compiling them at every start took 12 s.
del shaders.bin >nul 2>&1
set DS_SHADERS=%~dp0shaders.bin
start "" /wait %OUT%.exe
set DS_SHADERS=
if exist shaders.bin (
 echo SHADERS RCDATA "shaders.bin"> shaders.rc
 rc.exe /nologo /fo shaders.res shaders.rc || exit /b 1
 set RES=shaders.res
 call :linked || exit /b 1
) else echo NO SHADERS PUT IN, they are compiled at the first start
echo LINKED
exit /b 0
:linked
link.exe /nologo /MAP:%OUT%.map /OUT:%OUT%.exe host_win.obj app.res %RES% obj\*.obj /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /NODEFAULTLIB:libcmt /STACK:16777216 /OPT:REF kernel32.lib synchronization.lib bcrypt.lib ws2_32.lib legacy_stdio_definitions.lib msvcrt.lib ucrt.lib vcruntime.lib msvcprt.lib user32.lib gdi32.lib shell32.lib ole32.lib comdlg32.lib d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib windowscodecs.lib uuid.lib oleaut32.lib dxguid.lib advapi32.lib
exit /b %ERRORLEVEL%
