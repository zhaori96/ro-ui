# Roadmap - Sistema de UI Nativa no Ragexe

## Visão Geral

Este documento define o planejamento completo para implementar um sistema de criação de janelas **nativas dentro do engine do Ragexe**, usando os próprios recursos e classes de UI do jogo, em vez de overlays Win32.

## Estado Atual (✅ Concluído)

- ✅ Sistema de injeção via Nemo patch (funciona em Windows/Wine/Proton)
- ✅ Hook system básico (inline hooks em C)
- ✅ Pattern scanning para descoberta de funções
- ✅ Janela overlay Win32 de proof-of-concept
- ✅ Logging em arquivo
- ✅ Build cross-platform (MinGW + Go)

## Objetivo Final

Criar um sistema que permita:

1. **Instanciar classes nativas do Ragexe** (UIWindow, UIButton, etc.)
2. **Usar recursos visuais do jogo** (bitmaps, sprites de interface)
3. **Integrar completamente com o engine** (z-order, input, renderização)
4. **Expor API Lua** para criação dinâmica de UI
5. **Hot-reload de scripts** sem reiniciar o jogo

---

# Estágios de Desenvolvimento

## 📋 Estágio 1: Engenharia Reversa Profunda ✅ COMPLETO (2025-10-05)

### Objetivo
Mapear completamente as estruturas de dados e funções do sistema de UI do Ragexe.

### Status: ✅ 100% COMPLETO

### Tarefas

#### 1.1 Mapeamento de Estruturas (1 semana) ✅

**Ferramentas:** Cheat Engine, ReClass.NET, x64dbg

**Atividades:**
- [x] **UIWindow - Estrutura base** ✅
  - [x] Identificar todos os campos (vtable, x, y, width, height, visible, window_id)
  - [x] Determinar offset exato de cada campo (validados dinamicamente)
  - [x] Documentar tamanho estimado (~200+ bytes)
  - [ ] Mapear métodos virtuais (vtable) - não crítico para POC

- [x] **UIButton e derivadas** ✅ (análise estática)
  - [x] UIBasicButton (linha 178925)
  - [x] UIBitmapButton (linha 178949)
  - [x] UISpriteButton (linha 179456)
  - [x] Campos específicos mapeados
  - [ ] Callbacks de eventos - próxima fase

- [x] **UIWindowMgr - Gerenciador global** ✅
  - [x] Localizar instância global: Ragexe.exe+AE87C8 (0x00AE87C8)
  - [x] Funções AddWindow (0x0062B6C0) e RemoveWindow (0x0062DD50)
  - [ ] Estruturas internas (z-order, focus) - não crítico para POC

**Deliverables:** ✅ COMPLETOS
- ✅ `analysis/structures/UIWindow.h` - Estrutura completa com offsets validados
- ✅ `analysis/structures/UISkillListWnd.h` - Exemplo de derivada
- ✅ `analysis/offsets.json` - Todos os offsets principais mapeados (status: COMPLETED 100%)
- ✅ `analysis/STAGE1_PROGRESS.md` - Documentação completa de descobertas

**Metodologia:**
```
1. Iniciar o jogo com depurador anexado
2. Abrir janela conhecida (ex: inventário)
3. Procurar por valores conhecidos (coordenadas, tamanho)
4. Seguir ponteiros até encontrar objeto
5. Mapear campos usando ReClass.NET
6. Validar modificando valores em runtime
7. Documentar tudo
```

---

#### 1.2 Descoberta de Funções (1 semana) ✅

**Ferramentas:** Ghidra, Cheat Engine, x64dbg, Assembly Analysis

**Atividades:**
- [x] **Construtores** ✅
  - [x] `UIWindow::UIWindow()` - Confirmado (linha 1120452)
  - [x] `UIBitmapButton::UIBitmapButton()` - Confirmado (linha 178949)
  - [x] `UISkillListWnd::UISkillListWnd()` - Confirmado (linha 345242)
  - [x] Calling conventions documentadas

- [x] **Métodos de UIWindowMgr** ✅
  - [x] `AddWindow` - 0x0062B6C0 (confirmado via assembly)
  - [x] `RemoveWindow` - 0x0062DD50 (confirmado via assembly)
  - [ ] `BringToFront/SendToBack` - não críticos para POC

- [x] **Funções auxiliares** ✅
  - [x] `UpdatePosition` - 0x00AFFFC0 (descoberto via Cheat Engine)
  - [x] `InitializeVisible` - 0x00635A2D
  - `SetTexture(const char* path)`

- [ ] **Renderização**
  - `Render()` - Método virtual de renderização
  - `Update()` - Atualização lógica

- [ ] **Carregamento de Assets**
  - `LoadBitmap(const char* path)`
  - `LoadSprite(const char* path)`
  - `LoadTextureFromGRF(const char* grf, const char* internal_path)`

**Deliverables:**
- `analysis/functions.md` - Lista de funções com assinaturas
- `analysis/calling_conventions.md` - Documentação de convenções
- `analysis/vtables.txt` - Mapeamento completo de vtables

**Metodologia:**
```
1. Usar Ghidra para análise estática
2. Identificar padrões de código (prólogo/epílogo de funções)
3. Seguir chamadas a partir de pontos conhecidos
4. Validar com breakpoints em x64dbg
5. Documentar assinatura e comportamento
```

---

#### 1.3 Pattern Scanning (3-4 dias)

**Objetivo:** Criar assinaturas byte-level para encontrar funções mesmo após updates do cliente.

**Atividades:**
- [ ] Criar patterns para construtores
- [ ] Criar patterns para UIWindowMgr::AddWindow
- [ ] Criar patterns para funções de renderização
- [ ] Validar patterns em diferentes versões do Ragexe (se disponível)

**Deliverables:**
- `pkg/ragexe/patterns.go` - Código de pattern scanning
- `configs/patterns.json` - Database de patterns

**Exemplo de Pattern:**
```json
{
  "UIWindow_Constructor": {
    "pattern": "55 8B EC 83 EC ? 56 8B F1 89 75 ? C7 45 ? FF FF FF FF",
    "mask": "xxxxx?xxxx??xx??xxxx",
    "offset": 0,
    "description": "UIWindow constructor"
  }
}
```

---

## 🔧 Estágio 2: Wrapper C/C++ para Classes Ragexe (1-2 semanas)

### Objetivo
Criar wrappers em C que permitem instanciar e manipular objetos do Ragexe de forma segura.

### Tarefas

#### 2.1 Sistema de Alocação de Objetos (3-4 dias)

**Atividades:**
- [ ] Implementar alocador de memória compatível com heap do Ragexe
- [ ] Criar função para alocar estruturas UI
- [ ] Gerenciar ciclo de vida (construct/destruct)

**Código:**
```c
// pkg/ragexe/allocator.c

typedef void* (*RagexeMalloc)(size_t size);
typedef void (*RagexeFree)(void* ptr);

static RagexeMalloc ragexe_malloc = NULL;
static RagexeFree ragexe_free = NULL;

// Inicializar com endereços do Ragexe
void init_ragexe_allocator(void* base_addr) {
    ragexe_malloc = (RagexeMalloc)(base_addr + OFFSET_MALLOC);
    ragexe_free = (RagexeFree)(base_addr + OFFSET_FREE);
}

// Alocar objeto UI
void* allocate_ui_object(size_t size) {
    return ragexe_malloc(size);
}
```

---

#### 2.2 Wrappers de UIWindow (4-5 dias)

**Atividades:**
- [ ] Wrapper para construtor
- [ ] Wrappers para setters/getters
- [ ] Wrapper para destrutor
- [ ] Testes de criação/destruição

**Código:**
```c
// pkg/ragexe/ui_window.c

typedef void* (*UIWindowCtor)(void* obj, uint8_t param);
static UIWindowCtor uiwindow_ctor = NULL;

// Estrutura mapeada
typedef struct {
    void* vtable;
    // ... campos conforme mapeamento
    int x;          // offset 0x30
    int y;          // offset 0x34
    int width;      // offset 0x38
    int height;     // offset 0x40
    // ...
} UIWindow;

// Criar nova janela
UIWindow* create_ui_window() {
    void* obj = allocate_ui_object(sizeof(UIWindow));
    if (!obj) return NULL;

    // Chamar construtor nativo
    uiwindow_ctor(obj, 0);

    return (UIWindow*)obj;
}

// Configurar posição
void set_window_position(UIWindow* wnd, int x, int y) {
    if (!wnd) return;
    wnd->x = x;
    wnd->y = y;
}

// Configurar tamanho
void set_window_size(UIWindow* wnd, int w, int h) {
    if (!wnd) return;
    wnd->width = w;
    wnd->height = h;
}
```

---

#### 2.3 Wrappers de UIButton (4-5 dias)

**Atividades:**
- [ ] Wrapper UIBitmapButton
- [ ] Wrapper UISpriteButton
- [ ] Sistema de callbacks para onClick
- [ ] Testes de criação e eventos

**Código:**
```c
// pkg/ragexe/ui_button.c

typedef struct {
    void* vtable;
    // ... campos base de UIButton
    char bitmap_path[256];  // offset descoberto
    void (*onclick_callback)(void* btn, void* userdata);
    // ...
} UIBitmapButton;

UIBitmapButton* create_bitmap_button(const char* bitmap_path) {
    void* obj = allocate_ui_object(sizeof(UIBitmapButton));

    // Chamar construtor
    typedef void* (*BitmapButtonCtor)(void*);
    BitmapButtonCtor ctor = (BitmapButtonCtor)(base_addr + OFFSET_BITMAPBUTTON_CTOR);
    ctor(obj);

    UIBitmapButton* btn = (UIBitmapButton*)obj;

    // Configurar bitmap
    set_button_bitmap(btn, bitmap_path);

    return btn;
}

void set_button_bitmap(UIBitmapButton* btn, const char* path) {
    // Chamar função nativa de SetTexture
    typedef void (*SetTexFunc)(void*, const char*);
    SetTexFunc set_tex = (SetTexFunc)(base_addr + OFFSET_SETTEXTURE);
    set_tex(btn, path);
}
```

---

#### 2.4 Wrapper de UIWindowMgr (3-4 dias)

**Atividades:**
- [ ] Localizar instância global
- [ ] Wrapper para AddWindow
- [ ] Wrapper para RemoveWindow
- [ ] Wrapper para controle de z-order

**Código:**
```c
// pkg/ragexe/ui_window_mgr.c

// Instância global (endereço descoberto na fase 1)
#define UIWINDOWMGR_INSTANCE_ADDR 0x????????

typedef struct {
    void* vtable;
    void* window_list;  // std::list ou similar
    // ... outros campos
} UIWindowMgr;

UIWindowMgr* get_window_manager() {
    return *(UIWindowMgr**)(base_addr + UIWINDOWMGR_INSTANCE_ADDR);
}

void add_window_to_manager(UIWindow* wnd) {
    UIWindowMgr* mgr = get_window_manager();

    // Chamar método nativo AddWindow
    typedef void (*AddWindowFunc)(UIWindowMgr*, UIWindow*);
    AddWindowFunc add_wnd = (AddWindowFunc)(base_addr + OFFSET_ADDWINDOW);

    add_wnd(mgr, wnd);

    log_msg("[ui] Window added to manager: 0x%p\n", wnd);
}
```

---

## 🎨 Estágio 3: Sistema de Assets (1 semana)

### Objetivo
Implementar carregamento de bitmaps, sprites e texturas usando as funções nativas do Ragexe.

### Tarefas

#### 3.1 Carregamento de Bitmaps (2-3 dias)

**Atividades:**
- [ ] Descobrir função de LoadBitmap do Ragexe
- [ ] Wrapper para carregar `.bmp` do diretório do jogo
- [ ] Cache de bitmaps carregados
- [ ] Testes com bitmaps do jogo

**Código:**
```c
// pkg/ragexe/assets.c

typedef void* (*LoadBitmapFunc)(const char* path);
static LoadBitmapFunc load_bitmap_native = NULL;

void* load_game_bitmap(const char* relative_path) {
    if (!load_bitmap_native) {
        load_bitmap_native = (LoadBitmapFunc)(base_addr + OFFSET_LOADBITMAP);
    }

    log_msg("[assets] Loading bitmap: %s\n", relative_path);
    void* bitmap = load_bitmap_native(relative_path);

    if (bitmap) {
        log_msg("[assets] Bitmap loaded successfully: 0x%p\n", bitmap);
    } else {
        log_msg("[assets] Failed to load bitmap: %s\n", relative_path);
    }

    return bitmap;
}
```

---

#### 3.2 Leitura de GRF (3-4 dias)

**Atividades:**
- [ ] Descobrir funções de acesso ao GRF do Ragexe
- [ ] Wrapper para ler arquivos internos do GRF
- [ ] Extrair sprites de interface
- [ ] Documentar estrutura de assets no GRF

**Código:**
```c
typedef void* (*LoadFromGRFFunc)(const char* grf_path, const char* internal_path);

void* load_sprite_from_grf(const char* sprite_path) {
    LoadFromGRFFunc load_grf = (LoadFromGRFFunc)(base_addr + OFFSET_LOADGRF);
    return load_grf("data.grf", sprite_path);
}
```

---

## 🧪 Estágio 4: Proof of Concept - Primeira Janela Nativa (1 semana)

### Objetivo
Criar a primeira janela completamente nativa usando o sistema desenvolvido.

### Tarefas

#### 4.1 Implementação (4-5 dias)

**Atividades:**
- [ ] Criar janela simples com título
- [ ] Adicionar background usando bitmap do jogo
- [ ] Adicionar 1 botão funcional
- [ ] Registrar no UIWindowMgr
- [ ] Validar renderização no jogo

**Código:**
```c
// test/native_window_poc.c

void create_test_window() {
    log_msg("[poc] Creating native test window...\n");

    // 1. Criar janela
    UIWindow* wnd = create_ui_window();
    set_window_position(wnd, 100, 100);
    set_window_size(wnd, 300, 200);

    // 2. Carregar background do jogo
    void* bg = load_game_bitmap("interface/basic_interface/win_msgbox1.bmp");
    set_window_background(wnd, bg);

    // 3. Criar botão
    UIBitmapButton* btn = create_bitmap_button("interface/button/bt_ok.bmp");
    set_button_position(btn, 100, 150);
    set_button_size(btn, 80, 30);
    set_button_onclick(btn, on_test_button_click, NULL);

    // 4. Adicionar botão à janela
    add_child_to_window(wnd, btn);

    // 5. Registrar no gerenciador
    add_window_to_manager(wnd);

    log_msg("[poc] Native window created successfully!\n");
}

void on_test_button_click(void* btn, void* userdata) {
    log_msg("[poc] Button clicked!\n");
    // TODO: Executar ação
}
```

---

#### 4.2 Testes e Validação (2-3 dias)

**Atividades:**
- [ ] Testar abertura/fechamento da janela
- [ ] Validar renderização correta
- [ ] Testar interação com mouse
- [ ] Verificar z-order (sobrepõe janelas do jogo?)
- [ ] Testar movimentação (drag da janela)
- [ ] Documentar bugs encontrados

---

## 🔌 Estágio 5: Bridge Go ↔ C (1 semana)

### Objetivo
Criar interface em Go que chama as funções C via CGO.

### Tarefas

#### 5.1 Bindings CGO (3-4 dias)

**Atividades:**
- [ ] Criar bindings para todas as funções C
- [ ] Tipos Go que mapeiam estruturas C
- [ ] Sistema de callbacks (Go → C)
- [ ] Gerenciamento de memória (finalizers)

**Código:**
```go
// pkg/ragexe/window.go

/*
#include "ui_window.h"
#include "ui_button.h"
#include "ui_window_mgr.h"
*/
import "C"
import "unsafe"

type Window struct {
    ptr *C.UIWindow
}

func NewWindow() *Window {
    ptr := C.create_ui_window()
    if ptr == nil {
        return nil
    }

    wnd := &Window{ptr: ptr}
    runtime.SetFinalizer(wnd, (*Window).Destroy)
    return wnd
}

func (w *Window) SetPosition(x, y int) {
    C.set_window_position(w.ptr, C.int(x), C.int(y))
}

func (w *Window) SetSize(width, height int) {
    C.set_window_size(w.ptr, C.int(width), C.int(height))
}

func (w *Window) Show() {
    C.add_window_to_manager(w.ptr)
}

func (w *Window) Destroy() {
    if w.ptr != nil {
        C.remove_window_from_manager(w.ptr)
        C.destroy_ui_window(w.ptr)
        w.ptr = nil
    }
}
```

---

#### 5.2 API Go de Alto Nível (2-3 dias)

**Atividades:**
- [ ] API fluente para criação de janelas
- [ ] Sistema de eventos (callbacks Go)
- [ ] Builder pattern para UI

**Código:**
```go
// pkg/ui/builder.go

type WindowBuilder struct {
    x, y, width, height int
    title string
    background string
    buttons []*ButtonConfig
}

func NewWindowBuilder() *WindowBuilder {
    return &WindowBuilder{
        x: 100, y: 100,
        width: 300, height: 200,
    }
}

func (b *WindowBuilder) Position(x, y int) *WindowBuilder {
    b.x, b.y = x, y
    return b
}

func (b *WindowBuilder) Size(w, h int) *WindowBuilder {
    b.width, b.height = w, h
    return b
}

func (b *WindowBuilder) Title(title string) *WindowBuilder {
    b.title = title
    return b
}

func (b *WindowBuilder) Background(path string) *WindowBuilder {
    b.background = path
    return b
}

func (b *WindowBuilder) AddButton(btn *ButtonConfig) *WindowBuilder {
    b.buttons = append(b.buttons, btn)
    return b
}

func (b *WindowBuilder) Build() (*Window, error) {
    wnd := ragexe.NewWindow()
    wnd.SetPosition(b.x, b.y)
    wnd.SetSize(b.width, b.height)

    if b.background != "" {
        wnd.SetBackground(b.background)
    }

    for _, btnCfg := range b.buttons {
        btn := ragexe.NewBitmapButton(btnCfg.Bitmap)
        btn.SetPosition(btnCfg.X, btnCfg.Y)
        btn.SetOnClick(btnCfg.OnClick)
        wnd.AddChild(btn)
    }

    return wnd, nil
}
```

---

## 🌙 Estágio 6: Lua Scripting Engine (2 semanas)

### Objetivo
Expor API de criação de UI para scripts Lua.

### Tarefas

#### 6.1 Lua Bridge (1 semana)

**Atividades:**
- [ ] Integrar gopher-lua
- [ ] Registrar funções de criação de UI
- [ ] Sistema de callbacks Lua → Go → C
- [ ] Gerenciamento de objetos criados via Lua

**Código:**
```go
// pkg/scripting/ui_api.go

func RegisterUIAPI(L *lua.LState) {
    // Criar tabela global "UI"
    uiTable := L.NewTable()

    // UI.createWindow(config)
    L.SetField(uiTable, "createWindow", L.NewFunction(luaCreateWindow))

    // UI.createButton(config)
    L.SetField(uiTable, "createButton", L.NewFunction(luaCreateButton))

    L.SetGlobal("UI", uiTable)
}

func luaCreateWindow(L *lua.LState) int {
    config := L.CheckTable(1)

    x := getTableInt(L, config, "x", 100)
    y := getTableInt(L, config, "y", 100)
    width := getTableInt(L, config, "width", 300)
    height := getTableInt(L, config, "height", 200)
    background := getTableString(L, config, "background", "")

    // Criar janela
    wnd, err := NewWindowBuilder().
        Position(x, y).
        Size(width, height).
        Background(background).
        Build()

    if err != nil {
        L.Push(lua.LNil)
        L.Push(lua.LString(err.Error()))
        return 2
    }

    // Retornar userdata
    ud := L.NewUserData()
    ud.Value = wnd
    L.Push(ud)
    return 1
}
```

---

#### 6.2 Script Loader (3-4 dias)

**Atividades:**
- [ ] Carregador de scripts do diretório
- [ ] Hot-reload (detectar mudanças em arquivos)
- [ ] Sistema de módulos Lua
- [ ] Error handling robusto

**Código:**
```go
// pkg/scripting/loader.go

type ScriptLoader struct {
    state *lua.LState
    scripts map[string]*ScriptInfo
    watcher *fsnotify.Watcher
}

func (l *ScriptLoader) LoadScript(path string) error {
    log.Printf("[lua] Loading script: %s", path)

    if err := l.state.DoFile(path); err != nil {
        return fmt.Errorf("failed to load %s: %w", path, err)
    }

    l.scripts[path] = &ScriptInfo{
        Path: path,
        LoadedAt: time.Now(),
    }

    return nil
}

func (l *ScriptLoader) ReloadScript(path string) error {
    log.Printf("[lua] Reloading script: %s", path)

    // Limpar estado anterior (se necessário)
    // ...

    return l.LoadScript(path)
}

func (l *ScriptLoader) WatchForChanges() {
    go func() {
        for {
            select {
            case event := <-l.watcher.Events:
                if event.Op&fsnotify.Write == fsnotify.Write {
                    l.ReloadScript(event.Name)
                }
            }
        }
    }()
}
```

---

#### 6.3 Scripts de Exemplo (2-3 dias)

**Atividades:**
- [ ] Script de janela de inventário customizada
- [ ] Script de janela de status
- [ ] Script de menu customizado
- [ ] Documentação de API Lua

**Código Lua:**
```lua
-- scripts/custom_inventory.lua

local window = nil

function init()
    window = UI.createWindow({
        x = 50,
        y = 50,
        width = 400,
        height = 600,
        background = "interface/basic_interface/win_item.bmp"
    })

    -- Botão de refresh
    local refreshBtn = UI.createButton({
        type = "bitmap",
        bitmap = "interface/button/bt_refresh.bmp",
        x = 10,
        y = 10,
        width = 80,
        height = 30,
        onClick = onRefreshClick
    })

    window:addChild(refreshBtn)
    window:show()

    log("Custom inventory window initialized")
end

function onRefreshClick()
    log("Refresh button clicked!")
    -- TODO: Refresh inventory logic
end

-- Entry point
init()
```

---

## 🌐 Estágio 7: Network Hooks (2 semanas)

### Objetivo
Interceptar pacotes de rede para integrar UI com servidor.

### Tarefas

#### 7.1 Descoberta de Funções de Rede (1 semana)

**Atividades:**
- [ ] Localizar funções de send/recv
- [ ] Mapear estrutura de pacotes
- [ ] Documentar packet IDs relevantes
- [ ] Criar database de packets

---

#### 7.2 Hook System (1 semana)

**Atividades:**
- [ ] Hook em send packet
- [ ] Hook em recv packet
- [ ] Sistema de filtros (permitir/bloquear)
- [ ] Expor para Lua

**Código Lua:**
```lua
-- Hook em packet de inventário
Network.onPacket(0x01EE, function(data)
    log("Inventory packet received")
    -- Atualizar UI customizada
    updateCustomInventory(data)
    -- Retornar: (modified_data, block)
    return data, false
end)

-- Enviar packet customizado
Network.sendPacket(0x1234, {
    0x34, 0x12,  -- Packet ID
    0x10, 0x00,  -- Length
    -- ... data
})
```

---

## 📦 Estágio 8: Client Files (1 semana)

### Objetivo
Ler arquivos de dados do cliente (GRF, Lua tables).

### Tarefas

#### 8.1 GRF Reader (4-5 dias)

**Atividades:**
- [ ] Usar funções nativas do Ragexe para ler GRF
- [ ] Expor para Go/Lua
- [ ] Cache de arquivos lidos

---

#### 8.2 Lua Table Parser (2-3 dias)

**Atividades:**
- [ ] Parser para iteminfo.lua
- [ ] Parser para outros data files
- [ ] API para acessar info de itens/monstros

**Código Lua:**
```lua
local itemInfo = ClientFiles.getItemInfo(501)
print("Item name:", itemInfo.name)
print("Description:", itemInfo.description)
```

---

## 🧹 Estágio 9: Polish & Otimização (1-2 semanas)

### Objetivo
Refinar sistema, otimizar performance, corrigir bugs.

### Tarefas

- [ ] Profiling de performance
- [ ] Otimização de memória
- [ ] Corrigir memory leaks
- [ ] Estabilidade (testes extensivos)
- [ ] Documentação completa
- [ ] Vídeos demonstrativos
- [ ] Scripts de exemplo polidos

---

## 📚 Estágio 10: Documentação & Release (1 semana)

### Objetivo
Preparar para release público.

### Tarefas

- [ ] Documentação de API completa
- [ ] Guia de instalação
- [ ] Guia de desenvolvimento de scripts
- [ ] Exemplos práticos
- [ ] FAQ
- [ ] Video tutorial
- [ ] Release no GitHub

---

## 📊 Resumo de Timeline

| Estágio | Duração | Descrição |
|---------|---------|-----------|
| 1 | 2-3 semanas | Engenharia reversa profunda |
| 2 | 1-2 semanas | Wrappers C para classes Ragexe |
| 3 | 1 semana | Sistema de assets |
| 4 | 1 semana | Proof of concept - primeira janela nativa |
| 5 | 1 semana | Bridge Go ↔ C |
| 6 | 2 semanas | Lua scripting engine |
| 7 | 2 semanas | Network hooks |
| 8 | 1 semana | Client files |
| 9 | 1-2 semanas | Polish & otimização |
| 10 | 1 semana | Documentação & release |

**Total: 12-17 semanas (3-4 meses)**

---

## 🎯 Milestones Principais

### Milestone 1: Estruturas Mapeadas (Fim Estágio 1)
- ✓ Todas as estruturas de UI documentadas
- ✓ Offsets validados
- ✓ Funções principais identificadas

### Milestone 2: Primeira Janela Nativa (Fim Estágio 4)
- ✓ Janela criada usando classes do Ragexe
- ✓ Renderizada pelo engine do jogo
- ✓ Interação funcional

### Milestone 3: API Go Funcional (Fim Estágio 5)
- ✓ API Go de alto nível
- ✓ Integração C ↔ Go estável
- ✓ Exemplos em Go funcionando

### Milestone 4: Lua Scripting (Fim Estágio 6)
- ✓ Scripts Lua podem criar UI
- ✓ Hot-reload funcionando
- ✓ Exemplos práticos

### Milestone 5: Sistema Completo (Fim Estágio 8)
- ✓ UI + Network + Files integrados
- ✓ Scripts complexos funcionando
- ✓ Sistema estável

### Milestone 6: Release (Fim Estágio 10)
- ✓ Documentação completa
- ✓ Release público
- ✓ Comunidade pode contribuir

---

## 🛠️ Ferramentas Necessárias

### Desenvolvimento
- MinGW (i686-w64-mingw32-gcc)
- Go 1.23+
- Make

### Reverse Engineering
- **Cheat Engine** - Busca de valores em memória
- **ReClass.NET** - Mapeamento de estruturas
- **x64dbg** - Debugging dinâmico
- **IDA Pro / Ghidra** - Análise estática
- **PE Explorer** - Inspeção de PE headers

### Testing
- Ragexe.exe (cliente 2024-10-02)
- Servidor local de testes (rAthena/Hercules)

---

## 📝 Notas Importantes

### Compatibilidade de Versões
- Este roadmap é baseado no cliente 2024-10-02
- Offsets mudarão em updates do cliente
- Sistema de pattern scanning mitiga isso parcialmente
- Pode ser necessário re-mapear após updates

### Segurança
- Modificações podem violar ToS de alguns servidores
- Use apenas em servidores privados ou com permissão
- Não use para trapaça/exploits

### Performance
- Chamadas Go ↔ C ↔ Ragexe têm overhead
- Cachear resultados quando possível
- Evitar criar/destruir objetos UI repetidamente

### Debugging
- Manter logging detalhado
- Usar builds separadas (debug/release)
- Testar em ambiente isolado primeiro

---

## 🤝 Contribuição

Este é um projeto de engenharia reversa complexo. Contribuições são bem-vindas em:

- Mapeamento de estruturas adicionais
- Descoberta de novas funções
- Otimizações de performance
- Scripts Lua de exemplo
- Documentação
- Testes em diferentes versões do cliente

---

## 📄 Licença

MIT

---

## ✍️ Autor

Nicolas Leonardo - nleonascimento96@gmail.com

**Última atualização:** 2025-10-04
