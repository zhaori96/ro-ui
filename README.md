# ro-ui

Ragnarok Online UI customization framework via DLL injection and Lua scripting.

## Features

- Create custom UI windows and buttons
- Modify existing UI elements (position, size, appearance)
- Intercept and send network packets
- Read game client files (GRF archives, data files)
- Lua scripting for dynamic behavior
- Hot reload scripts without restarting game

## Quick Start

### Prerequisites

- Go 1.23.1 or higher
- Windows OS
- Ragnarok Online client

### Build

```bash
make build
```

This creates:
- `ro-ui.dll` - Main DLL to be injected
- `injector.exe` - Tool to inject the DLL

### Inject

1. Start Ragnarok Online (Ragexe.exe)
2. Run the injector:

```bash
make inject
```

A console window will appear in the game showing injection status.

## Project Structure

See [ARCHITECTURE.md](ARCHITECTURE.md) for detailed architecture documentation.

```
ro-ui/
├── cmd/injector/       # DLL injector
├── pkg/                # Core packages
│   ├── hook/          # Function hooking
│   ├── memory/        # Memory manipulation
│   ├── ui/            # UI structures
│   ├── network/       # Packet handling
│   ├── client/        # File reading
│   └── scripting/     # Lua engine
├── dll/               # DLL entry point
└── scripts/           # User Lua scripts
```

## Development

### Build Commands

```bash
make build          # Build everything
make build-dll      # Build only DLL
make build-injector # Build only injector
make clean          # Remove build artifacts
make help           # Show all commands
```

## Documentation

- [ARCHITECTURE.md](ARCHITECTURE.md) - System architecture and design
- [PLANO_IMPLEMENTACAO.md](PLANO_IMPLEMENTACAO.md) - Implementation plan
- [ESCOPO_EXTENSAO.md](ESCOPO_EXTENSAO.md) - Extended scope with scripting

## License

MIT
