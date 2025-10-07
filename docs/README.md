# ro-ui

Sistema de UI customizada para Ragnarok Online usando **classes nativas do engine** através de injeção de DLL e Lua scripting.

## 🎯 Objetivo

Criar janelas e botões **nativos dentro do engine do Ragexe**, usando as próprias classes C++ do jogo (UIWindow, UIButton, UIWindowMgr), não overlays Win32.

## ✨ Funcionalidades

- ✅ Injeção de DLL via Nemo patch (Windows/Wine/Proton)
- ✅ Sistema de hooks inline
- ✅ Pattern scanning
- 🚧 Wrappers para classes nativas do Ragexe
- 🚧 API Lua para criar janelas customizadas
- 🚧 Network hooks para pacotes
- 🚧 Leitura de arquivos GRF

## 📦 Compatibilidade

| Plataforma | Status | Método |
|------------|--------|--------|
| **Windows 7+** | ✅ Funcional | Nemo patch |
| **Wine** | ✅ Funcional | Nemo patch |
| **Proton/GE-Proton** | ✅ Funcional | Nemo patch |

**Cliente testado:** Ragexe.exe 2024-10-02

## 🚀 Quick Start

### 1. Build

```bash
# Compilar DLL (requer MinGW i686)
make build-dll
```

### 2. Instalar

Veja [SOLUCAO_NEMO.md](SOLUCAO_NEMO.md) para guia completo de instalação via Nemo patch.

**Resumo:**
1. Baixe Nemo: http://nemo.herc.ws/
2. Aplique patch "Use Custom DLL"
3. Copie `ro-ui.dll` para diretório do Ragnarok
4. Inicie o jogo normalmente

## 📚 Documentação

### 🎯 Planejamento
- **[ROADMAP_NATIVE_UI.md](ROADMAP_NATIVE_UI.md)** - Roadmap completo em 10 estágios (PRINCIPAL)
- **[STAGE1_QUICKSTART.md](STAGE1_QUICKSTART.md)** - Guia prático do Estágio 1 (Engenharia Reversa)

### 📖 Arquitetura e Referências
- [ARCHITECTURE.md](ARCHITECTURE.md) - Arquitetura do sistema
- [BUILDING.md](BUILDING.md) - Instruções de build
- [SOLUCAO_NEMO.md](SOLUCAO_NEMO.md) - Instalação via Nemo patch

### 🔬 Análise Técnica
- [../analysis/ANALISE_UI_RAGNAROK.md](../analysis/ANALISE_UI_RAGNAROK.md) - Análise do sistema de UI do Ragexe
- [../analysis/PLANO_IMPLEMENTACAO.md](../analysis/PLANO_IMPLEMENTACAO.md) - Plano original (referência)
- [../analysis/ESCOPO_EXTENSAO.md](../analysis/ESCOPO_EXTENSAO.md) - Escopo com Lua (referência)

## 🗺️ Roadmap

### **Estágio Atual: 1 - Engenharia Reversa** (2-3 semanas)

Mapeamento de estruturas UIWindow, UIButton, UIWindowMgr e descoberta de funções.

📖 **Ver:** [STAGE1_QUICKSTART.md](STAGE1_QUICKSTART.md)

### Próximos Estágios

| Estágio | Duração | Descrição |
|---------|---------|-----------|
| 2 | 1-2 sem | Wrappers C para classes Ragexe |
| 3 | 1 sem | Sistema de assets (bitmaps/GRF) |
| 4 | 1 sem | **POC - Primeira janela nativa!** |
| 5 | 1 sem | Bridge Go ↔ C |
| 6 | 2 sem | Lua scripting engine |
| 7 | 2 sem | Network hooks |
| 8 | 1 sem | Client files (GRF reader) |
| 9 | 1-2 sem | Polish & otimização |
| 10 | 1 sem | Documentação & release |

**Total:** 3-4 meses para sistema completo

📖 **Ver:** [ROADMAP_NATIVE_UI.md](ROADMAP_NATIVE_UI.md)

## 🏗️ Estrutura do Projeto

```
ro-ui/
├── cmd/
│   ├── dll/              # DLL em Go (antiga)
│   └── dll-wrapper/      # DLL em C (ATUAL)
│       ├── wrapper.c     # Wrappers + Hook system
│       └── ro-ui.dll     # DLL compilada
│
├── pkg/                  # Pacotes Go (futuro)
│   ├── ragexe/          # CGO bindings
│   ├── ui/              # API alto nível
│   └── scripting/       # Lua bridge
│
├── scripts/             # Scripts Lua de usuário
├── analysis/            # Engenharia reversa
│   ├── Ragexe.exe.c     # Código descompilado (1.8M linhas)
│   ├── structures/      # Estruturas mapeadas (futuro)
│   └── offsets.json     # Database de offsets (futuro)
│
├── docs/                # Documentação
└── Makefile            # Build automation
```

## 🔧 Build

### Requisitos

- Go 1.23+
- MinGW (i686-w64-mingw32-gcc) para cross-compile

### Comandos

```bash
make build-dll          # Compilar DLL (Windows 32-bit)
make clean              # Limpar builds
```

## 🛠️ Ferramentas de Desenvolvimento

### Estágio 1 (Engenharia Reversa)
- **Cheat Engine** - Buscar valores em memória
- **ReClass.NET** - Mapear estruturas C++
- **x64dbg** - Debugging dinâmico
- **Ghidra** - Análise estática

Veja [STAGE1_QUICKSTART.md](STAGE1_QUICKSTART.md) para guias detalhados.

## 🎨 Visão da Arquitetura

```
┌─────────────────────────────────────┐
│  Ragexe.exe (Classes Nativas)       │
│  - UIWindow, UIButton, UIWindowMgr  │
└──────────────┬──────────────────────┘
               │ Chamadas diretas
┌──────────────▼──────────────────────┐
│  ro-ui.dll                          │
│  ┌────────────────────────────────┐ │
│  │ C Wrappers                     │ │
│  │ - create_ui_window()           │ │
│  │ - create_bitmap_button()       │ │
│  └─────────┬──────────────────────┘ │
│            │ CGO                     │
│  ┌─────────▼──────────────────────┐ │
│  │ Go API                         │ │
│  │ - WindowBuilder                │ │
│  └─────────┬──────────────────────┘ │
│            │ Lua Bridge             │
│  ┌─────────▼──────────────────────┐ │
│  │ Lua Scripts                    │ │
│  │ - UI.createWindow()            │ │
│  │ - Network.onPacket()           │ │
│  └────────────────────────────────┘ │
└─────────────────────────────────────┘
```

Veja [ARCHITECTURE.md](ARCHITECTURE.md) para detalhes completos.

## 🎮 Exemplo de Uso (Futuro)

```lua
-- scripts/custom_inventory.lua

local window = UI.createWindow({
    x = 100, y = 100,
    width = 400, height = 600,
    background = "interface/basic_interface/win_item.bmp"
})

local btn = UI.createButton({
    bitmap = "interface/button/bt_refresh.bmp",
    x = 10, y = 10,
    onClick = function()
        print("Refresh clicked!")
        -- Atualizar inventário
    end
})

window:addChild(btn)
window:show()
```

## ⚠️ Avisos Importantes

- ⚠️ **ToS**: Modificar o cliente pode violar termos de serviço de servidores oficiais
- ⚠️ **Uso Recomendado**: Apenas em servidores privados ou com permissão
- ⚠️ **Updates**: Offsets mudam com atualizações do cliente

## 📄 Licença

MIT

## ✍️ Autor

Nicolas Leonardo - nleonascimento96@gmail.com

---

**Última atualização:** 2025-10-04
