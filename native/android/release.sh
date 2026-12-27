#!/bin/bash
# release.sh OUTDIR : the Android app as it goes out into the world: OUTDIR/Drawslop-<v>.apk (the same as OUTDIR/get/Drawslop.apk), OUTDIR/fdroid/repo (an F-Droid repository of our own) and OUTDIR/fdroid.txt (its address, for the page). Uploads nothing.
# Builds the last commit, from a copy.
#   SITE=https://..   the website; the repository is at SITE/fdroid/repo
#   For 64-bit ARM, which is nearly every tablet: Blood does not build for Android on x86_64.
#   ICON=picture.png  another icon (default: assets/icon-512.png)
#   SOURCE=https://.. where its source is, to be named in the repository
# The keys are never in the source. A file outside it, ~/.config/drawslop/android.sh (or the one DRAWSLOP_ANDROID names), says where they are:
#   KEYSTORE, KEYPASS              the key of the app and a file with its password; both have to be there already
#   FDROID_KEYSTORE, FDROID_PASS   the same for the repository; made at the first time
#   FDROID                         the Python venv with fdroidserver
#   LICENSED                       a folder of brush sets whose names may not be found in the app
# Keep a copy of the keys: without them nobody gets updates any more.
# Stops when anything private is found in it, see privacy.py, and then leaves nothing in OUTDIR.
set -euo pipefail; umask 022
[ -n "${1:-}" ] || { sed -n '2,17p' "$0"; exit 1; }
mkdir -p "$1"; OUT=$(cd "$1"; pwd); cd "$(dirname "$0")/../.."; HERE=$PWD
SITE=${SITE:-https://drawslop.pages.dev}; SITE=${SITE%/}; MOST=$((25*1024*1024))
[ -z "$(git status --porcelain -- src native assets package.blood)" ] || { echo "There are changes that are not committed: the number of this version would lie"; exit 1; }
export CODE=$(git rev-list --count HEAD) RELEASE=1 ABIS="${ABIS:-arm64-v8a}"; export VERSION=0.1.$CODE; unset BRUSHES
export ICON=${ICON:-assets/icon-512.png}
export ANDROID_HOME=${ANDROID_HOME:-$HOME/Library/Android/sdk} JAVA_HOME=${JAVA_HOME:-$(/usr/libexec/java_home)}; export PATH=$JAVA_HOME/bin:$PATH
BT=$(ls -d "$ANDROID_HOME"/build-tools/* | tail -1)
SET=${DRAWSLOP_ANDROID:-$HOME/.config/drawslop/android.sh}; [ ! -f "$SET" ] || . "$SET"
for v in KEYSTORE KEYPASS FDROID_KEYSTORE FDROID_PASS FDROID; do [ -n "${!v:-}" ] || { echo "$v is not said, see the top of this script"; exit 1; }; done; export LICENSED=${LICENSED:-}
[ -f "$KEYSTORE" ] && [ -f "$KEYPASS" ] || { echo "The key of the app is not there. A new one would make an app that can not update the old: stopping"; exit 1; }
# The copy keeps its own target folder, so that only what changed is compiled again.
COPY=$HERE/target/public; mkdir -p "$COPY"; find "$COPY" -mindepth 1 -maxdepth 1 ! -name target -exec rm -rf {} +; git archive HEAD | tar x -C "$COPY"
case $ICON in /*) ;; *) ICON=$HERE/$ICON;; esac
"$COPY/native/android/build.sh"
mkdir -p target/android/symbols; cp "$COPY"/target/android/symbols/*-"$VERSION"-* target/android/symbols/
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; N=Drawslop-$VERSION.apk; cp "$COPY/target/android/Drawslop.apk" "$T/$N"

# ---- what it is
I=$("$BT/aapt2" dump badging "$T/$N"); grep -q "package: name='app.drawslop' versionCode='$CODE' versionName='$VERSION'" <<< "$I" || { echo "wrong name or version"; exit 1; }
! grep -q application-debuggable <<< "$I" || { echo "it can be debugged"; exit 1; }
"$BT/apksigner" verify --print-certs "$T/$N" > "$T/certs"; [ "$(grep -c 'certificate DN: CN=Drawslop$' "$T/certs")" -ge 1 ] && [ "$(grep 'certificate DN:' "$T/certs" | grep -vc 'CN=Drawslop$')" = 0 ] || { echo "the certificate says something else than Drawslop"; exit 1; }
[ "$(stat -f %z "$T/$N")" -lt $MOST ] || { echo "larger than 25 MB"; exit 1; }
python3 native/android/privacy.py "$T/$N"

# ---- the repository for F-Droid
export FDROID_KEY_STORE_PASS FDROID_KEY_PASS; FK=$FDROID_KEYSTORE; FP=$FDROID_PASS
if [ ! -f "$FK" ]; then
  [ ! -f "$FP" ] || { echo "$FP is there without its key: look at that first"; exit 1; }
  (umask 077; openssl rand -hex 32 > "$FP"); FDROID_KEY_STORE_PASS=$(cat "$FP")
  (umask 077; keytool -genkeypair -keystore "$FK" -storetype PKCS12 -storepass:env FDROID_KEY_STORE_PASS -alias drawslop -keyalg RSA -keysize 4096 -sigalg SHA256withRSA -validity 20000 -dname CN=Drawslop > /dev/null 2>&1)
  chmod 600 "$FK" "$FP"; echo "made a key for the repository: keep a copy of $FK and $FP"
fi
FDROID_KEY_STORE_PASS=$(cat "$FP"); FDROID_KEY_PASS=$FDROID_KEY_STORE_PASS
W=$T/w; mkdir -p "$W/repo" "$W/metadata"; cp "$T/$N" "$W/repo/"; { [ -z "${SOURCE:-}" ] || echo "SourceCode: $SOURCE"; cat native/android/fdroid/app.drawslop.yml; } > "$W/metadata/app.drawslop.yml"; cp "$ICON" "$W/icon.png"
(umask 077; cat > "$W/config.yml" <<Y
repo_url: $SITE/fdroid/repo
repo_name: Drawslop
repo_description: Drawslop for Android tablets.
repo_icon: icon.png
archive_older: 0
sdk_path: $ANDROID_HOME
keystore: $FK
repo_keyalias: drawslop
keydname: CN=Drawslop
keystorepass: {env: FDROID_KEY_STORE_PASS}
keypass: {env: FDROID_KEY_PASS}
Y
)
(cd "$W"; PATH=$FDROID/bin:$BT:$PATH fdroid update --nosign > "$T/fdroid.log" 2>&1 && PATH=$FDROID/bin:$BT:$PATH fdroid signindex >> "$T/fdroid.log" 2>&1) || { grep -E "ERROR|CRITICAL|Error" "$T/fdroid.log" | tail -5; echo "fdroidserver failed"; exit 1; }
# It notes how it was started, folders of this computer included. That is for nobody.
rm -rf "$W/repo/status"
for f in index-v1.jar index-v2.json entry.jar "$N"; do [ -s "$W/repo/$f" ] || { echo "the repository lacks $f"; exit 1; }; done
# index-v1 is for old versions of Android and F-Droid and is signed the old way (SHA-1) by fdroidserver, which Java by itself does not accept any more; entry.jar is the one of today.
echo 'jdk.jar.disabledAlgorithms=MD2' > "$T/old"
signed(){ local V; V=$(jarsigner "${@:2}" -verify "$W/repo/$1" 2>&1 || true); grep -q "jar verified" <<< "$V" || { echo "$1 is not signed: $V" | head -5; exit 1; }; }
signed index-v1.jar -J-Djava.security.properties="$T/old"; signed entry.jar
MARK=$(keytool -list -v -keystore "$FK" -storepass:env FDROID_KEY_STORE_PASS 2>/dev/null | sed -n 's/.*SHA256: //p' | head -1 | tr -d ':')
python3 - "$W/repo" "$N" "$CODE" <<'P'
import hashlib, json, os, sys, zipfile
r, n, code = sys.argv[1:]; sha = lambda p: hashlib.sha256(open(p, 'rb').read()).hexdigest()
e = json.loads(zipfile.ZipFile(r + '/entry.jar').read('entry.json')); i = json.load(open(r + '/index-v2.json'))
assert e['index']['sha256'] == sha(r + '/index-v2.json'), 'entry and index do not belong together'
a = i['packages']['app.drawslop']; v = list(a['versions'].values()); assert len(v) == 1 and v[0]['manifest']['versionCode'] == int(code) and v[0]['file']['sha256'] == sha(r + '/' + n), 'the index names another app'
assert not [k for k in a['metadata'] if k.startswith('author') or k in ('webSite', 'issueTracker')], 'a person or website is named'
big = [f for d, _, fs in os.walk(r) for f in fs if os.path.getsize(os.path.join(d, f)) >= 25 * 1024 * 1024]; assert not big, 'larger than 25 MB'
P
python3 native/android/privacy.py "$W/repo"

rm -rf "$OUT/fdroid"; mkdir -p "$OUT/fdroid"; cp -R "$W/repo" "$OUT/fdroid/repo"; cp "$T/$N" "$OUT/$N"; mkdir -p "$OUT/get"; cp "$T/$N" "$OUT/get/Drawslop.apk"
echo "$SITE/fdroid/repo?fingerprint=$MARK" > "$OUT/fdroid.txt"
echo "ready: $OUT/$N, $(( $(stat -f %z "$OUT/$N") / 1024 )) KB, $ABIS; repository: $(cat "$OUT/fdroid.txt")"
