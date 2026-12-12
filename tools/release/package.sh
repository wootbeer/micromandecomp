#!/bin/sh
# package.sh VERSION ARTIFACTS DIST: the release's downloads, from the build workflow's artifacts
#   MicroMan-VERSION-windows-x64.zip, MicroMan-VERSION-linux-x64.tar.gz (the Steam Deck too),
#   MicroMan-VERSION-android.apk
set -eu
V=$1
A=$2
D=$3
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$D"
D=$(cd "$D" && pwd)

# one desktop download: the program, README, licenses, START-HERE.txt and an empty gamefiles folder
stage() {   # stage NAME ARTIFACT PROGRAM_PATH PROGRAM_NAME
    s=$(mktemp -d)/$1
    mkdir -p "$s/gamefiles"
    cp "$A/$2/$3" "$s/"
    cp -R "$A/$2/README.md" "$A/$2/licenses" "$s/"
    sed -e "s|@VERSION@|$V|" -e "s|@PROGRAM@|$4|" "$HERE/START-HERE.txt" > "$s/START-HERE.txt"
    cp "$HERE/gamefiles-README.txt" "$s/gamefiles/README.txt"
    echo "$s"
}

w=$(stage "MicroMan-$V-windows-x64" microman-windows-x64 build/Release/microman.exe microman.exe)
(cd "$(dirname "$w")" && zip -qr "$D/MicroMan-$V-windows-x64.zip" "$(basename "$w")")

l=$(stage "MicroMan-$V-linux-x64" microman-linux-x64 build/microman "./microman (on the Steam Deck: add it to Steam as a non-Steam game)")
chmod +x "$l/microman"      # artifacts lose the executable bit
tar -C "$(dirname "$l")" -czf "$D/MicroMan-$V-linux-x64.tar.gz" "$(basename "$l")"

cp "$A/microman-android/app-release.apk" "$D/MicroMan-$V-android.apk"
ls -l "$D"
