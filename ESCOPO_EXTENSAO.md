# Extensão de Escopo - Sistema Interativo com Scripting

## Requisitos Adicionais Identificados

### 1. **Ações Interativas nas Janelas Customizadas**

As janelas não são apenas visuais - precisam executar lógica:
- Enviar dados ao servidor do Ragnarok
- Ler arquivos locais do cliente (sprites, configs, dados de personagem)
- Processar input do usuário
- Reagir a eventos do jogo
- Executar lógica de negócio complexa

### 2. **Limitações do JSON Estático**

❌ JSON só define layout estático:
```json
{
  "click_action": "open_stats"  // Apenas um identificador string
}
```

✅ Precisamos de **lógica programável**:
```lua
function onButtonClick(player, button)
    -- Ler stats do arquivo
    local stats = readFile("data/player_stats.txt")

    -- Processar dados
    local parsed = parseStats(stats)

    -- Enviar ao servidor
    sendPacket(0x1234, {
        charId = player.id,
        customData = parsed
    })

    -- Atualizar UI
    window:setText("Stats enviadas!")
end
```

---

## Nova Arquitetura: DLL + Scripting Engine

### Abordagem Híbrida: Go (Core) + Lua (Scripts)

```
┌──────────────────────────────────────────────────────────────┐
│                       Ragexe.exe                              │
│  ┌────────────────────────────────────────────────────────┐  │
│  │            ragnarok_ui_hook.dll (Go)                   │  │
│  │  ┌──────────────────────────────────────────────────┐  │  │
│  │  │  Core Engine (Go)                                │  │  │
│  │  │  - Memory Hooking                                │  │  │
│  │  │  - UI Structure Manipulation                     │  │  │
│  │  │  - Network Packet Interception                   │  │  │
│  │  │  - File System Access                            │  │  │
│  │  └────────────┬─────────────────────────────────────┘  │  │
│  │               │                                         │  │
│  │               ▼                                         │  │
│  │  ┌──────────────────────────────────────────────────┐  │  │
│  │  │  Lua Scripting Engine (gopher-lua)              │  │  │
│  │  │  - Execute user scripts                          │  │  │
│  │  │  - Expose Go APIs to Lua                         │  │  │
│  │  │  - Hot reload scripts                            │  │  │
│  │  └──────────────────────────────────────────────────┘  │  │
│  └────────────────────────────────────────────────────────┘  │
└──────────────────────────────────────────────────────────────┘
         ▲                    ▲                    ▲
         │                    │                    │
    ┌────┴────┐      ┌────────┴────────┐    ┌─────┴──────┐
    │ Scripts │      │  Client Files   │    │   Server   │
    │ (*.lua) │      │  (GRF, txt)     │    │  (Packets) │
    └─────────┘      └─────────────────┘    └────────────┘
```

### Por que Lua?

1. ✅ **Leve** - Embedding fácil via `gopher-lua`
2. ✅ **Familiar** - Muitos mods de jogos usam Lua
3. ✅ **Sandboxed** - Não pode crashar o processo
4. ✅ **Hot reload** - Editar scripts sem reiniciar o jogo
5. ✅ **Simples para usuários** - Não precisam compilar Go

---

## Componentes Adicionais

### 1. Network Packet System

**pkg/network/packet_hook.go:**
```go
package network

import (
    "ragnarok-ui-mod/pkg/hook"
)

// Hook nas funções de send/recv do Ragexe
var (
    SendPacketAddr = uintptr(0x????????) // A descobrir
    RecvPacketAddr = uintptr(0x????????)
)

type PacketHook struct {
    sendHook *hook.Hook
    recvHook *hook.Hook
    handlers map[uint16]PacketHandler
}

type PacketHandler func(data []byte) (modified []byte, block bool)

func NewPacketHook() *PacketHook {
    return &PacketHook{
        handlers: make(map[uint16]PacketHandler),
    }
}

func (p *PacketHook) Install() error {
    // Hook send function
    p.sendHook = &hook.Hook{
        TargetAddr: getModuleBase("Ragexe.exe") + SendPacketAddr,
        HookFunc:   getFunctionAddr(onSendPacket),
    }

    // Hook recv function
    p.recvHook = &hook.Hook{
        TargetAddr: getModuleBase("Ragexe.exe") + RecvPacketAddr,
        HookFunc:   getFunctionAddr(onRecvPacket),
    }

    if err := p.sendHook.Install(); err != nil {
        return err
    }

    return p.recvHook.Install()
}

// Called from our hook
func (p *PacketHook) OnSend(packetID uint16, data []byte) []byte {
    if handler, ok := p.handlers[packetID]; ok {
        modified, block := handler(data)
        if block {
            return nil // Block packet
        }
        return modified
    }
    return data // Pass through
}

// Exposed to Lua
func (p *PacketHook) RegisterHandler(packetID uint16, handler PacketHandler) {
    p.handlers[packetID] = handler
}

// Exposed to Lua
func (p *PacketHook) SendCustomPacket(packetID uint16, data []byte) error {
    // Call original send function with our custom data
    return callOriginalSend(packetID, data)
}
```

---

### 2. File System Access

**pkg/client/file_reader.go:**
```go
package client

import (
    "os"
    "path/filepath"
)

type ClientFileReader struct {
    ragnarokPath string
}

func NewClientFileReader() *ClientFileReader {
    // Detect Ragnarok installation path
    path := detectRagnarokPath()
    return &ClientFileReader{ragnarokPath: path}
}

// Read from GRF archives (Ragnarok's pak files)
func (r *ClientFileReader) ReadGRF(grfFile, internalPath string) ([]byte, error) {
    // TODO: Implement GRF reader
    // Library: github.com/Tamagoshibot/go-grf
    return nil, nil
}

// Read text files (iteminfo.lua, etc)
func (r *ClientFileReader) ReadDataFile(relativePath string) ([]byte, error) {
    fullPath := filepath.Join(r.ragnarokPath, "data", relativePath)
    return os.ReadFile(fullPath)
}

// Read sprites
func (r *ClientFileReader) ReadSprite(spriteName string) ([]byte, error) {
    return r.ReadGRF("data.grf", "sprite/"+spriteName)
}

// Parse item database
func (r *ClientFileReader) GetItemInfo(itemID int) (*ItemInfo, error) {
    // Read and parse iteminfo.lua
    data, err := r.ReadDataFile("luafiles514/lua files/datainfo/iteminfo.lua")
    if err != nil {
        return nil, err
    }

    // Parse Lua table (using gopher-lua)
    return parseItemInfo(data, itemID)
}

type ItemInfo struct {
    ID          int
    Name        string
    Description string
    Slots       int
}

func detectRagnarokPath() string {
    // Get path from Ragexe.exe location
    // Or read from registry/config
    return "C:/Ragnarok"
}
```

---

### 3. Lua Bridge

**pkg/scripting/lua_bridge.go:**
```go
package scripting

import (
    "ragnarok-ui-mod/pkg/client"
    "ragnarok-ui-mod/pkg/network"
    "ragnarok-ui-mod/pkg/ui"

    lua "github.com/yuin/gopher-lua"
)

type LuaBridge struct {
    state        *lua.LState
    packetHook   *network.PacketHook
    fileReader   *client.ClientFileReader
    uiFactory    *ui.WindowFactory
}

func NewLuaBridge(ph *network.PacketHook, fr *client.ClientFileReader, uf *ui.WindowFactory) *LuaBridge {
    L := lua.NewState()

    bridge := &LuaBridge{
        state:      L,
        packetHook: ph,
        fileReader: fr,
        uiFactory:  uf,
    }

    bridge.registerAPIs()
    return bridge
}

func (b *LuaBridge) registerAPIs() {
    // Network API
    b.state.SetGlobal("sendPacket", b.state.NewFunction(b.luaSendPacket))
    b.state.SetGlobal("onPacket", b.state.NewFunction(b.luaOnPacket))

    // File API
    b.state.SetGlobal("readFile", b.state.NewFunction(b.luaReadFile))
    b.state.SetGlobal("readGRF", b.state.NewFunction(b.luaReadGRF))
    b.state.SetGlobal("getItemInfo", b.state.NewFunction(b.luaGetItemInfo))

    // UI API
    b.state.SetGlobal("createWindow", b.state.NewFunction(b.luaCreateWindow))
    b.state.SetGlobal("modifyButton", b.state.NewFunction(b.luaModifyButton))

    // Utility API
    b.state.SetGlobal("log", b.state.NewFunction(b.luaLog))
}

// === Network APIs ===

func (b *LuaBridge) luaSendPacket(L *lua.LState) int {
    packetID := uint16(L.CheckInt(1))
    dataTable := L.CheckTable(2)

    // Convert Lua table to byte array
    data := tableToBytes(dataTable)

    err := b.packetHook.SendCustomPacket(packetID, data)
    if err != nil {
        L.Push(lua.LBool(false))
        L.Push(lua.LString(err.Error()))
        return 2
    }

    L.Push(lua.LBool(true))
    return 1
}

func (b *LuaBridge) luaOnPacket(L *lua.LState) int {
    packetID := uint16(L.CheckInt(1))
    callback := L.CheckFunction(2)

    b.packetHook.RegisterHandler(packetID, func(data []byte) ([]byte, bool) {
        // Call Lua callback
        L.Push(callback)
        L.Push(bytesToTable(L, data))

        if err := L.PCall(1, 2, nil); err != nil {
            log.Printf("Lua callback error: %v", err)
            return data, false
        }

        // Get return values
        modified := tableToBytes(L.Get(-2).(*lua.LTable))
        block := lua.LVAsBool(L.Get(-1))

        L.Pop(2)

        return modified, block
    })

    return 0
}

// === File APIs ===

func (b *LuaBridge) luaReadFile(L *lua.LState) int {
    path := L.CheckString(1)

    data, err := b.fileReader.ReadDataFile(path)
    if err != nil {
        L.Push(lua.LNil)
        L.Push(lua.LString(err.Error()))
        return 2
    }

    L.Push(lua.LString(string(data)))
    return 1
}

func (b *LuaBridge) luaReadGRF(L *lua.LState) int {
    grfFile := L.CheckString(1)
    internalPath := L.CheckString(2)

    data, err := b.fileReader.ReadGRF(grfFile, internalPath)
    if err != nil {
        L.Push(lua.LNil)
        L.Push(lua.LString(err.Error()))
        return 2
    }

    L.Push(lua.LString(string(data)))
    return 1
}

func (b *LuaBridge) luaGetItemInfo(L *lua.LState) int {
    itemID := L.CheckInt(1)

    info, err := b.fileReader.GetItemInfo(itemID)
    if err != nil {
        L.Push(lua.LNil)
        return 1
    }

    // Convert to Lua table
    tbl := L.NewTable()
    tbl.RawSetString("id", lua.LNumber(info.ID))
    tbl.RawSetString("name", lua.LString(info.Name))
    tbl.RawSetString("description", lua.LString(info.Description))
    tbl.RawSetString("slots", lua.LNumber(info.Slots))

    L.Push(tbl)
    return 1
}

// === UI APIs ===

func (b *LuaBridge) luaCreateWindow(L *lua.LState) int {
    config := L.CheckTable(1)

    // Convert Lua table to WindowConfig
    cfg := luaTableToWindowConfig(config)

    window, err := b.uiFactory.CreateCustomWindow(cfg)
    if err != nil {
        L.Push(lua.LNil)
        L.Push(lua.LString(err.Error()))
        return 2
    }

    // Return window handle (userdata)
    ud := L.NewUserData()
    ud.Value = window
    L.Push(ud)
    return 1
}

// === Utility APIs ===

func (b *LuaBridge) luaLog(L *lua.LState) int {
    message := L.CheckString(1)
    log.Println("[LUA]", message)
    return 0
}

// === Script Management ===

func (b *LuaBridge) LoadScript(path string) error {
    return b.state.DoFile(path)
}

func (b *LuaBridge) ExecuteString(code string) error {
    return b.state.DoString(code)
}

// Helper functions
func tableToBytes(tbl *lua.LTable) []byte {
    // Convert Lua array table to []byte
    var data []byte
    tbl.ForEach(func(k, v lua.LValue) {
        if num, ok := v.(lua.LNumber); ok {
            data = append(data, byte(num))
        }
    })
    return data
}

func bytesToTable(L *lua.LState, data []byte) *lua.LTable {
    tbl := L.NewTable()
    for i, b := range data {
        tbl.RawSetInt(i+1, lua.LNumber(b))
    }
    return tbl
}
```

---

## Exemplo de Script Lua do Usuário

**scripts/custom_inventory_window.lua:**
```lua
-- Custom inventory window that reads item data from client files
-- and sends custom packets to server

local window = nil
local items = {}

-- Initialize
function init()
    log("Loading custom inventory window...")

    -- Create window
    window = createWindow({
        id = "custom_inventory",
        title = "Custom Inventory",
        x = 100,
        y = 100,
        width = 400,
        height = 600,
        buttons = {
            {
                id = "refresh_btn",
                text = "Refresh",
                x = 10,
                y = 10,
                width = 80,
                height = 30,
                onClick = "onRefreshClick"
            },
            {
                id = "send_btn",
                text = "Send to Server",
                x = 100,
                y = 10,
                width = 120,
                height = 30,
                onClick = "onSendClick"
            }
        }
    })

    -- Register packet handler
    onPacket(0x01EE, onInventoryPacket)  -- Example: Inventory packet

    -- Load initial data
    loadItems()
end

-- Read item data from client files
function loadItems()
    items = {}

    -- Read iteminfo.lua from client
    local itemData, err = readFile("luafiles514/lua files/datainfo/iteminfo.lua")
    if err then
        log("Error reading iteminfo: " .. err)
        return
    end

    -- Parse (simplified - real implementation would parse Lua table)
    -- For demonstration: just read item IDs 501-510
    for itemID = 501, 510 do
        local info = getItemInfo(itemID)
        if info then
            table.insert(items, info)
            log("Loaded item: " .. info.name)
        end
    end

    updateUI()
end

-- Update window UI with items
function updateUI()
    -- TODO: Update window text/sprites with item list
    window:setText("Items loaded: " .. #items)
end

-- Button click handlers
function onRefreshClick()
    log("Refresh button clicked")
    loadItems()
end

function onSendClick()
    log("Sending custom inventory data to server...")

    -- Build custom packet
    local packet = {
        0x12, 0x34,  -- Custom packet ID (example)
        #items        -- Item count
    }

    -- Add each item ID
    for _, item in ipairs(items) do
        table.insert(packet, item.id & 0xFF)
        table.insert(packet, (item.id >> 8) & 0xFF)
    end

    -- Send to server
    local success, err = sendPacket(0x1234, packet)
    if success then
        log("Packet sent successfully!")
    else
        log("Failed to send packet: " .. err)
    end
end

-- Handle incoming inventory packets
function onInventoryPacket(data)
    log("Received inventory packet from server")

    -- Parse packet (example)
    local itemCount = data[3]
    log("Server says we have " .. itemCount .. " items")

    -- Return: (modified_data, block)
    -- block = true would prevent packet from reaching Ragexe
    return data, false
end

-- Entry point
init()
```

---

## Script Loader na DLL

**dll/main.go (updated):**
```go
func onAttach() {
    allocConsole.Call()
    fmt.Println("[RagnarokUI] DLL injected successfully!")

    // Initialize components
    packetHook := network.NewPacketHook()
    fileReader := client.NewClientFileReader()
    uiFactory := ui.NewWindowFactory()

    // Initialize Lua bridge
    luaBridge := scripting.NewLuaBridge(packetHook, fileReader, uiFactory)

    // Load all scripts from scripts/ directory
    scripts, _ := filepath.Glob("scripts/*.lua")
    for _, script := range scripts {
        log.Printf("Loading script: %s", script)
        if err := luaBridge.LoadScript(script); err != nil {
            log.Printf("Error loading %s: %v", script, err)
        }
    }

    // Install hooks
    packetHook.Install()
    initializeUIHooks()
}
```

---

## Nova Estrutura de Projeto

```
ragnarok-ui-mod/
├── cmd/
│   ├── injector/
│   └── script-editor/     # NEW: GUI editor for Lua scripts
├── pkg/
│   ├── hook/
│   ├── memory/
│   ├── ui/
│   ├── config/
│   ├── network/           # NEW: Packet hooking
│   ├── client/            # NEW: File reader (GRF, data files)
│   └── scripting/         # NEW: Lua bridge
├── dll/
│   └── main.go
├── scripts/               # NEW: User Lua scripts
│   ├── custom_inventory_window.lua
│   ├── custom_stats_display.lua
│   └── utils.lua
└── configs/
    └── ui_config.json
```

---

## Dependências Adicionais

```go
// go.mod
require (
    github.com/yuin/gopher-lua v1.1.0        // Lua scripting
    github.com/Tamagoshibot/go-grf v0.1.0    // GRF file reader
    // ... existing dependencies
)
```

---

## Cronograma Atualizado

| Fase | Duração | Descrição |
|------|---------|-----------|
| 1 | 3-5 dias | Infraestrutura básica + DLL injection |
| 2 | 5-7 dias | Memory hooking + offsets |
| 3 | 5-7 dias | Manipulação de botões |
| 4 | 7-10 dias | Criação de janelas customizadas |
| 5 | **5-7 dias** | **Network packet hooking** (NOVO) |
| 6 | **5-7 dias** | **File system + GRF reader** (NOVO) |
| 7 | **3-5 dias** | **Lua bridge + APIs** (NOVO) |
| 8 | Contínuo | Testing, scripts de exemplo |

**Total: ~5-7 semanas** para sistema completo com scripting

---

## Benefícios da Abordagem com Scripting

1. ✅ **Usuários podem criar janelas sem recompilar a DLL**
2. ✅ **Hot reload de scripts** - editar enquanto jogo roda
3. ✅ **Lógica complexa** - ler arquivos, processar dados, enviar pacotes
4. ✅ **Sandboxed** - scripts não podem crashar o jogo
5. ✅ **Comunidade** - usuários podem compartilhar scripts
6. ✅ **Debugging fácil** - Lua tem ótimas ferramentas de debug

---

## Exemplo de Caso de Uso Completo

**Cenário:** Janela de "Auto-venda de itens"

```lua
-- scripts/auto_sell_items.lua

-- Lista de itens para auto-vender (lida de arquivo)
local sellList = {}

function init()
    -- Ler lista de sell_items.txt
    local data = readFile("sell_items.txt")
    for line in data:gmatch("[^\r\n]+") do
        local itemID = tonumber(line)
        table.insert(sellList, itemID)
    end

    -- Criar botão na interface
    createWindow({
        id = "auto_sell_btn",
        type = "button",
        text = "Auto Sell",
        x = 500,
        y = 50,
        onClick = "doAutoSell"
    })

    -- Hook no packet de abrir NPC shop
    onPacket(0x00C4, onShopOpen)
end

function onShopOpen(data)
    log("Shop opened, auto-selling items...")

    -- Enviar packet de venda para cada item
    for _, itemID in ipairs(sellList) do
        sendSellPacket(itemID)
    end

    return data, false  -- Don't block original packet
end

function sendSellPacket(itemID)
    local packet = buildSellPacket(itemID)
    sendPacket(0x00C9, packet)  -- Example: sell item packet
end

init()
```

---

## Conclusão

Com esta extensão, o sistema agora suporta:

✅ **Lógica dinâmica via Lua**
✅ **Envio/recepção de pacotes de rede**
✅ **Leitura de arquivos do cliente (GRF, data files)**
✅ **Hot reload de scripts**
✅ **APIs completas expostas para Lua**

Isso torna a ferramenta **infinitamente mais poderosa** do que simples modificações estáticas de UI!
