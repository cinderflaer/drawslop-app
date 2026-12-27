#!/bin/bash
# release.sh OUTDIR : Drawslop-Setup-<version>.exe for others. Changes nothing on anybody's Drawslop and uploads nothing.
# Builds the last commit, from a copy. "release.sh prepare" does only what this Mac can do of it, TURN is put in front of the heavy commands. WIN=user@host links; PRIVATE names folders whose contents must not be in it (brush sets, drawings).
# NAME=Drawslop-test EXT=.sloptest makes one for trying it out beside the real one. LINKED=folder takes the programs linked there before.
set -euo pipefail
export LC_ALL=C; cd "$(dirname "$0")/../.."; D=$PWD; TURN=${TURN:-}; export PATH="$HOME/.blood/bin:$PATH"
C=$D/target/public; HEAD=$(git rev-parse HEAD:src HEAD:tools/cc.sh | tr -d "\n"); fail(){ echo "STOPPED: $*" >&2; exit 1; }
prepare(){ [ "$(cat "$C/COMMIT" 2>/dev/null)" = "$HEAD" ] && return; [ -z "$(git status --porcelain -- src native tools)" ] || fail "there are changes that are in no commit"
 rm -rf "$C"; mkdir -p "$C/obj"; git archive HEAD | tar xf - -C "$C"; cd "$C"; $TURN blood build drawslop.main --emit-ir --target x86_64-pc-windows-msvc -o ir > ir.log 2>&1 || { tail -20 ir.log; fail "not built"; }
 (cd ir; $TURN ${TURN:+cpu} sh -c 'ls *.ll | xargs -P 3 -n1 nice sh ../tools/cc.sh ../obj'); [ "$(ls obj | wc -l)" -eq "$(ls ir/*.ll | wc -l)" ] || fail "objects are missing"; rm -rf ir; echo "$HEAD" > COMMIT; cd "$D"; }
if [ "${1:-}" = prepare ]; then prepare; echo "ready to link: $(ls "$C/obj" | wc -l) objects"; exit 0; fi
O=$(mkdir -p "${1:?release.sh OUTDIR}"; cd "$1"; pwd)
NAME=${NAME:-Drawslop}; EXT=${EXT:-.slop}; N=${N:-$(git rev-list --count HEAD)}; V=0.1.$N; T=$D/target/release; I=$D/native/win/installer
rm -rf "$T"; mkdir -p "$T/pack/native" "$T/files"
ICO=$D/assets/app.ico; [ -f "$ICO" ] || ICO=$D/native/app.ico
if [ -n "${LINKED:-}" ]; then cp "$LINKED/$NAME.exe" "$T/files/"; else
 : "${WIN:?set WIN=user@windows-host}"; prepare
 git archive HEAD native/host.h native/host_win.cpp native/win native/shaders.hlsl.h | tar xf - -C "$T/pack"; rm -rf "$T/pack/native/win/installer" "$T/pack/native/win/release.sh"
 cp "$D/tools/env.bat" "$I/release.bat" "$ICO" "$T/pack/"; sed "s/@N@/$N/g" "$I/drawslop.rc" > "$T/pack/app.rc"; [ -f "$T/pack/app.ico" ] || fail "no icon"
 COPYFILE_DISABLE=1 tar --no-xattrs -czf "$T/pack.tgz" -C "$C" obj -C "$T/pack" .
 R=drawslop/release; S="-o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=5"; H=$(shasum -a 256 "$T/pack.tgz" | cut -c1-64)
 ssh $S "$WIN" "if (Test-Path $R) { Remove-Item -Recurse -Force $R }; mkdir $R | out-null"; printf 'put %s %s/pack.tgz\n' "$T/pack.tgz" $R | sftp -q $S -b - "$WIN" >/dev/null
 ssh $S "$WIN" "cd $R; if ((Get-FileHash pack.tgz).Hash -ne '$H') { 'NOT WHOLE'; exit 1 }; tar xzf pack.tgz; cmd /c release.bat $NAME" > "$T/link.log" 2>&1 || true
 grep -q '^LINKED' "$T/link.log" || { sed -E 's/[0-9]+(\.[0-9]+){3}/<ip>/g' "$T/link.log" | tail -15; fail "not linked"; }
 printf 'get %s/%s.exe %s/files/\n' $R "$NAME" "$T" | sftp -q $S -b - "$WIN" >/dev/null; ssh $S "$WIN" "Remove-Item -Recurse -Force $R"; fi
python3 "$I/check.py" "$T/files" ${PRIVATE:-}
LC_ALL=en_US.UTF-8 makensis -V2 -DNAME="$NAME" -DVERSION="$V" -DEXT="$EXT" -DFILES="$T/files" -DICON="$ICO" -DOUT="$T/$NAME-Setup-$V.exe" "$I/setup.nsi"
# (makensis falls over when the language is C.)
# The installer is packed tight: looked at once more from the outside and with everything taken out of it.
mkdir -p "$T/out"; 7zz x -y -o"$T/out" "$T/$NAME-Setup-$V.exe" >/dev/null; cmp "$T/out/$NAME.exe" "$T/files/$NAME.exe"; cp "$T/$NAME-Setup-$V.exe" "$T/out/"
python3 "$I/check.py" "$T/out" ${PRIVATE:-}
B=$(stat -f %z "$T/$NAME-Setup-$V.exe"); [ "$B" -lt 25000000 ] || fail "$B bytes: more than 25 MB"
mv "$T/$NAME-Setup-$V.exe" "$O/"; echo "$O/$NAME-Setup-$V.exe, $B bytes"; shasum -a 256 "$O/$NAME-Setup-$V.exe" | cut -c1-64
