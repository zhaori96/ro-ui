//go:build windows

package main

import (
	"fmt"
	"syscall"
	"unsafe"

	"golang.org/x/sys/windows"
)

var (
	kernel32             = syscall.NewLazyDLL("kernel32.dll")
	createToolhelp32Snap = kernel32.NewProc("CreateToolhelp32Snapshot")
	process32First       = kernel32.NewProc("Process32FirstW")
	process32Next        = kernel32.NewProc("Process32NextW")
	openProcess          = kernel32.NewProc("OpenProcess")
	virtualAllocEx       = kernel32.NewProc("VirtualAllocEx")
	writeProcessMemory   = kernel32.NewProc("WriteProcessMemory")
	createRemoteThread   = kernel32.NewProc("CreateRemoteThread")
	getModuleHandle      = kernel32.NewProc("GetModuleHandleW")
	getProcAddress       = kernel32.NewProc("GetProcAddress")
	closeHandle          = kernel32.NewProc("CloseHandle")
)

const (
	processAllAccess     = 0x1F0FFF
	memCommit            = 0x1000
	memReserve           = 0x2000
	pageExecuteReadWrite = 0x40
	th32csSnapProcess    = 0x00000002
)

type processEntry32 struct {
	dwSize              uint32
	cntUsage            uint32
	th32ProcessID       uint32
	th32DefaultHeapID   uintptr
	th32ModuleID        uint32
	cntThreads          uint32
	th32ParentProcessID uint32
	pcPriClassBase      int32
	dwFlags             uint32
	szExeFile           [260]uint16
}

func findProcessByName(name string) uint32 {
	snapshot, _, _ := createToolhelp32Snap.Call(th32csSnapProcess, 0)
	if snapshot == 0 {
		return 0
	}
	defer closeHandle.Call(snapshot)

	var entry processEntry32
	entry.dwSize = uint32(unsafe.Sizeof(entry))

	ret, _, _ := process32First.Call(snapshot, uintptr(unsafe.Pointer(&entry)))
	if ret == 0 {
		return 0
	}

	for {
		exeName := syscall.UTF16ToString(entry.szExeFile[:])
		if exeName == name {
			return entry.th32ProcessID
		}

		ret, _, _ := process32Next.Call(snapshot, uintptr(unsafe.Pointer(&entry)))
		if ret == 0 {
			break
		}
	}

	return 0
}

func openTargetProcess(processID uint32) (windows.Handle, error) {
	handle, _, err := openProcess.Call(
		processAllAccess,
		0,
		uintptr(processID),
	)

	if handle == 0 {
		return 0, fmt.Errorf("OpenProcess failed: %v", err)
	}

	return windows.Handle(handle), nil
}

func allocateRemoteMemory(handle windows.Handle, dllPath string) (uintptr, error) {
	dllPathBytes := append([]byte(dllPath), 0)
	size := len(dllPathBytes)

	remoteMemory, _, err := virtualAllocEx.Call(
		uintptr(handle),
		0,
		uintptr(size),
		memCommit|memReserve,
		pageExecuteReadWrite,
	)

	if remoteMemory == 0 {
		return 0, fmt.Errorf("VirtualAllocEx failed: %v", err)
	}

	var bytesWritten uintptr
	ret, _, err := writeProcessMemory.Call(
		uintptr(handle),
		remoteMemory,
		uintptr(unsafe.Pointer(&dllPathBytes[0])),
		uintptr(size),
		uintptr(unsafe.Pointer(&bytesWritten)),
	)

	if ret == 0 {
		return 0, fmt.Errorf("WriteProcessMemory failed: %v", err)
	}

	return remoteMemory, nil
}

func injectDLL(handle windows.Handle, remoteMemory uintptr) error {
	kernel32NameUTF16, err := syscall.UTF16PtrFromString("kernel32.dll")
	if err != nil {
		return fmt.Errorf("failed to convert kernel32.dll name: %v", err)
	}

	loadLibraryName := []byte("LoadLibraryA\x00")

	kernel32Handle, _, err := getModuleHandle.Call(uintptr(unsafe.Pointer(kernel32NameUTF16)))
	if kernel32Handle == 0 {
		return fmt.Errorf("GetModuleHandle failed: %v", err)
	}

	loadLibraryAddr, _, err := getProcAddress.Call(
		kernel32Handle,
		uintptr(unsafe.Pointer(&loadLibraryName[0])),
	)
	if loadLibraryAddr == 0 {
		return fmt.Errorf("GetProcAddress failed: %v", err)
	}

	threadHandle, _, err := createRemoteThread.Call(
		uintptr(handle),
		0,
		0,
		loadLibraryAddr,
		remoteMemory,
		0,
		0,
	)

	if threadHandle == 0 {
		return fmt.Errorf("CreateRemoteThread failed: %v", err)
	}

	closeHandle.Call(threadHandle)
	return nil
}
