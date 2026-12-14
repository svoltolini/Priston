#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
BATCH="$UE/Build/BatchFiles"
PROJECT="$PWD/Priston.uproject"
EDITOR="$UE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
case "${1:-}" in
  build) "$BATCH/Mac/Build.sh" PristonEditor Mac Development -Project="$PROJECT" -Architecture=arm64 -WaitMutex ;;
  editor) shift; exec "$EDITOR" "$PROJECT" -ModelContextProtocolStartServer "$@" ;;
  generate) exec "$EDITOR" "$PROJECT" -ExecutePythonScript="$PWD/Scripts/build_market.py" -unattended -nosplash -NoSound ;;
  package) "$BATCH/RunUAT.sh" BuildCookRun -project="$PROJECT" -nop4 -platform=Mac -gamearchitecture=arm64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="$PWD/Builds" -unattended -utf8output ;;
  *) echo "Usage: $0 {build|editor|generate|package}" >&2; exit 2 ;;
esac
