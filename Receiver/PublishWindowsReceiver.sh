#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$SCRIPT_DIR/XboxForwarderReceiver"
OUTPUT_DIR="$SCRIPT_DIR/../dist/windows-receiver"

dotnet publish "$PROJECT_DIR/XboxForwarderReceiver.csproj" \
  -c Release \
  -r win-x64 \
  --self-contained true \
  -p:PublishSingleFile=true \
  -p:IncludeNativeLibrariesForSelfExtract=true \
  -p:DebugType=None \
  -p:DebugSymbols=false \
  -o "$OUTPUT_DIR"

echo
echo "Published Windows receiver:"
echo "  $OUTPUT_DIR/XboxForwarderReceiver.exe"
