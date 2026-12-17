#!/bin/bash
# Local Development package, one character per private test profile.
set -euo pipefail
cd "$(dirname "$0")/../.."
app="${PRISTON_APP:-$PWD/Builds/Mac/Priston.app}"
bundle=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$app/Contents/Info.plist")
container="$HOME/Library/Containers/$bundle/Data"
if [[ ! -d "$container" ]]; then
    echo "Launch Priston once to create the Mac app container." >&2
    exit 1
fi
root="$container/PristonGuildV1"
umask 077
mkdir -p "$root"
port="${GUILD_PORT:-18391}"
case "${1:-}" in
  server)
    python3 -B Scripts/Economy/server.py "$root" --enroll Aster Birch Cedar
    exec python3 -B Scripts/Economy/server.py "$root" --port "$port" ;;
  audit)
    exec python3 -B Scripts/Economy/server.py "$root" --audit ;;
  Aster|Birch|Cedar)
    name="$1"
    [[ -s "$root/$name.key" ]] || { echo "Start the local server first." >&2; exit 1; }
    mkdir -p "$root/$name/Saved"
    exec "$app/Contents/MacOS/Priston" -windowed -ResX=1280 -ResY=720 -QuickPlay -ClimateSeed=17 \
      "-UserDir=$root/$name" "-GuildProfile=$root/$name.key" "-GuildPort=$port" ;;
  *) echo "Use server, Aster, Birch, Cedar or audit" >&2; exit 2 ;;
esac
