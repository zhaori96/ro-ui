# Building ro-ui

## Prerequisites

Since we're developing on Linux but targeting Windows, we need cross-compilation tools.

### Install MinGW Cross-Compiler

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install gcc-mingw-w64-i686 gcc-mingw-w64-x86-64
```

**Arch Linux:**
```bash
sudo pacman -S mingw-w64-gcc
```

**Fedora:**
```bash
sudo dnf install mingw32-gcc mingw64-gcc
```

### Verify Installation

```bash
i686-w64-mingw32-gcc --version
```

Should output something like:
```
i686-w64-mingw32-gcc (GCC) 10.3.0
```

## Building

### Build Everything

```bash
make build
```

This will:
1. Cross-compile `ro-ui.dll` for Windows 32-bit
2. Cross-compile `injector.exe` for Windows 32-bit

### Build Individual Components

```bash
make build-dll       # Build only the DLL
make build-injector  # Build only the injector
```

## Testing

### Without Ragnarok Running

Test that injector fails gracefully:

```bash
# On Windows or Wine
./injector.exe
```

Expected output:
```
=====================================
  ro-ui Injector
=====================================

[INFO] Target process: Ragexe.exe
[INFO] DLL path: /path/to/ro-ui.dll

[1/4] Finding target process... FAILED
[ERROR] Process 'Ragexe.exe' not found
[INFO] Start Ragnarok Online first
```

### With Ragnarok Running

1. Start Ragnarok Online (Ragexe.exe)
2. Run injector:
```bash
./injector.exe
```

Expected output:
```
=====================================
  ro-ui Injector
=====================================

[INFO] Target process: Ragexe.exe
[INFO] DLL path: /path/to/ro-ui.dll

[1/4] Finding target process... OK (PID: 1234)
[2/4] Opening process... OK
[3/4] Allocating memory in target process... OK
[4/4] Creating remote thread... OK

[SUCCESS] DLL injected successfully!
[INFO] Check Ragnarok window for console output
```

3. In Ragnarok window, a console should appear:
```
=====================================
  ro-ui - Ragnarok Online UI Mod
=====================================

[ro-ui] DLL successfully injected
[ro-ui] Initializing subsystems...
[ro-ui] Initialization complete
[ro-ui] Waiting for game events...
```

## Troubleshooting

### "gcc-mingw not found"

Install MinGW cross-compiler (see Prerequisites above).

### "cannot execute binary file"

You're trying to run Windows executables on Linux. Use Wine:

```bash
wine injector.exe
```

Or test on actual Windows machine.

### DLL injection fails

Common causes:
- Ragexe.exe not running
- Running as different user (permission denied)
- Anti-virus blocking injection
- Incorrect DLL path (must be absolute)

## Development Workflow

```bash
# Edit code
vim cmd/dll/main.go

# Build
make build

# Test on Windows/Wine
wine injector.exe
```
