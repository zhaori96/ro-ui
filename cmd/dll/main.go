package main

import "C"
import (
	"fmt"

	"golang.org/x/sys/windows"
)

var (
	kernel32     = windows.NewLazyDLL("kernel32.dll")
	allocConsole = kernel32.NewProc("AllocConsole")
	freeConsole  = kernel32.NewProc("FreeConsole")
)

//export DllMain
func DllMain(handleDLL uintptr, reason uint32, reserved uintptr) bool {
	switch reason {
	case 1: // DLL_PROCESS_ATTACH
		go onProcessAttach()
	case 0: // DLL_PROCESS_DETACH
		onProcessDetach()
	}
	return true
}

func onProcessAttach() {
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
