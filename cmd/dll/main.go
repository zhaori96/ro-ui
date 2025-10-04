package main

import "C"
import (
	"fmt"
	"os"

	"golang.org/x/sys/windows"
)

var (
	kernel32     = windows.NewLazyDLL("kernel32.dll")
	allocConsole = kernel32.NewProc("AllocConsole")
	freeConsole  = kernel32.NewProc("FreeConsole")
)

//export Init
func Init() {
	// Esta função existe apenas para as import tables
	// Ela não é executada automaticamente pelo loader
}

//export DllMain
func DllMain(handleDLL uintptr, reason uint32, reserved uintptr) bool {
	if reason == 1 { // DLL_PROCESS_ATTACH
		// Criar log para verificar
		logFile, err := os.Create("ro-ui-go.log")
		if err == nil {
			logFile.WriteString("[ro-ui] DllMain called from Go DLL\n")
			logFile.WriteString("[ro-ui] Initializing...\n")
			logFile.Close()
		}

		onProcessAttach()
	} else if reason == 0 { // DLL_PROCESS_DETACH
		onProcessDetach()
	}
	return true
}

func onProcessAttach() {
	// Criar arquivo de log para verificar se DLL inicializou
	logFile, err := os.Create("C:\\Ragnarok\\ro-ui.log")
	if err != nil {
		// Tentar no diretório atual se C:\Ragnarok não existir
		logFile, _ = os.Create("ro-ui.log")
	}
	if logFile != nil {
		defer logFile.Close()
		logFile.WriteString("=====================================\n")
		logFile.WriteString("  ro-ui - Ragnarok Online UI Mod\n")
		logFile.WriteString("=====================================\n\n")
		logFile.WriteString("[ro-ui] DLL successfully injected via Nemo patch\n")
		logFile.WriteString("[ro-ui] Initializing subsystems...\n")
		logFile.WriteString("[ro-ui] Initialization complete\n")
		logFile.WriteString("[ro-ui] Waiting for game events...\n")
	}

	// AllocConsole não funciona bem no Wine, mas tentamos mesmo assim
	allocConsole.Call()

	fmt.Println("=====================================")
	fmt.Println("  ro-ui - Ragnarok Online UI Mod")
	fmt.Println("=====================================")
	fmt.Println()
	fmt.Println("[ro-ui] DLL successfully injected")
	fmt.Println("[ro-ui] Initializing subsystems...")

	// TODO: Initialize subsystems in future phases
	// - Hook system
	// - Memory allocator
	// - Network hooks
	// - Lua scripting engine
	// - Load user scripts

	fmt.Println("[ro-ui] Initialization complete")
	fmt.Println("[ro-ui] Waiting for game events...")
}

func onProcessDetach() {
	fmt.Println()
	fmt.Println("[ro-ui] Detaching from process...")
	fmt.Println("[ro-ui] Cleaning up resources...")

	// TODO: Cleanup in future phases
	// - Uninstall hooks
	// - Free allocated memory
	// - Close Lua state

	fmt.Println("[ro-ui] Cleanup complete")
	freeConsole.Call()
}

func main() {
	// Required for c-shared build mode
}
