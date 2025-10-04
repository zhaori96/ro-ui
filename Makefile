.PHONY: all build build-dll build-injector inject clean help

# Default target
all: build

# Build both DLL and injector
build: build-dll build-injector

# Build the DLL
build-dll:
	@echo "Building ro-ui.dll..."
	@go build -buildmode=c-shared -o ro-ui.dll ./cmd/dll
	@echo "✓ DLL built successfully"

# Build the injector
build-injector:
	@echo "Building injector.exe..."
	@go build -o injector.exe ./cmd/injector
	@echo "✓ Injector built successfully"

# Build and inject in one command
inject: build
	@echo ""
	@echo "Injecting DLL into Ragexe.exe..."
	@./injector.exe

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	@rm -f ro-ui.dll ro-ui.h injector.exe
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
