#!/bin/bash

# ro-ui Universal Launcher
# Works on both Wine/Proton (Linux) and Windows (via WSL/Git Bash)

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

echo "====================================="
echo "  ro-ui Launcher"
echo "====================================="
echo ""

# Detect platform
if [[ "$OSTYPE" == "msys" ]] || [[ "$OSTYPE" == "win32" ]]; then
    PLATFORM="windows"
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    PLATFORM="linux"
else
    echo "ERROR: Unsupported platform: $OSTYPE"
    exit 1
fi

echo "[INFO] Platform: $PLATFORM"

# Check if DLL exists
DLL_PATH="$PROJECT_DIR/build/ro-ui.dll"
if [ ! -f "$DLL_PATH" ]; then
    echo "ERROR: DLL not found at $DLL_PATH"
    echo "Run 'make build-dll' first"
    exit 1
fi

echo "[INFO] DLL: $DLL_PATH"

# Platform-specific launching
if [ "$PLATFORM" = "windows" ]; then
    echo "[INFO] Using Windows native injection"
    echo ""

    # On Windows, use the injector
    INJECTOR="$PROJECT_DIR/build/injector.exe"
    if [ ! -f "$INJECTOR" ]; then
        echo "ERROR: Injector not found. Run 'make build-injector' on Windows"
        exit 1
    fi

    # Wait for Ragexe.exe to start
    echo "Waiting for Ragexe.exe to start..."
    while ! tasklist //FI "IMAGENAME eq Ragexe.exe" 2>NUL | grep -q "Ragexe.exe"; do
        sleep 1
    done

    echo "Found Ragexe.exe, injecting DLL..."
    "$INJECTOR"

elif [ "$PLATFORM" = "linux" ]; then
    echo "[INFO] Using Wine/Proton WINEDLLOVERRIDES method"
    echo ""

    # Find Ragexe directory (check common locations)
    if [ -n "$RAGEXE_PATH" ]; then
        RAGEXE_DIR="$(dirname "$RAGEXE_PATH")"
    elif [ -f "$PROJECT_DIR/Ragexe.exe" ]; then
        RAGEXE_DIR="$PROJECT_DIR"
    elif [ -f "$HOME/RO/Ragnarok/Ragexe.exe" ]; then
        RAGEXE_DIR="$HOME/RO/Ragnarok"
    else
        echo "ERROR: Cannot find Ragexe.exe"
        echo "Set RAGEXE_PATH environment variable or place Ragexe.exe in:"
        echo "  - $PROJECT_DIR"
        echo "  - $HOME/RO/Ragnarok"
        exit 1
    fi

    RAGEXE_PATH="$RAGEXE_DIR/Ragexe.exe"
    echo "[INFO] Ragexe: $RAGEXE_PATH"

    # Copy DLL to Ragexe directory
    cp "$DLL_PATH" "$RAGEXE_DIR/ro-ui.dll"
    echo "[INFO] Copied DLL to $RAGEXE_DIR"

    # Set Wine DLL override
    export WINEDLLOVERRIDES="ro-ui=n,b"

    # Check if running via Steam/Proton
    if [ -n "$STEAM_COMPAT_CLIENT_INSTALL_PATH" ] || command -v proton &> /dev/null; then
        echo "[INFO] Detected Steam/Proton environment"
        echo ""
        echo "IMPORTANT: To use ro-ui with Steam/Proton, you need to:"
        echo "1. Copy ro-ui.dll to your Ragnarok directory"
        echo "2. Set launch options in Steam to:"
        echo "   WINEDLLOVERRIDES=\"ro-ui=n,b\" %command%"
        echo ""
        echo "The DLL has been copied to: $RAGEXE_DIR/ro-ui.dll"
        echo ""
        read -p "Press Enter to continue..."
    else
        # Launch via Wine directly
        echo "[INFO] Launching via Wine..."
        echo ""
        cd "$RAGEXE_DIR"
        wine Ragexe.exe "$@"
    fi
fi
