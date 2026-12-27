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
link.exe /nologo /OUT:%OUT%.exe host_win.obj app.res obj\*.obj /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup /NODEFAULTLIB:libcmt /STACK:16777216 /OPT:REF kernel32.lib synchronization.lib bcrypt.lib ws2_32.lib legacy_stdio_definitions.lib msvcrt.lib ucrt.lib vcruntime.lib msvcprt.lib user32.lib gdi32.lib shell32.lib ole32.lib comdlg32.lib d3d11.lib dxgi.lib d3dcompiler.lib dwmapi.lib windowscodecs.lib uuid.lib oleaut32.lib dxguid.lib advapi32.lib || exit /b 1
echo LINKED
