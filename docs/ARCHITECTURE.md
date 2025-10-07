# Arquitetura - ro-ui

## Visão Geral

**ro-ui** é um framework para criar interfaces customizadas no Ragnarok Online usando as **classes nativas do engine** (UIWindow, UIButton, etc.) através de injeção de DLL e scripting Lua.

## Arquitetura de Alto Nível

```
┌───────────────────────────────────────────────────────────────┐
│                    Ragexe.exe (Game Process)                   │
│  ┌─────────────────────────────────────────────────────────┐  │
│  │  Classes Nativas do Ragexe                              │  │
│  │  - UIWindow, UIButton, UIWindowMgr                      │  │
│  │  - DirectDraw rendering                                 │  │
│  │  - GRF/asset loading                                    │  │
│  │  - Network send/recv                                    │  │
│  └────────────────────┬────────────────────────────────────┘  │
│                       │ Chamadas diretas                       │
│  ┌────────────────────▼────────────────────────────────────┐  │
│  │              ro-ui.dll (Injected)                       │  │
│  │  ┌──────────────────────────────────────────────────┐  │  │
│  │  │  C Wrappers                                      │  │  │
│  │  │  - create_ui_window()                            │  │  │
│  │  │  - create_bitmap_button()                        │  │  │
│  │  │  - add_window_to_manager()                       │  │  │
│  │  └─────────────────┬────────────────────────────────┘  │  │
│  │                    │ CGO                                 │  │
│  │  ┌─────────────────▼────────────────────────────────┐  │  │
│  │  │  Go API                                           │  │  │
│  │  │  - High-level UI builder                         │  │  │
│  │  │  - Memory management                             │  │  │
│  │  └─────────────────┬────────────────────────────────┘  │  │
│  │                    │ Lua Bridge                         │  │
│  │  ┌─────────────────▼────────────────────────────────┐  │  │
│  │  │  Lua Scripting (gopher-lua)                      │  │  │
│  │  │  - User scripts                                   │  │  │
│  │  │  - Hot-reload                                     │  │  │
│  │  └──────────────────────────────────────────────────┘  │  │
│  └─────────────────────────────────────────────────────────┘  │
└───────────────────────────────────────────────────────────────┘
         ▲                    ▲                    ▲
         │                    │                    │
    ┌────┴────┐      ┌────────┴────────┐    ┌─────┴──────┐
    │ Scripts │      │  Game Assets    │    │   Server   │
    │ (*.lua) │      │  (GRF, bitmaps) │    │  (Packets) │
    └─────────┘      └─────────────────┘    └────────────┘
```

## Camadas do Sistema

### Camada 1: Engine Nativo do Ragexe (C++)

**Componentes:**
- `UIWindow` - Classe base de janelas
- `UIButton` e derivadas (UIBitmapButton, UISpriteButton, etc.)
- `UIWindowMgr` - Gerenciador singleton de janelas
- DirectDraw - Renderização
- Asset loaders - Bitmaps, sprites, GRF

**Responsabilidades:**
- Renderizar UI na tela
- Processar eventos de mouse/teclado
- Gerenciar z-order e focus
- Carregar recursos visuais

### Camada 2: C Wrappers

**Arquivo:** `cmd/dll-wrapper/wrapper.c`

**Funções principais:**
```c
UIWindow* create_ui_window();
void set_window_position(UIWindow* wnd, int x, int y);
void set_window_size(UIWindow* wnd, int w, int h);
void add_window_to_manager(UIWindow* wnd);

UIBitmapButton* create_bitmap_button(const char* bitmap_path);
void set_button_onclick(UIBitmapButton* btn, void (*callback)());

void* load_game_bitmap(const char* path);
```

**Responsabilidades:**
- Chamar construtores nativos do Ragexe
- Manipular estruturas C++ do game
- Gerenciar callbacks
- Alocar/desalocar memória

### Camada 3: Go API

**Packages:**
- `pkg/ragexe/` - Bindings CGO para wrappers C
- `pkg/ui/` - API de alto nível para UI

**Exemplo:**
```go
// pkg/ui/builder.go
wnd, err := NewWindowBuilder().
    Position(100, 100).
    Size(400, 600).
    Background("interface/basic_interface/win_item.bmp").
    AddButton(&ButtonConfig{
        Bitmap: "interface/button/bt_ok.bmp",
        X: 10, Y: 10,
        OnClick: func() { log.Println("Clicked!") },
    }).
    Build()

wnd.Show()
```

**Responsabilidades:**
- API fluente e idiomática em Go
- Gerenciamento de memória (finalizers)
- Conversão de tipos
- Error handling

### Camada 4: Lua Scripting

**Engine:** gopher-lua

**API exposta:**
```lua
-- UI
local window = UI.createWindow({
    x = 100, y = 100,
    width = 400, height = 600,
    background = "interface/basic_interface/win_item.bmp"
})

local button = UI.createButton({
    bitmap = "interface/button/bt_ok.bmp",
    x = 10, y = 10,
    onClick = function() print("Clicked!") end
})

window:addChild(button)
window:show()

-- Network (futuro)
Network.onPacket(0x01EE, function(data)
    print("Inventory packet received")
    return data, false -- (modified_data, block)
end)

-- Files (futuro)
local itemInfo = ClientFiles.getItemInfo(501)
print(itemInfo.name)
```

**Responsabilidades:**
- Executar scripts de usuário
- Hot-reload
- Sandboxing
- Event handling

## Estrutura de Diretórios

```
ro-ui/
├── cmd/
│   ├── dll/              # DLL em Go (versão antiga)
│   └── dll-wrapper/      # DLL em C (ATUAL)
│       ├── wrapper.c     # Wrappers + Hook system
│       └── ro-ui.dll     # DLL compilada
│
├── pkg/                  # Pacotes Go (futuro)
│   ├── ragexe/          # CGO bindings
│   │   ├── window.go
│   │   ├── button.go
│   │   └── manager.go
│   │
│   ├── ui/              # API alto nível
│   │   └── builder.go
│   │
│   ├── scripting/       # Lua bridge
│   │   ├── bridge.go
│   │   └── api.go
│   │
│   ├── network/         # Network hooks (futuro)
│   └── client/          # File reading (futuro)
│
├── scripts/             # Scripts Lua de usuário
│   └── example.lua
│
├── analysis/            # Engenharia reversa
│   ├── structures/      # Estruturas mapeadas
│   ├── offsets.json     # Database de offsets
│   └── patterns.json    # Pattern scanning
│
└── docs/                # Documentação
```

## Fluxo de Dados

### Exemplo: Criar Janela Nativa via Lua

```
1. Script Lua executa:
   UI.createWindow({x=100, y=100, ...})

2. Lua bridge (Go) recebe chamada:
   luaCreateWindow(L *lua.LState)

3. Go API constrói objeto:
   NewWindowBuilder().Position(100,100).Build()

4. CGO chama wrapper C:
   C.create_ui_window()

5. Wrapper C chama construtor nativo:
   UIWindowCtor ctor = (baseAddr + OFFSET_CTOR)
   void* obj = ragexe_malloc(sizeof(UIWindow))
   ctor(obj, 0)

6. Wrapper C registra no gerenciador:
   UIWindowMgr* mgr = get_window_manager()
   AddWindowFunc add = (baseAddr + OFFSET_ADD)
   add(mgr, obj)

7. Engine do Ragexe renderiza janela:
   UIWindow::Render() chamado a cada frame
   DirectDraw desenha na tela
```

### Exemplo: Evento de Click

```
1. Usuário clica na janela/botão

2. WndProc do Ragexe processa WM_LBUTTONDOWN

3. UIWindowMgr despacha para janela correta

4. UIButton::OnClick() chamado

5. Wrapper C detecta callback registrado

6. Chama função Go via CGO

7. Go executa callback Lua

8. Script Lua processa evento
```

## Componentes-Chave

### Hook System

**Arquivo:** `wrapper.c` (linhas 8-155)

**Funcionalidades:**
- Inline hooks (JMP injection)
- Trampoline para preservar função original
- Gerenciamento de proteção de memória
- Suporte até 64 hooks simultâneos

**Exemplo de uso:**
```c
// Hook em PeekMessageA para processar mensagens da UI
create_hook(PeekMessageA, hooked_PeekMessageA, &original_PeekMessageA);
enable_hook(PeekMessageA);
```

### Pattern Scanning

**Arquivo:** `wrapper.c` (linhas 160-203)

**Propósito:** Encontrar funções mesmo após updates do cliente

**Exemplo:**
```c
void* base;
size_t size;
get_module_info("Ragexe.exe", &base, &size);

// Pattern: "55 8B EC 83 EC ?? 8B F1"
void* ctor = find_pattern(base, size, pattern, mask);
```

### Memory Management

**Alocação:**
- Usar heap do próprio Ragexe (`ragexe_malloc`)
- Evitar misturar com malloc/new do sistema

**Lifetime:**
- Objetos UI gerenciados pelo UIWindowMgr
- Go finalizers para cleanup automático

## Estado Atual

### ✅ Implementado
- Sistema de hooks inline
- Pattern scanning
- Janela overlay Win32 (POC)
- Build cross-platform
- Injeção via Nemo patch

### 🚧 Em Desenvolvimento
- Estágio 1: Mapeamento de estruturas (UIWindow, UIButton, UIWindowMgr)

### 📋 Planejado
- Wrappers C completos
- API Go
- Lua scripting
- Network hooks
- Client file reading

Ver [ROADMAP_NATIVE_UI.md](ROADMAP_NATIVE_UI.md) para detalhes.

## Considerações de Performance

### Overhead de Chamadas

```
Lua → Go → CGO → C → Ragexe (C++)
```

**Otimizações:**
- Cachear objetos criados
- Evitar criar/destruir UI repetidamente
- Batch operations quando possível

### Memory Safety

- Validar ponteiros antes de acessar
- Use VirtualProtect antes de escrever
- Finalizers Go para cleanup

## Segurança

### Sandboxing Lua
- Scripts não podem executar comandos do sistema
- Acesso limitado a arquivos (read-only)
- Não pode crashar o processo principal

### Anti-Cheat
- DLL não modifica lógica do jogo
- Apenas UI customizada
- Não intercepta packets (por padrão)

⚠️ Mesmo assim, pode violar ToS de alguns servidores.

## Debugging

### Logs

**C:**
```c
log_msg("[tag] Message: %s\n", value);
```

**Go:**
```go
log.Printf("[tag] Message: %s", value)
```

**Lua:**
```lua
log("Message")
```

Todos logs vão para `ro-ui.log`.

### Breakpoints

Use x64dbg para debugging em runtime:
```
bp <function_address>
```

## Referências

- [ROADMAP_NATIVE_UI.md](ROADMAP_NATIVE_UI.md) - Planejamento completo
- [STAGE1_QUICKSTART.md](STAGE1_QUICKSTART.md) - Guia do Estágio 1
- [../analysis/ANALISE_UI_RAGNAROK.md](../analysis/ANALISE_UI_RAGNAROK.md) - Análise do sistema de UI

---

**Última atualização:** 2025-10-04
