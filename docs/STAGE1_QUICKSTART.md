# Estágio 1 - Quick Start Guide

## Objetivo do Estágio 1

Mapear completamente as estruturas de dados e funções do sistema de UI do Ragexe através de engenharia reversa.

**Duração Estimada:** 2-3 semanas

---

## 🛠️ Ferramentas Necessárias

### 1. Cheat Engine
- **Download:** https://www.cheatengine.org/downloads.php
- **Uso:** Buscar valores em memória, encontrar objetos UI

### 2. ReClass.NET
- **Download:** https://github.com/ReClassNET/ReClass.NET/releases
- **Uso:** Mapear estruturas C++ em memória

### 3. x64dbg
- **Download:** https://x64dbg.com/
- **Uso:** Debugging dinâmico, breakpoints, análise de execução

### 4. Ghidra (alternativa a IDA Pro)
- **Download:** https://ghidra-sre.org/
- **Uso:** Análise estática, decompilar código

### 5. Ragexe.exe
- **Localização:** `/home/leonardo/Projetos/lets-try/analysis/Ragexe.exe`
- **Cliente:** 2024-10-02
- **MD5:** (verificar)

---

## 📋 Checklist de Tarefas

### Semana 1: UIWindow

- [ ] **Dia 1-2: Setup e reconhecimento**
  - [ ] Instalar todas as ferramentas
  - [ ] Configurar ambiente de debugging
  - [ ] Iniciar Ragexe.exe em servidor de teste
  - [ ] Abrir janela conhecida (ex: inventário, status)

- [ ] **Dia 3-5: Buscar objeto UIWindow**
  - [ ] Usar Cheat Engine para encontrar coordenadas X, Y da janela
  - [ ] Seguir ponteiros até encontrar objeto base
  - [ ] Anotar endereço base do objeto
  - [ ] Anexar x64dbg ao processo

- [ ] **Dia 6-7: Mapear estrutura no ReClass.NET**
  - [ ] Criar novo projeto no ReClass.NET
  - [ ] Adicionar endereço do objeto encontrado
  - [ ] Identificar campos:
    - [ ] VTable (offset 0x00)
    - [ ] X (offset estimado: 0x30)
    - [ ] Y (offset estimado: 0x34)
    - [ ] Width (offset estimado: 0x38)
    - [ ] Height (offset estimado: 0x40)
    - [ ] Visible flag
    - [ ] Window ID
    - [ ] Parent pointer
    - [ ] Children list
  - [ ] Validar modificando valores em runtime
  - [ ] Documentar tamanho total da estrutura

### Semana 2: UIButton e Derivadas

- [ ] **Dia 1-3: UIBasicButton**
  - [ ] Encontrar objeto de botão em memória
  - [ ] Mapear estrutura base
  - [ ] Identificar herança de UIWindow/UIControl

- [ ] **Dia 4-5: UIBitmapButton**
  - [ ] Mapear campos adicionais
  - [ ] Identificar strings de bitmap path
  - [ ] Encontrar ponteiro para texture/sprite

- [ ] **Dia 6-7: Outras variantes**
  - [ ] UISpriteButton
  - [ ] UIBmpTextButton
  - [ ] Documentar diferenças entre tipos

### Semana 3: UIWindowMgr e Funções

- [ ] **Dia 1-3: UIWindowMgr**
  - [ ] Localizar instância singleton
  - [ ] Mapear lista de janelas ativas
  - [ ] Identificar estruturas de z-order

- [ ] **Dia 4-7: Descoberta de Funções**
  - [ ] Usar Ghidra para análise estática
  - [ ] Identificar construtores (veja linha 1120452, 178925, etc.)
  - [ ] Mapear AddWindow, RemoveWindow
  - [ ] Documentar assinaturas (parâmetros, calling convention)
  - [ ] Criar patterns para pattern scanning

---

## 🎯 Metodologia Detalhada

### Passo 1: Encontrar Objeto na Memória

#### Usando Cheat Engine:

1. **Attach ao processo Ragexe.exe**
2. **Abrir janela conhecida** (ex: inventário - Alt+E)
3. **Anotar posição da janela** (ex: X=100, Y=150)
4. **Buscar valor X:**
   - Tipo: 4 bytes (int32)
   - Valor: 100
   - Scan
5. **Mover janela** para nova posição (ex: X=200)
6. **Next Scan** com novo valor: 200
7. **Repetir até encontrar 1-5 endereços**
8. **Fazer mesmo processo para Y**
9. **Encontrar endereço que contém tanto X quanto Y próximos**
10. **Este é provavelmente o objeto UIWindow**

#### Exemplo:
```
Endereço encontrado: 0x12345678

Offset 0x00: 0x00A1B2C3  (vtable)
Offset 0x04: 0x00000000
...
Offset 0x30: 0x00000064  (X = 100)
Offset 0x34: 0x00000096  (Y = 150)
Offset 0x38: 0x00000190  (Width = 400)
Offset 0x3C: 0x00000258  (Height = 600)
```

---

### Passo 2: Mapear no ReClass.NET

1. **Criar novo projeto**
2. **Add Address:** `0x12345678`
3. **Definir estrutura:**

```cpp
class UIWindow /* Size: 0x??? */
{
public:
    void* vtable;           // 0x00
    char pad_0x04[0x2C];    // 0x04
    int32_t x;              // 0x30
    int32_t y;              // 0x34
    int32_t width;          // 0x38
    int32_t height;         // 0x3C
    // ... continuar mapeando
};
```

4. **Modificar valores** no ReClass.NET
5. **Verificar mudanças no jogo** (janela deve mover/redimensionar)
6. **Iterar até mapear tudo**

---

### Passo 3: Encontrar Construtor

#### Usando x64dbg:

1. **Anexar ao Ragexe.exe**
2. **Colocar breakpoint** no endereço da vtable:
   - Breakpoint em acesso de escrita
   - `bpm 0x12345678, w, 4`
3. **Abrir nova janela no jogo**
4. **Breakpoint vai disparar** no momento da construção
5. **Examinar stack** para ver quem chamou
6. **Disassembly** da função que chamou = construtor

#### Exemplo de construtor (pseudo-código):
```asm
00A8CD70  push ebp
00A8CD71  mov ebp, esp
00A8CD73  sub esp, 0x10
00A8CD76  mov esi, ecx          ; this pointer
00A8CD78  mov [esi], offset UIWindow::vtable
00A8CD7E  mov dword [esi+0x30], 0  ; x = 0
00A8CD85  mov dword [esi+0x34], 0  ; y = 0
...
```

**Anotar:**
- Endereço: `0x00A8CD70`
- Calling convention: `__thiscall` (this em ECX)
- Parâmetros: (nenhum além de this)

---

### Passo 4: Criar Pattern

Para que a função seja encontrada mesmo após updates:

```
Bytes originais: 55 8B EC 83 EC 10 8B F1 C7 06 C3 B2 A1 00
                 ^^ ^^ ^^ ^^ ^^ ^^ ^^ ^^ ^^ ^^  variável  ^^
Pattern:         55 8B EC 83 EC ?? 8B F1 C7 06 ?? ?? ?? 00
Mask:            xx xx xx xx xx  x xx xx xx xx  ? ?  ?  xx
```

---

## 📄 Templates de Documentação

### Template: Estrutura

Criar arquivo: `analysis/structures/UIWindow.h`

```c
/**
 * UIWindow - Classe base de janelas do Ragexe
 *
 * Cliente: 2024-10-02
 * Tamanho: 0x??? bytes
 * Descoberto em: 2025-10-04
 */

#pragma pack(push, 1)
typedef struct UIWindow {
    // 0x00
    void* vtable;

    // 0x04 - 0x2F: Campos desconhecidos
    uint8_t unknown_0x04[0x2C];

    // 0x30: Posição X
    int32_t x;

    // 0x34: Posição Y
    int32_t y;

    // 0x38: Largura
    int32_t width;

    // 0x3C: Altura (verificar offset)
    int32_t height;

    // 0x40 - ???: Continuar mapeando
    // ...

} UIWindow;
#pragma pack(pop)

// Métodos virtuais (vtable offsets)
typedef void (*UIWindow_Render)(UIWindow* this);
typedef void (*UIWindow_Update)(UIWindow* this);
typedef void (*UIWindow_OnClick)(UIWindow* this, int x, int y);

// VTable (offset 0x00)
typedef struct UIWindow_VTable {
    UIWindow_Render render;      // +0x00
    UIWindow_Update update;      // +0x04
    UIWindow_OnClick onClick;    // +0x08
    // ... outros métodos
} UIWindow_VTable;
```

---

### Template: Função

Criar arquivo: `analysis/functions.md`

```markdown
# Funções Mapeadas - Ragexe UI

## UIWindow::UIWindow (Construtor)

**Endereço:** `0x00A8CD70` (base + offset)
**Assinatura:** `void __thiscall UIWindow::UIWindow(UIWindow* this)`
**Calling Convention:** `__thiscall` (this em ECX)
**Parâmetros:**
- `this` (ECX): Ponteiro para objeto alocado

**Pattern:**
```
Bytes: 55 8B EC 83 EC 10 8B F1 C7 06 ?? ?? ?? 00
Mask:  xx xx xx xx xx xx xx xx xx xx ?? ?? ?? xx
```

**Comportamento:**
1. Inicializa vtable
2. Zera campos base
3. Define valores padrão (x=0, y=0, visible=true)

**Descoberto:** 2025-10-04
**Validado:** ✅ Sim (via x64dbg)
```

---

### Template: Offsets

Criar arquivo: `analysis/offsets.json`

```json
{
  "client_version": "2024-10-02",
  "base_address": "0x00400000",
  "structures": {
    "UIWindow": {
      "size": 256,
      "vtable": 0,
      "x": 48,
      "y": 52,
      "width": 56,
      "height": 60,
      "visible": 64,
      "window_id": 68
    },
    "UIButton": {
      "size": 512,
      "vtable": 0,
      "onclick_callback": 128
    }
  },
  "functions": {
    "UIWindow_Constructor": {
      "address": "0x00A8CD70",
      "offset_from_base": "0x0068CD70"
    },
    "UIWindowMgr_AddWindow": {
      "address": "0x00??????",
      "offset_from_base": "0x00??????"
    }
  },
  "globals": {
    "UIWindowMgr_Instance": {
      "address": "0x????????",
      "offset_from_base": "0x????????"
    }
  }
}
```

---

## 🔍 Dicas de Debugging

### Breakpoint Úteis

1. **Quando janela é criada:**
   ```
   bpm <vtable_address>, w, 4
   ```

2. **Quando janela é renderizada:**
   ```
   bp <UIWindow::Render address>
   ```

3. **Quando botão é clicado:**
   ```
   bp <UIButton::OnClick address>
   ```

### Comandos x64dbg Úteis

```
dump <address>              # Ver memória
disasm <address>            # Disassembly
stack                       # Ver stack
reg                         # Ver registradores
bp <address>                # Breakpoint
bpm <address>, r/w, size    # Memory breakpoint
run                         # Continuar execução
StepOver (F8)               # Próxima instrução
StepInto (F7)               # Entrar em função
```

---

## 📊 Deliverables do Estágio 1

Ao final do Estágio 1, você deve ter:

- [ ] `analysis/structures/UIWindow.h` - Estrutura completa
- [ ] `analysis/structures/UIButton.h` - Estruturas de botões
- [ ] `analysis/structures/UIWindowMgr.h` - Gerenciador
- [ ] `analysis/functions.md` - Lista de funções mapeadas
- [ ] `analysis/offsets.json` - Database de offsets
- [ ] `analysis/patterns.json` - Patterns para scanning
- [ ] `analysis/vtables.txt` - Mapeamento de vtables
- [ ] `analysis/notes.md` - Notas e descobertas

---

## ✅ Critérios de Conclusão

O Estágio 1 está completo quando:

1. ✅ Estrutura UIWindow **completamente mapeada**
2. ✅ Pelo menos 3 tipos de botão mapeados
3. ✅ UIWindowMgr singleton **localizado**
4. ✅ Construtor de UIWindow **identificado e testado**
5. ✅ Função AddWindow **identificada**
6. ✅ Todos offsets **validados em runtime**
7. ✅ Documentação **completa e organizada**

---

## 🚀 Próximo Estágio

Após completar o Estágio 1, você estará pronto para:

**Estágio 2:** Criar wrappers em C que chamam as funções nativas do Ragexe para instanciar objetos UI.

Ver: [ROADMAP_NATIVE_UI.md](ROADMAP_NATIVE_UI.md#estágio-2)

---

## 📞 Suporte

Se encontrar dificuldades:

1. Revisar análise anterior: `analysis/ANALISE_UI_RAGNAROK.md`
2. Consultar código descompilado: `analysis/Ragexe.exe.c` (linhas de referência documentadas)
3. Verificar logs de debugging
4. Abrir issue no GitHub com detalhes

---

Boa sorte! 🎮
