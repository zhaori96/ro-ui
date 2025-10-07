# Instruções para Claude - Projeto ro-ui

## Contexto do Projeto

**Nome:** ro-ui - Sistema de UI customizada para Ragnarok Online

**Objetivo:** Criar janelas e botões **nativos dentro do engine do Ragexe**, usando as próprias classes C++ do jogo (UIWindow, UIButton, UIWindowMgr), NÃO overlays Win32.

**Abordagem Técnica:**
```
Ragexe (C++) → wrapper.c (C) → CGO → Go API → Lua Scripts
```

## Ambiente de Desenvolvimento

- **Sistema Operacional:** Ubuntu/Linux
- **Ragnarok:** Instalado via Steam + GE-Proton
- **Build:** Cross-compile com MinGW (i686-w64-mingw32-gcc)
- **Cliente Ragexe:** 2024-10-02 (PE32 32-bit)
- **Análise/Debugging:** Windows VM (apenas para Estágio 1)

## Estrutura do Projeto

```
ro-ui/
├── cmd/dll-wrapper/          # DLL em C (implementação ATUAL)
│   └── wrapper.c             # Hook system + wrappers
├── analysis/                 # Engenharia reversa
│   ├── Ragexe.exe.c         # Código descompilado (1.8M linhas)
│   ├── structures/          # Estruturas mapeadas
│   ├── offsets.json         # Database de offsets
│   ├── functions.md         # Funções descobertas
│   └── STAGE1_PROGRESS.md   # Tracking do estágio atual
├── docs/                    # Documentação
│   ├── README.md            # Visão geral
│   ├── ROADMAP_NATIVE_UI.md # Planejamento completo (10 estágios)
│   └── STAGE1_QUICKSTART.md # Guia do Estágio 1
└── CLAUDE.md               # Este arquivo

pkg/ (futuro) - Pacotes Go para CGO bindings e API
scripts/ (futuro) - Scripts Lua de usuário
```

## Estado Atual do Desenvolvimento

**Estágio Atual:** 1 - Engenharia Reversa Profunda (2-3 semanas)

**Progresso:** ~7% completo
- ✅ Estrutura de documentação criada
- ✅ Templates de estruturas (UIWindow.h, etc.)
- ✅ Offsets estimados baseados em código descompilado
- ⏳ Aguardando setup Windows VM para validação dinâmica

**Próximo Milestone:** Mapear UIWindow completo com offsets confirmados

**Arquivo de Progresso:** `analysis/STAGE1_PROGRESS.md`

## Roadmap Resumido

| Estágio | Duração | Foco | Status |
|---------|---------|------|--------|
| 1 | 2-3 sem | Engenharia reversa (estruturas, funções, offsets) | 🚧 7% |
| 2 | 1-2 sem | Wrappers C para classes Ragexe | ⏳ |
| 3 | 1 sem | Sistema de assets (bitmaps/GRF) | ⏳ |
| 4 | 1 sem | POC - Primeira janela nativa | ⏳ |
| 5 | 1 sem | Bridge Go ↔ C (CGO) | ⏳ |
| 6 | 2 sem | Lua scripting engine | ⏳ |
| 7-10 | 5-7 sem | Network, files, polish, release | ⏳ |

**Total:** 3-4 meses

## Diretrizes de Comunicação

### ⚠️ IMPORTANTE: Economia de Tokens

**NÃO criar arquivos .md desnecessários!**

Antes de criar qualquer arquivo, pergunte: "Isso é essencial ou pode ser apenas uma resposta?"

**Quando criar arquivos:**
- ✅ Documentação de estruturas mapeadas (`structures/*.h`)
- ✅ Tracking de progresso (`STAGE1_PROGRESS.md`)
- ✅ Código executável (`.c`, `.go`, `.lua`)
- ✅ Configurações (`offsets.json`, `patterns.json`)

**Quando NÃO criar:**
- ❌ Explicações/tutoriais que podem ser texto
- ❌ Resumos de sessões
- ❌ Guias temporários
- ❌ Listas de decisões

### Respostas Concisas

- Seja direto e objetivo
- Evite preambles desnecessários
- Use listas e tabelas quando apropriado
- Código > Explicação longa

### Gestão de Contexto

**Monitorar:** `Token usage: X/200000; Y remaining`

**Quando contexto < 30k tokens restantes:**
1. Avisar o usuário
2. Criar/atualizar `SESSION_CHECKPOINT.md` com:
   - Estado atual do projeto
   - Últimas decisões tomadas
   - Próximos passos imediatos
   - Arquivos modificados na sessão
3. Sugerir iniciar nova sessão

## Padrões de Desenvolvimento

### Linguagens
- **C puro** para wrappers e hooks (`wrapper.c`)
- **Go** para API de alto nível (futuro, Estágio 5+)
- **Lua** para scripts de usuário (futuro, Estágio 6+)

### Convenções de Código

**C (wrapper.c):**
```c
// Funções em snake_case
void create_ui_window();
void set_window_position(UIWindow* wnd, int x, int y);

// Tipos com sufixo _t ou estruturas nomeadas
typedef struct UIWindow UIWindow;

// Offsets em #define
#define UIWINDOW_OFFSET_X 0x30

// Logging
log_msg("[tag] Message: %s\n", value);
```

**Estruturas (analysis/structures/):**
```c
#pragma pack(push, 1)
typedef struct UIWindow {
    void* vtable;           // 0x00 - CONFIRMED
    uint8_t unknown_0x04[44]; // 0x04-0x2F - TBD
    int32_t x;              // 0x30 - ESTIMATED
    // ...
} UIWindow;
#pragma pack(pop)
```

**Offsets (offsets.json):**
```json
{
  "status": "CONFIRMED|ESTIMATED|PENDING",
  "offset": 48,
  "notes": "Descrição breve"
}
```

## Compatibilidade

**Prioridade:** Funcionar em Windows E Linux (Wine/Proton)

**Método de distribuição:** Nemo patch (modifica import table do Ragexe.exe)

**Não usar:**
- ❌ Injeção via CreateRemoteThread (não funciona no Wine)
- ❌ APIs específicas de Windows que não têm equivalente Wine

**Sempre validar:**
- Código C compila para PE32 32-bit
- DLL carrega via Nemo patch
- Funciona no GE-Proton

## Comandos Úteis

```bash
# Build
make build-dll          # Compilar DLL

# Estrutura
tree analysis/          # Ver arquivos de análise
cat analysis/STAGE1_PROGRESS.md  # Ver progresso

# Progresso
grep -n "Status:" analysis/offsets.json
grep "TODO" analysis/structures/*.h
```

## Referências Rápidas

**Código descompilado:**
- UIWindow constructor: linha 1120452
- UIBitmapButton: linha 178949
- UISpriteButton: linha 179456

**Documentação chave:**
- Roadmap: `docs/ROADMAP_NATIVE_UI.md`
- Arquitetura: `docs/ARCHITECTURE.md`
- Análise UI: `analysis/ANALISE_UI_RAGNAROK.md`

## Iniciando Nova Sessão

**1. Verificar estado atual:**
```bash
cat analysis/STAGE1_PROGRESS.md
cat SESSION_CHECKPOINT.md  # Se existir
```

**2. Perguntar ao usuário:**
- "Qual o último progresso?"
- "Houve descobertas na VM Windows?"
- "Qual a próxima tarefa?"

**3. Revisar arquivos modificados:**
```bash
git status
git diff
```

**4. Continuar de onde parou**

## Formato de Checkpoint (Limite de Contexto)

Quando `remaining tokens < 30000`, criar/atualizar:

**`SESSION_CHECKPOINT.md`:**
```markdown
# Checkpoint - [Data]

## Progresso Atual
- Estágio: X
- Tarefa: Y
- Completo: Z%

## Decisões Tomadas
- [Lista de decisões importantes]

## Arquivos Modificados
- arquivo.c: [mudança]
- outro.h: [mudança]

## Descobertas/Notas
- [Informações importantes descobertas]

## Próximos Passos Imediatos
1. [Passo 1]
2. [Passo 2]

## Bloqueios/Problemas
- [Se houver]
```

## Perguntas Frequentes

**Q: Preciso criar arquivo .md para X?**
A: Provavelmente não. Responda como texto a menos que seja documentação permanente.

**Q: Como saber se estou no caminho certo?**
A: Confira `ROADMAP_NATIVE_UI.md` e `STAGE1_PROGRESS.md`

**Q: Posso modificar a arquitetura?**
A: Apenas com aprovação do usuário. A arquitetura está definida.

**Q: Como lidar com código Go vs C?**
A: Estágios 1-4 são C puro. Go entra no Estágio 5+.

---

**Última atualização:** 2025-10-04
**Versão:** 1.0
