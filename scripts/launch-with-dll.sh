#!/bin/bash

# ro-ui launcher script
# Starts Ragexe with ro-ui.dll loaded via WINEDLLOVERRIDES

set -e

# Get script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# DLL path
DLL_PATH="$PROJECT_DIR/build/ro-ui.dll"

# Check if DLL exists
if [ ! -f "$DLL_PATH" ]; then
    echo "ERROR: DLL not found at $DLL_PATH"
    echo "Run 'make build-dll' first"
    exit 1
fi

# Check if Ragexe.exe exists
RAGEXE_PATH="${RAGEXE_PATH:-$PROJECT_DIR/Ragexe.exe}"
if [ ! -f "$RAGEXE_PATH" ]; then
    echo "ERROR: Ragexe.exe not found at $RAGEXE_PATH"
    echo "Set RAGEXE_PATH environment variable or place Ragexe.exe in project root"
    exit 1
fi

echo "====================================="
echo "  ro-ui Launcher"
echo "====================================="
echo ""
echo "[INFO] DLL: $DLL_PATH"
echo "[INFO] Ragexe: $RAGEXE_PATH"
echo ""

# Copy DLL to Ragexe directory (Wine needs it in PATH)
RAGEXE_DIR="$(dirname "$RAGEXE_PATH")"
cp "$DLL_PATH" "$RAGEXE_DIR/"
echo "[INFO] Copied DLL to $RAGEXE_DIR"

# Set Wine DLL overrides to load our DLL
# n = native (load from disk), b = builtin fallback
export WINEDLLOVERRIDES="ro-ui=n,b"

# Enable Wine debug output for DLL loading (optional)
# export WINEDEBUG="+loaddll"

echo "[INFO] Starting Ragexe with ro-ui.dll..."
echo ""

# Launch via Wine
cd "$RAGEXE_DIR"
wine Ragexe.exe "$@"
