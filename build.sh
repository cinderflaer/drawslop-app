#!/bin/sh
# Builds Drawslop.exe: Blood -> LLVM IR here, objects with clang here, host + link with MSVC on the Windows machine.
# Usage: WIN=user@host ./build.sh   (OUT=Drawslop-test builds a second copy with its own data folder)
set -e
cd "$(dirname "$0")"
WIN=${WIN:?set WIN=user@windows-host}
rm -rf target/ir target/obj && mkdir -p target/obj
blood build drawslop.main --emit-ir --target x86_64-pc-windows-msvc -o target/ir
(cd target/ir && ls *.ll | xargs -P 8 -n1 sh ../../tools/cc.sh ../obj)
COPYFILE_DISABLE=1 tar --no-xattrs -czf target/win.tgz -C target obj -C .. native/host.h native/host_win.cpp native/win native/shaders.hlsl.h native/app.ico native/app.rc examples/vine.svg -C tools env.bat link.bat
scp -q target/win.tgz "$WIN:drawslop/win.tgz"
ssh -o BatchMode=yes "$WIN" 'cd drawslop; if (Test-Path obj) { Remove-Item -Recurse obj }; tar xzf win.tgz; cmd /c link.bat '"${OUT:-Drawslop}"
