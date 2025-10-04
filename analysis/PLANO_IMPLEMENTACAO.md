# Plano de Implementação - UI Customizada Ragnarok Online

## Objetivo

Criar um sistema em **Go** que permita:
1. Criar janelas customizadas no Ragnarok Online
2. Modificar posição, tamanho e áreas clicáveis de botões existentes
3. Injetar funcionalidades sem modificar o executável

---

## Arquitetura Proposta

### Abordagem: DLL Injection + Memory Hooking

```
┌─────────────────┐
│   Ragexe.exe    │
│  (Processo alvo)│
└────────┬────────┘
         │
         │ Injection
         ▼
┌─────────────────────────────────────┐
│  ragnarok_ui_hook.dll (Go)          │
│  ┌────────────────────────────────┐ │
│  │  1. Hook Manager               │ │
│  │  2. UI Structure Manipulator   │ │
│  │  3. Custom Window Factory      │ │
│  │  4. Configuration Loader       │ │
│  └────────────────────────────────┘ │
└─────────────────────────────────────┘
         ▲
         │ Config
┌────────┴────────┐
│  ui_config.json │
└─────────────────┘
```

---

## Fase 1: Infraestrutura Básica (3-5 dias)

### 1.1 Setup do Projeto Go

**Estrutura de diretórios:**
```
ragnarok-ui-mod/
├── cmd/
│   ├── injector/        # Programa que injeta a DLL
│   └── config-editor/   # GUI para editar configurações
├── pkg/
│   ├── hook/           # Sistema de hooking
│   ├── memory/         # Manipulação de memória
│   ├── ui/             # Estruturas de UI
│   └── config/         # Gerenciamento de config
├── dll/
│   └── main.go         # Entry point da DLL
└── configs/
    └── ui_config.json  # Configurações de UI
```

### 1.2 Dependências Go

```go
// go.mod
module github.com/yourusername/ragnarok-ui-mod

go 1.21

require (
    github.com/gonutz/w32 v1.0.0           // Windows API
    golang.org/x/sys v0.15.0                // Syscalls
    github.com/spf13/viper v1.18.0         // Config management
)
```

### 1.3 DLL Básica (Proof of Concept)

**dll/main.go:**
```go
package main

import "C"
import (
    "fmt"
    "syscall"
    "unsafe"
)

var (
    kernel32         = syscall.NewLazyDLL("kernel32.dll")
    messageBox       = syscall.NewLazyDLL("user32.dll").NewProc("MessageBoxW")
    allocConsole     = kernel32.NewProc("AllocConsole")
)

//export DllMain
func DllMain(hinstDLL uintptr, fdwReason uint32, lpvReserved uintptr) bool {
    switch fdwReason {
    case 1: // DLL_PROCESS_ATTACH
        go onAttach()
    case 0: // DLL_PROCESS_DETACH
        onDetach()
    }
    return true
}

func onAttach() {
    allocConsole.Call()
    fmt.Println("[RagnarokUI] DLL injected successfully!")

    // TODO: Initialize hooks
    initializeHooks()
}

func onDetach() {
    fmt.Println("[RagnarokUI] DLL detaching...")
}

func initializeHooks() {
    // Will be implemented in Phase 2
}

func main() {} // Required for CGO
```

**Build:**
```bash
go build -buildmode=c-shared -o ragnarok_ui_hook.dll ./dll
```

### 1.4 Injector

**cmd/injector/main.go:**
```go
package main

import (
    "fmt"
    "syscall"
    "unsafe"
)

func main() {
    processName := "Ragexe.exe"
    dllPath := "ragnarok_ui_hook.dll"

    pid := findProcessByName(processName)
    if pid == 0 {
        fmt.Println("Ragexe.exe not found")
        return
    }

    if err := injectDLL(pid, dllPath); err != nil {
        fmt.Printf("Injection failed: %v\n", err)
        return
    }

    fmt.Println("DLL injected successfully!")
}

func findProcessByName(name string) uint32 {
    // Use CreateToolhelp32Snapshot + Process32First/Next
    // Implementation omitted for brevity
    return 0 // TODO
}

func injectDLL(pid uint32, dllPath string) error {
    kernel32 := syscall.NewLazyDLL("kernel32.dll")

    openProcess := kernel32.NewProc("OpenProcess")
    virtualAllocEx := kernel32.NewProc("VirtualAllocEx")
    writeProcessMemory := kernel32.NewProc("WriteProcessMemory")
    createRemoteThread := kernel32.NewProc("CreateRemoteThread")

    // 1. Open process
    hProcess, _, _ := openProcess.Call(
        0x001F0FFF, // PROCESS_ALL_ACCESS
        0,
        uintptr(pid),
    )

    // 2. Allocate memory in target process
    dllPathBytes := append([]byte(dllPath), 0)
    remoteAddr, _, _ := virtualAllocEx.Call(
        hProcess,
        0,
        uintptr(len(dllPathBytes)),
        0x3000, // MEM_COMMIT | MEM_RESERVE
        0x40,   // PAGE_EXECUTE_READWRITE
    )

    // 3. Write DLL path to target process
    writeProcessMemory.Call(
        hProcess,
        remoteAddr,
        uintptr(unsafe.Pointer(&dllPathBytes[0])),
        uintptr(len(dllPathBytes)),
        0,
    )

    // 4. Get LoadLibraryA address
    loadLibrary := kernel32.NewProc("LoadLibraryA")

    // 5. Create remote thread to load DLL
    createRemoteThread.Call(
        hProcess,
        0,
        0,
        loadLibrary.Addr(),
        remoteAddr,
        0,
        0,
    )

    return nil
}
```

---

## Fase 2: Memory Hooking (5-7 dias)

### 2.1 Estruturas de Dados

**pkg/ui/structures.go:**
```go
package ui

// Based on analysis from Ragexe.exe.c
type UIButton struct {
    VTable    uintptr     // +0x00
    _padding1 [20]byte    // Unknown fields
    X         int32       // +0x14 (offset to be confirmed)
    Y         int32       // +0x18
    Width     int32       // +0x1C
    Height    int32       // +0x20
    // ... more fields based on reverse engineering
}

type UIBasicButton struct {
    UIButton
    // Additional fields at offset 0x31, 0x32, etc.
}

type UISpriteButton struct {
    UIButton
    // Additional fields at offset 0x37, 0x38, etc.
}
```

### 2.2 Hook System

**pkg/hook/inline_hook.go:**
```go
package hook

import (
    "syscall"
    "unsafe"
)

type Hook struct {
    TargetAddr    uintptr
    HookFunc      uintptr
    OriginalBytes [5]byte
    Trampoline    uintptr
}

func (h *Hook) Install() error {
    // 1. Read original bytes
    if err := readMemory(h.TargetAddr, h.OriginalBytes[:]); err != nil {
        return err
    }

    // 2. Create JMP instruction (E9 XX XX XX XX)
    jmpBytes := make([]byte, 5)
    jmpBytes[0] = 0xE9 // JMP opcode

    offset := int32(h.HookFunc - h.TargetAddr - 5)
    *(*int32)(unsafe.Pointer(&jmpBytes[1])) = offset

    // 3. Write JMP to target
    if err := writeMemory(h.TargetAddr, jmpBytes); err != nil {
        return err
    }

    return nil
}

func (h *Hook) Uninstall() error {
    return writeMemory(h.TargetAddr, h.OriginalBytes[:])
}

func readMemory(addr uintptr, buf []byte) error {
    kernel32 := syscall.NewLazyDLL("kernel32.dll")
    readProcessMemory := kernel32.NewProc("ReadProcessMemory")

    currentProcess := ^uintptr(0) // GetCurrentProcess() returns -1

    _, _, err := readProcessMemory.Call(
        currentProcess,
        addr,
        uintptr(unsafe.Pointer(&buf[0])),
        uintptr(len(buf)),
        0,
    )

    if err != nil && err.Error() != "The operation completed successfully." {
        return err
    }
    return nil
}

func writeMemory(addr uintptr, data []byte) error {
    kernel32 := syscall.NewLazyDLL("kernel32.dll")
    writeProcessMemory := kernel32.NewProc("WriteProcessMemory")
    virtualProtect := kernel32.NewProc("VirtualProtect")

    currentProcess := ^uintptr(0)

    // Change memory protection
    var oldProtect uint32
    virtualProtect.Call(
        currentProcess,
        addr,
        uintptr(len(data)),
        0x40, // PAGE_EXECUTE_READWRITE
        uintptr(unsafe.Pointer(&oldProtect)),
    )

    // Write
    writeProcessMemory.Call(
        currentProcess,
        addr,
        uintptr(unsafe.Pointer(&data[0])),
        uintptr(len(data)),
        0,
    )

    // Restore protection
    virtualProtect.Call(
        currentProcess,
        addr,
        uintptr(len(data)),
        uintptr(oldProtect),
        uintptr(unsafe.Pointer(&oldProtect)),
    )

    return nil
}
```

### 2.3 Hooking Funções de UI

**pkg/hook/ui_hooks.go:**
```go
package hook

import (
    "fmt"
    "ragnarok-ui-mod/pkg/ui"
)

var (
    // Addresses from Ragexe.exe.c analysis
    // These need to be adjusted based on actual base address
    UIBasicButtonConstructor = uintptr(0x00521410) // Line 178925
    UISpriteButtonConstructor = uintptr(0x00521D80) // Line 179456
)

func HookUIButtonCreate() error {
    baseAddr := getModuleBase("Ragexe.exe")

    hook := &Hook{
        TargetAddr: baseAddr + UIBasicButtonConstructor,
        HookFunc:   getFunctionAddr(ourButtonCreateHook),
    }

    return hook.Install()
}

//export ourButtonCreateHook
func ourButtonCreateHook(btn *ui.UIButton) {
    fmt.Printf("[Hook] Button created at %p\n", btn)

    // TODO: Modify button properties based on config
    // btn.X += 100
    // btn.Y += 50

    // Call original
    // callOriginalButtonCreate(btn)
}

func getModuleBase(moduleName string) uintptr {
    // Use GetModuleHandleA
    kernel32 := syscall.NewLazyDLL("kernel32.dll")
    getModuleHandle := kernel32.NewProc("GetModuleHandleA")

    handle, _, _ := getModuleHandle.Call(
        uintptr(unsafe.Pointer(syscall.StringBytePtr(moduleName))),
    )

    return handle
}
```

---

## Fase 3: Manipulação de UI (5-7 dias)

### 3.1 Sistema de Configuração

**configs/ui_config.json:**
```json
{
  "modifications": [
    {
      "type": "button",
      "target": "skills_button",
      "changes": {
        "x_offset": 100,
        "y_offset": -50,
        "width": 64,
        "height": 32
      }
    }
  ],
  "custom_windows": [
    {
      "id": "custom_stats_window",
      "type": "sprite_button",
      "x": 500,
      "y": 300,
      "width": 200,
      "height": 150,
      "texture": "custom_bg.bmp",
      "click_action": "open_stats"
    }
  ]
}
```

**pkg/config/loader.go:**
```go
package config

import (
    "encoding/json"
    "os"
)

type UIConfig struct {
    Modifications []ButtonMod   `json:"modifications"`
    CustomWindows []CustomWindow `json:"custom_windows"`
}

type ButtonMod struct {
    Type    string            `json:"type"`
    Target  string            `json:"target"`
    Changes map[string]int32  `json:"changes"`
}

type CustomWindow struct {
    ID          string `json:"id"`
    Type        string `json:"type"`
    X           int32  `json:"x"`
    Y           int32  `json:"y"`
    Width       int32  `json:"width"`
    Height      int32  `json:"height"`
    Texture     string `json:"texture"`
    ClickAction string `json:"click_action"`
}

func LoadConfig(path string) (*UIConfig, error) {
    data, err := os.ReadFile(path)
    if err != nil {
        return nil, err
    }

    var config UIConfig
    if err := json.Unmarshal(data, &config); err != nil {
        return nil, err
    }

    return &config, nil
}
```

### 3.2 Aplicador de Modificações

**pkg/ui/modifier.go:**
```go
package ui

import (
    "ragnarok-ui-mod/pkg/config"
    "ragnarok-ui-mod/pkg/memory"
)

type UIModifier struct {
    config *config.UIConfig
}

func NewModifier(cfg *config.UIConfig) *UIModifier {
    return &UIModifier{config: cfg}
}

func (m *UIModifier) ApplyModifications() error {
    for _, mod := range m.config.Modifications {
        if err := m.applyButtonMod(mod); err != nil {
            return err
        }
    }
    return nil
}

func (m *UIModifier) applyButtonMod(mod config.ButtonMod) error {
    // 1. Find button by target identifier
    btnAddr := m.findButtonByName(mod.Target)
    if btnAddr == 0 {
        return fmt.Errorf("button not found: %s", mod.Target)
    }

    // 2. Read current button data
    var btn UIButton
    if err := memory.Read(btnAddr, &btn); err != nil {
        return err
    }

    // 3. Apply changes
    if xOffset, ok := mod.Changes["x_offset"]; ok {
        btn.X += xOffset
    }
    if yOffset, ok := mod.Changes["y_offset"]; ok {
        btn.Y += yOffset
    }
    if width, ok := mod.Changes["width"]; ok {
        btn.Width = width
    }
    if height, ok := mod.Changes["height"]; ok {
        btn.Height = height
    }

    // 4. Write back
    return memory.Write(btnAddr, &btn)
}

func (m *UIModifier) findButtonByName(name string) uintptr {
    // TODO: Implement button lookup
    // Options:
    // 1. Scan memory for button list
    // 2. Hook button creation and track in map
    // 3. Pattern matching
    return 0
}
```

---

## Fase 4: Criação de Janelas Customizadas (7-10 dias)

### 4.1 Factory de Janelas

**pkg/ui/window_factory.go:**
```go
package ui

import (
    "ragnarok-ui-mod/pkg/config"
    "ragnarok-ui-mod/pkg/memory"
)

type WindowFactory struct {
    allocator *memory.Allocator
}

func NewWindowFactory() *WindowFactory {
    return &WindowFactory{
        allocator: memory.NewAllocator(),
    }
}

func (f *WindowFactory) CreateCustomWindow(cfg config.CustomWindow) (*UIButton, error) {
    // 1. Allocate memory for button structure
    btnAddr, err := f.allocator.Alloc(unsafe.Sizeof(UISpriteButton{}))
    if err != nil {
        return nil, err
    }

    // 2. Call original constructor
    // This requires calling the actual UIButton constructor from Ragexe
    // We need to use assembly or syscall to call it

    // 3. Set custom properties
    btn := &UIButton{
        X:      cfg.X,
        Y:      cfg.Y,
        Width:  cfg.Width,
        Height: cfg.Height,
    }

    if err := memory.Write(btnAddr, btn); err != nil {
        return nil, err
    }

    // 4. Register in UI system
    // This requires finding the UI manager and adding our button to it

    return btn, nil
}
```

---

## Fase 5: Testing & Refinamento (Contínuo)

### 5.1 Debug Tools

**pkg/debug/logger.go:**
```go
package debug

import (
    "fmt"
    "log"
    "os"
)

var logger *log.Logger

func init() {
    f, _ := os.Create("ragnarok_ui_mod.log")
    logger = log.New(f, "[RagUI] ", log.LstdFlags)
}

func Log(format string, args ...interface{}) {
    msg := fmt.Sprintf(format, args...)
    logger.Println(msg)
    fmt.Println(msg) // Also to console if available
}
```

### 5.2 Memory Dumper

Para descobrir offsets corretos:

```go
package debug

func DumpUIButton(addr uintptr) {
    data := make([]byte, 256)
    memory.Read(addr, data)

    Log("Button dump at %x:", addr)
    for i := 0; i < len(data); i += 16 {
        Log("%04x: %x", i, data[i:i+16])
    }
}
```

---

## Cronograma Estimado

| Fase | Duração | Descrição |
|------|---------|-----------|
| 1 | 3-5 dias | Infraestrutura básica + DLL injection working |
| 2 | 5-7 dias | Memory hooking + identificar offsets corretos |
| 3 | 5-7 dias | Manipulação de botões existentes |
| 4 | 7-10 dias | Criação de janelas customizadas |
| 5 | Contínuo | Testing, debugging, refinamento |

**Total: ~3-4 semanas** para MVP funcional

---

## Próximos Passos Imediatos

1. ✅ Análise concluída
2. ⏳ Criar repositório Git
3. ⏳ Implementar DLL básica (Fase 1.3)
4. ⏳ Implementar injector (Fase 1.4)
5. ⏳ Testar injection no Ragexe
6. ⏳ Descobrir offsets exatos usando memory dump
7. ⏳ Implementar primeiro hook simples

---

## Riscos e Mitigações

| Risco | Mitigação |
|-------|-----------|
| Anti-cheat detectar DLL | Usar técnicas de stealth injection, renomear exports |
| Offsets mudarem entre versões | Sistema de pattern scanning ao invés de offsets fixos |
| Crashes por memory corruption | Validação extensiva antes de escrever memória |
| Performance impact | Hooks minimalistas, evitar polling |

---

## Conclusão

Este plano fornece um caminho claro para implementar UI customizada no Ragnarok Online usando Go. A abordagem é modular, testável e não invasiva (não modifica o executável).
