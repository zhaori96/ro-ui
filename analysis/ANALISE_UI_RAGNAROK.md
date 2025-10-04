# Análise de UI do Ragnarok Online - Ragexe.exe

## Resumo da Análise

Após análise do código descompilado pelo Ghidra, identifiquei o sistema de UI customizado do Ragnarok Online.

---

## 1. Arquitetura Identificada

### Sistema de UI Nativo (NÃO usa controles Windows padrão)

O Ragnarok **não usa controles nativos do Windows** (buttons, edit controls, etc.). Ao invés disso, possui um **engine de UI customizado** renderizado via DirectDraw/GDI+.

**Evidências:**
- **Ragexe.exe.c:1130790** - Janela principal registrada como "ROWebBrowser" (apenas container)
- **Ragexe.exe.c:178925-179813** - Classes C++ de botões customizados:
  - `UIBasicButton`
  - `UIBitmapButton`
  - `UISpriteButton`
  - `UITextureButton`
  - `UIBmpTextButton`
  - `UIColorButton`
  - `UINoneVisibleButton`

### Window Proc e Message Loop

- **WndProc principal**: `dwNewLong_00a99190` (linha 1130690)
- **Message dispatching**: Linhas 750765, 751286, 753848, 1212160
- **DefWindowProc calls**: Linhas 752752, 1132046

---

## 2. Classes de Botões Descobertas

| Classe | Localização | Propósito Provável |
|--------|-------------|-------------------|
| `UIBasicButton` | 178925 | Botão base abstrato |
| `UIBitmapButton` | 178949 | Botão com bitmap |
| `UIBmpTextButton` | 179040 | Botão com bitmap + texto |
| `UIBmpTextButton2` | 179018 | Variante do anterior |
| `UISpriteButton` | 179456 | Botão com sprite animado |
| `UITextureButton` | 179813 | Botão com textura |
| `UIColorButton` | 179197 | Botão colorido |
| `UINoneVisibleButton` | 179539 | Botão invisível (hit area) |

**Estrutura típica:**
```c
*param_1 = UISpriteButton::vftable;  // VTable assignment
param_1[0x37] = 0;                    // Campos de offset/posição
param_1[0x38] = 0xf;                  // Flags/dimensões
*(undefined1 *)(param_1 + 0x33) = 0;  // Estado/dados
```

---

## 3. Bibliotecas de UI Utilizadas

- **DirectDraw** (DDRAW.DLL) - Linha 1131045
- **GDI+** (GDIPLUS.DLL) - Presente nos imports
- **Granny2** (GRANNY2.DLL) - Engine 3D para modelos
- **IJL15** (IJL15.DLL) - Intel JPEG Library para texturas
- **Bink** (BINKW32.DLL) - Vídeos

---

## 4. Abordagens Viáveis para Customização

### Opção A: **DLL Injection + Function Hooking** (RECOMENDADO)

**Como funciona:**
1. Injetar DLL no processo Ragexe.exe
2. Hook nas funções de criação/renderização de botões
3. Interceptar parâmetros (posição, tamanho, textura)
4. Modificar antes de passar para função original
5. Criar novos botões chamando construtores das classes UI

**Viável em Go?** ✅ **SIM**
- Use `github.com/gonutz/w32` para APIs Windows
- DLL em Go: `go build -buildmode=c-shared`
- Hooking: Implementar inline hooking ou usar MinHook via CGO

**Vantagens:**
- Não modifica o executável (evita detecção anti-cheat)
- Reversível
- Pode rodar ao lado do jogo
- Acessa memória do processo

**Pontos de hook interessantes:**
- Construtores das classes UIButton (linhas 178925+)
- Funções de renderização (a descobrir)
- Message handlers do WndProc

---

### Opção B: **Memory Patching**

**Como funciona:**
1. Encontrar endereços das estruturas de botões na memória
2. Modificar coordenadas/tamanhos diretamente via WriteProcessMemory
3. Criar novas instâncias de objetos UI

**Viável em Go?** ✅ **SIM**
- Mais simples que hooking
- Usa apenas `kernel32.dll` APIs

**Desvantagens:**
- Precisa re-calcular endereços a cada atualização do jogo
- Pode causar crashes se feito incorretamente

---

### Opção C: **Modificação Direta do Executável**

**Como funciona:**
1. Patch do Ragexe.exe com código customizado
2. Recompilar partes do código

**Viável?** ❌ **NÃO RECOMENDADO**
- Quebra assinatura digital
- Detectado por anti-cheat
- Trabalhoso

---

## 5. Próximos Passos Recomendados

### Fase 1: Reconhecimento Detalhado
1. ✅ Mapear classes de UI
2. ⏳ Identificar estruturas de dados dos botões (offsets de X, Y, Width, Height)
3. ⏳ Encontrar função de renderização principal
4. ⏳ Mapear textures/sprites usados pelos botões

### Fase 2: Proof of Concept
1. Criar DLL em Go com injection básica
2. Hook simples em uma função de botão
3. Modificar posição de um botão existente
4. Validar que não crasha

### Fase 3: Implementação Completa
1. Criar API em Go para manipular botões
2. Implementar criação de novos botões
3. Sistema de configuração (JSON/TOML)
4. Interface de debugging

---

## 6. Informações Técnicas Necessárias

### Para implementar hooking, precisamos descobrir:

1. **Estrutura de dados dos botões:**
```c
struct UIButton {
    void* vtable;        // +0x00
    // ... campos desconhecidos ...
    int x;              // Offset a descobrir
    int y;              // Offset a descobrir
    int width;          // Offset a descobrir
    int height;         // Offset a descobrir
    int clickable_area; // Offset a descobrir
    // ...
};
```

2. **Assinaturas de funções:**
- Construtor de UIButton
- SetPosition()
- SetSize()
- SetTexture()
- OnClick callback

3. **Offsets na memória:**
- Lista global de botões/janelas
- Manager de UI

---

## 7. Exemplo de Código Go (Conceitual)

```go
package main

import (
    "syscall"
    "unsafe"
)

// Hook inline em função de criação de botão
func hookButtonCreate() {
    // 1. Encontrar endereço da função original
    baseAddr := getModuleBase("Ragexe.exe")
    funcAddr := baseAddr + 0x178925 // Endereço do construtor UIBasicButton

    // 2. Salvar bytes originais
    original := readBytes(funcAddr, 5)

    // 3. Escrever JMP para nossa função
    writeJump(funcAddr, ourButtonCreateHook)

    // 4. Em ourButtonCreateHook:
    //    - Modificar parâmetros (x, y, width, height)
    //    - Chamar função original
}

func ourButtonCreateHook(btn *UIButton, x, y, w, h int) {
    // Modificar posição
    x += 100
    y += 50

    // Chamar original
    callOriginal(btn, x, y, w, h)
}
```

---

## Conclusão

**SIM, é totalmente viável criar janelas customizadas no Ragnarok Online usando Go!**

A abordagem recomendada é **DLL Injection + Function Hooking**:
- ✅ Funciona com Go
- ✅ Não modifica o executável
- ✅ Permite customização total
- ✅ Pode rodar "ao lado" do jogo

O próximo passo é **identificar os offsets exatos das estruturas de dados** das classes UI para poder manipulá-las corretamente.
