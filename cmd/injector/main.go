package main

import (
	"fmt"
	"os"
	"path/filepath"
	"runtime"
)

func main() {
	fmt.Println("=====================================")
	fmt.Println("  ro-ui Injector")
	fmt.Println("=====================================")
	fmt.Println()
	fmt.Printf("[INFO] Platform: %s/%s\n", runtime.GOOS, runtime.GOARCH)

	processName := "Ragexe.exe"
	dllName := "build/ro-ui.dll"

	dllPath, err := filepath.Abs(dllName)
	if err != nil {
		fmt.Printf("[ERROR] Failed to get absolute path for DLL: %v\n", err)
		os.Exit(1)
	}

	if _, err := os.Stat(dllPath); os.IsNotExist(err) {
		fmt.Printf("[ERROR] DLL not found: %s\n", dllPath)
		fmt.Println("[INFO] Build the DLL first: make build-dll")
		os.Exit(1)
	}

	fmt.Printf("[INFO] Target process: %s\n", processName)
	fmt.Printf("[INFO] DLL path: %s\n", dllPath)
	fmt.Println()

	fmt.Print("[1/4] Finding target process... ")
	processID := findProcessByName(processName)
	if processID == 0 {
		fmt.Println("FAILED")
		fmt.Printf("[ERROR] Process '%s' not found\n", processName)
		fmt.Println("[INFO] Start Ragnarok Online first")
		os.Exit(1)
	}
	fmt.Printf("OK (PID: %d)\n", processID)

	fmt.Print("[2/4] Opening process... ")
	handle, err := openTargetProcess(processID)
	if err != nil {
		fmt.Println("FAILED")
		fmt.Printf("[ERROR] %v\n", err)
		os.Exit(1)
	}
	fmt.Println("OK")

	fmt.Print("[3/4] Allocating memory in target process... ")
	remoteMemory, err := allocateRemoteMemory(handle, dllPath)
	if err != nil {
		fmt.Println("FAILED")
		fmt.Printf("[ERROR] %v\n", err)
		os.Exit(1)
	}
	fmt.Println("OK")

	fmt.Print("[4/4] Creating remote thread... ")
	if err := injectDLL(handle, remoteMemory); err != nil {
		fmt.Println("FAILED")
		fmt.Printf("[ERROR] %v\n", err)
		os.Exit(1)
	}
	fmt.Println("OK")

	fmt.Println()
	fmt.Println("[SUCCESS] DLL injected successfully!")
	fmt.Println("[INFO] Check Ragnarok window for console output")
}

