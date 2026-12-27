#!/bin/sh
# Builds Drawslop for iPad: Blood -> LLVM IR -> libdrawslop.a, then Xcode compiles the Metal host, signs and installs.
# Usage: ./build.sh          unsigned build, to check that it compiles
#        ./build.sh ipa      also packs target/ios/Drawslop.ipa for sideloading; BRUSHES=folder adds brush sets for the first start
#        ./build.sh sim      app for the iPad Simulator of this Mac: target/ios-sim/dd/Build/Products/Release-iphonesimulator/Drawslop.app
#        ./build.sh install  sign with the Apple ID in Xcode and install on the iPad plugged into this Mac
set -e
cd "$(dirname "$0")/../.."
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
BLOOD=${BLOOD:-$(command -v blood || ls -d "$HOME"/.blood/toolchains/*/blood | tail -1)}
BIN=$DEVELOPER_DIR/Toolchains/XcodeDefault.xctoolchain/usr/bin
export BLOOD_IOS_SDK=$DEVELOPER_DIR/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS.sdk
O=target/ios TRIPLE=aarch64-apple-ios
if [ "$1" = sim ]; then O=target/ios-sim TRIPLE=aarch64-apple-ios-simulator BLOOD_IOS_SDK=$DEVELOPER_DIR/Platforms/iPhoneSimulator.platform/Developer/SDKs/iPhoneSimulator.sdk; fi
rm -rf $O/ir $O/obj $O/libdrawslop.a && mkdir -p $O/obj
"$BLOOD" build drawslop.main --emit-ir --target $TRIPLE -o $O/ir
# UIKit owns main(); the app runs on its own thread as blood_main.
sed -i '' 's/@main(/@blood_main(/' $O/ir/*-entry.ll
FLAGS=$(sed -n 's/^cflags: //p' $O/ir/MANIFEST.txt)
# The oldest iPad that runs iPadOS 17 has an A10, so the code may be written for that. TUNE= turns it off; TUNE="-mcpu=apple-a10 -flto=thin" adds
# whole-program optimisation: a smaller app, but not a faster one (measured on the Mac: under 1% fewer instructions).
if [ "$TRIPLE" = aarch64-apple-ios ]; then FLAGS="$FLAGS ${TUNE--mcpu=apple-a10}"; fi; export FLAGS BIN O
ls $O/ir | grep '\.ll$' | xargs -P ${JOBS:-8} -n1 sh -c '"$BIN/clang" -c $FLAGS "$O/ir/$0" -o "$O/obj/$0.o"'
"$BIN/libtool" -static -o $O/libdrawslop.a $O/obj/*.o
XB="$DEVELOPER_DIR/usr/bin/xcodebuild -project native/ios/Drawslop.xcodeproj -scheme Drawslop -configuration Release -derivedDataPath $O/dd -quiet"
if [ "$1" = sim ]; then $XB -destination 'generic/platform=iOS Simulator' -sdk iphonesimulator CODE_SIGN_IDENTITY=- build; echo "built $O/dd/Build/Products/Release-iphonesimulator/Drawslop.app"; exit; fi
if [ "$1" != install ]; then $XB -destination generic/platform=iOS CODE_SIGNING_ALLOWED=NO build; echo "built (unsigned)"
  if [ "$1" = ipa ]; then P=$O/Payload/Drawslop.app; rm -rf $O/Payload $O/Drawslop.ipa; mkdir -p $O/Payload; cp -R $O/dd/Build/Products/Release-iphoneos/Drawslop.app $O/Payload/
    # Notes for a debugger name the folders of this computer: not in what goes out.
    "$BIN/strip" -S $P/Drawslop
    if [ -n "$BRUSHES" ]; then mkdir -p $P/Brushes; cp "$BRUSHES"/*.slopbrush $P/Brushes/; if [ -d "$BRUSHES/pics" ]; then cp -R "$BRUSHES/pics" $P/Brushes/; fi; fi; (cd $O && zip -qry Drawslop.ipa Payload); echo "packed $O/Drawslop.ipa"; fi
  exit; fi
TEAM=${TEAM:-$(defaults read com.apple.dt.Xcode IDEProvisioningTeamByIdentifier 2>/dev/null | sed -n 's/.*teamID = "*\([A-Z0-9]*\).*/\1/p' | head -1)}
[ -n "$TEAM" ] || { echo "No Apple ID in Xcode yet (Xcode, Settings, Accounts)"; exit 1; }
ID=$("$DEVELOPER_DIR/usr/bin/xcodebuild" -project native/ios/Drawslop.xcodeproj -scheme Drawslop -showdestinations 2>/dev/null | sed -n 's/.*platform:iOS,.* id:\([0-9a-fA-F-]*\), name:.*/\1/p' | head -1)
[ -n "$ID" ] || { echo "No iPad found on this Mac"; exit 1; }
$XB -destination "id=$ID" -allowProvisioningUpdates -allowProvisioningDeviceRegistration DEVELOPMENT_TEAM="$TEAM" build
xcrun devicectl device install app --device "$ID" $O/dd/Build/Products/Release-iphoneos/Drawslop.app
xcrun devicectl device process launch --device "$ID" app.drawslop.ipad || echo "Installed. First time: trust the developer on the iPad (Settings, General, VPN & Device Management)."
