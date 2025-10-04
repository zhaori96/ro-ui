.PHONY: all build build-dll build-injector build-launcher inject clean help

# Detect OS
UNAME := $(shell uname -s)

# Default target
all: build

# Build both DLL, injector and launcher
build: build-dll build-injector build-launcher

# Build the DLL (always for Windows, as Ragexe.exe is Windows)
build-dll:
	@echo "Building ro-ui.dll for Windows (32-bit)..."
	@GOOS=windows GOARCH=386 CGO_ENABLED=1 CC=i686-w64-mingw32-gcc go build -buildmode=c-shared -o build/ro-ui.dll ./cmd/dll
	@echo "✓ DLL built successfully (build/ro-ui.dll)"

# Build the injector (native on each platform)
build-injector:
ifeq ($(UNAME),Linux)
	@echo "Building injector for Linux (to inject into Wine processes)..."
	@go build -o build/injector ./cmd/injector
	@echo "✓ Injector built successfully (build/injector)"
else ifeq ($(UNAME),Darwin)
	@echo "Building injector for macOS (to inject into Wine processes)..."
	@go build -o build/injector ./cmd/injector
	@echo "✓ Injector built successfully (build/injector)"
else
	@echo "Building injector for Windows..."
	@GOOS=windows GOARCH=386 go build -o build/injector.exe ./cmd/injector
	@echo "✓ Injector built successfully (build/injector.exe)"
endif

# Build the launcher (Windows 32-bit executable)
build-launcher:
	@echo "Building launcher for Windows (32-bit)..."
	@GOOS=windows GOARCH=386 CGO_ENABLED=0 go build -o build/ro-ui-launcher.exe ./cmd/launcher
	@echo "✓ Launcher built successfully (build/ro-ui-launcher.exe)"

# Build and inject in one command
inject: build
	@echo ""
	@echo "Injecting DLL into Ragexe.exe..."
ifeq ($(UNAME),Linux)
	@./build/injector
else ifeq ($(UNAME),Darwin)
	@./build/injector
else
	@./build/injector.exe
endif

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	@rm -rf build/*
	@echo "✓ Clean complete"

# Display help
help:
	@echo "ro-ui Makefile Commands:"
	@echo ""
	@echo "  make build          - Build both DLL and injector"
	@echo "  make build-dll      - Build only the DLL"
	@echo "  make build-injector - Build only the injector"
	@echo "  make inject         - Build and inject into Ragexe.exe"
	@echo "  make clean          - Remove build artifacts"
	@echo "  make help           - Show this help message"
