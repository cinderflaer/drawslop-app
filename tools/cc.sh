#!/bin/sh
# cc.sh OUTDIR FILE.ll: one Blood IR module to a Windows object.
exec clang -c $(sed -n 's/^cflags: //p' MANIFEST.txt) "$2" -o "$1/$(basename "$2").obj"
