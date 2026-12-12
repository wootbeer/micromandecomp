#!/bin/sh
# notes.sh VERSION: the release notes, from that version's section of CHANGELOG.md
set -eu
notes=$(awk -v v="$1" '
    /^## / { if (found) exit; if ($2 == v) { found = 1; next } }
    found { print }
' "$(dirname "$0")/../../CHANGELOG.md" | sed -e '/./,$!d')
if [ -z "$notes" ]; then
    echo "no section for $1 in CHANGELOG.md" >&2
    exit 1
fi
printf '%s\n\n' "$notes"
cat <<'END'
### Downloads
- Windows: `windows-x64.zip`
- Linux and Steam Deck: `linux-x64.tar.gz`
- Android: `android.apk` (or add this repo to Obtainium)

You need your own MicroMan 1.5a game files, see START-HERE.txt or the README.
END
