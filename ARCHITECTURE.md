# Architecture - ro-ui

## Overview

**ro-ui** is a DLL injection framework for Ragnarok Online that enables custom UI creation and modification through Lua scripting, without modifying the game executable.

## High-Level Architecture

```
┌───────────────────────────────────────────────────────────────┐
│                      Ragexe.exe (Game Process)                 │
│                                                                 │
│  ┌──────────────────────────────────────────────────────────┐ │
│  │              ro-ui.dll (Injected DLL)                     │ │
│  │                                                            │ │
│  │  ┌────────────────────────────────────────────────────┐  │ │
│  │  │  Core Engine (Go)                                  │  │ │
│  │  │  - Memory manipulation                             │  │ │
│  │  │  - Function hooking                                │  │ │
│  │  │  - Network packet interception                     │  │ │
│  │  │  - File system access                              │  │ │
│  │  └────────────────┬───────────────────────────────────┘  │ │
│  │                   │                                       │ │
│  │                   ▼                                       │ │
│  │  ┌────────────────────────────────────────────────────┐  │ │
│  │  │  Lua Scripting Engine                              │  │ │
│  │  │  - Execute user scripts                            │  │ │
│  │  │  - Expose Go APIs to Lua                           │  │ │
│  │  │  - Hot reload support                              │  │ │
│  │  └────────────────────────────────────────────────────┘  │ │
│  └──────────────────────────────────────────────────────────┘ │
└───────────────────────────────────────────────────────────────┘
         ▲                    ▲                    ▲
         │                    │                    │
    ┌────┴────┐      ┌────────┴────────┐    ┌─────┴──────┐
    │ Scripts │      │  Client Files   │    │   Server   │
    │ (*.lua) │      │  (GRF, data)    │    │  (Network) │
    └─────────┘      └─────────────────┘    └────────────┘
```

## Directory Structure

```
ro-ui/
├── cmd/                    # Executable programs
│   └── injector/          # DLL injector executable
│       └── main.go
│
├── pkg/                    # Reusable packages
│   ├── hook/              # Function hooking system
│   │   ├── inline.go      # Inline hook implementation
│   │   └── manager.go     # Hook lifecycle management
│   │
│   ├── memory/            # Memory manipulation
│   │   ├── allocator.go   # Memory allocation in target process
│   │   ├── reader.go      # Safe memory reading
│   │   └── writer.go      # Safe memory writing
│   │
│   ├── ui/                # UI structures and manipulation
│   │   ├── structures.go  # Button/Window structures from Ragexe
│   │   ├── factory.go     # Create custom UI elements
│   │   └── modifier.go    # Modify existing UI elements
│   │
│   ├── network/           # Network packet handling
│   │   ├── hook.go        # Hook send/recv functions
│   │   └── packet.go      # Packet structures and builders
│   │
│   ├── client/            # Game client file access
│   │   ├── files.go       # Read data files
│   │   └── grf.go         # GRF archive reader
│   │
│   ├── scripting/         # Lua scripting engine
│   │   ├── bridge.go      # Lua <-> Go bridge
│   │   ├── api.go         # Exposed Lua APIs
│   │   └── loader.go      # Script loading and management
│   │
│   ├── config/            # Configuration management
│   │   └── loader.go      # Load JSON configs
│   │
│   └── debug/             # Debugging utilities
│       └── logger.go      # Logging system
│
├── dll/                   # DLL entry point
│   └── main.go           # DLL lifecycle (attach/detach)
│
├── scripts/              # User Lua scripts
│   └── example.lua       # Example script
│
├── configs/              # Configuration files
│   └── config.json       # Main configuration
│
├── go.mod                # Go module definition
├── Makefile             # Build automation
└── ARCHITECTURE.md      # This file
```

## Component Details

### 1. DLL Entry Point (`dll/`)

**Purpose**: DLL lifecycle management and initialization.

**Key Responsibilities**:
- Attach to Ragexe.exe process
- Initialize all subsystems
- Load user scripts
- Clean up on detach

**Flow**:
```
DLL_PROCESS_ATTACH → Initialize subsystems → Load scripts → Install hooks
DLL_PROCESS_DETACH → Uninstall hooks → Cleanup resources
```

---

### 2. Hook System (`pkg/hook/`)

**Purpose**: Intercept and modify game functions.

**Mechanism**: Inline hooking (JMP injection)
- Save original function bytes
- Write JMP to our handler
- Execute custom logic
- Call original function (trampoline)

**Usage Example**:
```go
hook := &Hook{
    TargetAddress: gameModuleBase + 0x12345,
    HookFunction:  ourCustomHandler,
}
hook.Install()
```

---

### 3. Memory System (`pkg/memory/`)

**Purpose**: Safe read/write to game process memory.

**Components**:
- **Reader**: Read memory with validation
- **Writer**: Write memory with protection changes
- **Allocator**: Allocate memory in target process

**Safety Features**:
- Memory protection handling (VirtualProtect)
- Boundary checks
- Error handling

---

### 4. UI System (`pkg/ui/`)

**Purpose**: Create and modify UI elements.

**Key Structures** (from Ragexe analysis):
```go
type UIButton struct {
    VTable  uintptr
    X       int32    // Offset 0x14
    Y       int32    // Offset 0x18
    Width   int32    // Offset 0x1C
    Height  int32    // Offset 0x20
    // ... more fields
}
```

**Operations**:
- Create new windows/buttons
- Modify position, size, textures
- Hook click handlers

---

### 5. Network System (`pkg/network/`)

**Purpose**: Intercept and send network packets.

**Hook Points** (from Ragexe):
- Send function: Hook outgoing packets
- Receive function: Hook incoming packets

**Capabilities**:
- Inspect packet contents
- Modify packets before send/recv
- Block packets
- Send custom packets

---

### 6. Client Files (`pkg/client/`)

**Purpose**: Read game data files.

**Supported Formats**:
- **GRF**: Ragnarok archive format (sprites, textures)
- **Lua**: Data tables (iteminfo.lua, etc.)
- **Text files**: Configuration, tables

**Use Cases**:
- Read item information
- Load custom sprites
- Parse game data

---

### 7. Scripting Engine (`pkg/scripting/`)

**Purpose**: Execute user Lua scripts with access to game systems.

**Exposed APIs**:

**Network**:
```lua
sendPacket(packetID, data)
onPacket(packetID, callback)
```

**Files**:
```lua
readFile(path)
readGRF(grfFile, internalPath)
getItemInfo(itemID)
```

**UI**:
```lua
createWindow(config)
modifyButton(id, changes)
```

**Utilities**:
```lua
log(message)
```

**Hot Reload**: Scripts can be reloaded without restarting game.

---

### 8. Injector (`cmd/injector/`)

**Purpose**: Inject ro-ui.dll into Ragexe.exe process.

**Process**:
1. Find Ragexe.exe process by name
2. Open process with PROCESS_ALL_ACCESS
3. Allocate memory in target process
4. Write DLL path to allocated memory
5. Create remote thread calling LoadLibrary
6. DLL loads and attaches

---

## Data Flow Examples

### Example 1: Custom Button Click

```
User clicks custom button
    ↓
Lua onClick handler triggered
    ↓
Script calls sendPacket()
    ↓
Go network system intercepts
    ↓
Packet sent to RO server
    ↓
Server responds
    ↓
Go network hook catches response
    ↓
Lua onPacket handler triggered
    ↓
Script updates UI
```

### Example 2: Reading Item Data

```
Script calls getItemInfo(501)
    ↓
Go client.files reads iteminfo.lua
    ↓
Parses Lua table
    ↓
Returns ItemInfo struct to script
    ↓
Script displays in custom window
```

### Example 3: UI Modification

```
Script calls modifyButton("skills", {x: 100, y: 50})
    ↓
Go ui.modifier finds button in memory
    ↓
Reads current UIButton structure
    ↓
Modifies X and Y fields
    ↓
Writes back to memory
    ↓
Game renders button at new position
```

---

## Build Process

### Development Build

```bash
make build          # Build DLL and injector
make inject         # Build and inject into running Ragexe
```

### DLL Build

```bash
go build -buildmode=c-shared -o ro-ui.dll ./dll
```

**Output**:
- `ro-ui.dll` - Main DLL
- `ro-ui.h` - C header (not used, artifact of c-shared)

### Injector Build

```bash
go build -o injector.exe ./cmd/injector
```

---

## Memory Offsets

**Important**: Offsets are specific to Ragexe.exe version.

**Current Target** (MD5: 71ae31dfb90f183d2360066a2fa34e9d):

From `Ragexe.exe.c` analysis:
- `UIBasicButton` constructor: Line 178925
- `UISpriteButton` constructor: Line 179456
- Network send function: TBD
- Network recv function: TBD

**Offset Discovery**:
- Static analysis via Ghidra
- Pattern scanning (for version-independent hooks)
- Runtime memory inspection

---

## Security Considerations

### Anti-Cheat Evasion

**Current Approach**: Minimal invasiveness
- No executable modification
- DLL injection only
- No game logic manipulation

**Future Considerations**:
- Stealth injection techniques
- Code obfuscation
- Signature masking

### Sandboxing

**Lua Scripts**: Run in sandboxed environment
- Cannot execute arbitrary system commands
- Limited file system access (read-only, specific paths)
- Cannot crash main process

---

## Development Workflow

### 1. Initial Setup
```bash
git clone https://github.com/zhaori96/ro-ui
cd ro-ui
go mod download
make build
```

### 2. Development Cycle
```bash
# Edit code
vim pkg/ui/factory.go

# Build
make build

# Test
make inject
# Game should load with modifications
```

### 3. Script Development
```bash
# Edit script
vim scripts/my_custom_window.lua

# Reload in-game (if hot reload enabled)
# Or restart injection
```

### 4. Debugging
```bash
# DLL creates console window with logs
# Check ro-ui.log for detailed logs
tail -f ro-ui.log
```

---

## Extension Points

### Adding New Lua APIs

1. Define Go function in `pkg/scripting/api.go`
2. Register in `bridge.go`
3. Document in script examples

### Adding New Hooks

1. Find target function in `Ragexe.exe.c`
2. Implement hook in appropriate `pkg/` package
3. Install in `dll/main.go`

### Adding New UI Elements

1. Define structure in `pkg/ui/structures.go`
2. Add factory method in `pkg/ui/factory.go`
3. Expose to Lua in `pkg/scripting/api.go`

---

## Future Enhancements

### Phase 2+
- Pattern-based offset scanning (version-independent)
- GUI configuration tool
- Built-in script editor
- Packet encryption/decryption
- More comprehensive UI element support
- Performance profiling tools

---

## References

- **Ragexe Analysis**: `ANALISE_UI_RAGNAROK.md`
- **Implementation Plan**: `PLANO_IMPLEMENTACAO.md`
- **Scope Extension**: `ESCOPO_EXTENSAO.md`
