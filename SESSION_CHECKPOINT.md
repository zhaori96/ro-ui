# Checkpoint - 2025-10-06

## Progresso Atual

- **Estágio:** 2 - Wrappers C para Classes Ragexe
- **Tarefa:** POC de manipulação de janela nativa
- **Completo:** 40% do Estágio 2
- **Status:** Bloqueado - Requer ambiente Windows para validação

## Resumo da Sessão

### Objetivos

Implementar e testar POC (Proof of Concept) de manipulação de janelas nativas do Ragexe:
- Detectar UISkillListWnd quando janela de Skills é aberta (Ctrl+S)
- Modificar posição da janela para (400, 300)
- Validar que modificação funciona visualmente no jogo

### Progresso Realizado

#### ✅ Implementações Concluídas

1. **Refatoração de wrapper.c**
   - Offsets do Estágio 1 adicionados como `#define`
   - Estrutura `UIWindow` com campos validados
   - Detecção automática de base address do Ragexe

2. **Wrappers básicos de UIWindow**
   - `set_window_position()`
   - `set_window_size()`
   - `set_window_visible()`
   - `debug_window_info()`

3. **Wrappers de UIWindowMgr**
   - `get_window_manager()` - Acessa singleton
   - `add_window_to_manager()` - Com inline assembly
   - `remove_window_from_manager()`

4. **Sistema de testes progressivo**
   - `wrapper-minimal.c` - Validou carregamento da DLL ✅
   - `wrapper-test.c` - Validou APIs do Windows (GetModuleInfo, VirtualAlloc, VirtualProtect) ✅
   - `wrapper-poc.c` - Tentou hook em AddWindow ❌
   - `wrapper-scanner.c` - Memory scanning com VirtualQuery ❌
   - `wrapper-debug.c` - Debug scanner com critérios relaxados ❌

5. **DLL Proxy (tentativa alternativa)**
   - `proxy.c` - Proxy para cps.dll para carregar ro-ui.dll
   - Abordagem descartada em favor de Nemo patch direto

#### ❌ Bloqueios Encontrados

1. **Hook em AddWindow causa crash**
   - Calling convention incorreta (descoberto que é `__thiscall`, não `__fastcall`)
   - Assinatura da função incorreta (recebe ID/índice, não ponteiro UIWindow)
   - Stack corruption ao tentar chamar função original

2. **Memory scanning não encontra UIWindow**
   - 110+ scans realizados: 0 candidatos válidos
   - Debug scan encontrou 50 estruturas, mas nenhuma é UIWindow real
   - Memory layout no Proton/Wine difere de Windows nativo

## Descobertas Importantes

### 1. Calling Convention de AddWindow

**Código descompilado (linha 273890):**
```c
bool __thiscall FUN_0062b6c0(int param_1, int param_2)
```

**Análise:**
- `__thiscall` (NÃO `__fastcall`)
- `param_1` = `this` pointer (UIWindowMgr via ECX)
- `param_2` = ID ou índice da janela
- **NÃO recebe ponteiro UIWindow diretamente!**

### 2. UIWindowMgr Mantém Lista Interna

```c
local_14 = param_2;
iVar9 = FUN_006409d0(param_2);  // Busca janela por ID
```

Implica que:
- UIWindowMgr tem lista/map de janelas
- AddWindow recebe ID para buscar na lista
- Ponteiro UIWindow é passado em outra função anterior

### 3. Proton vs Windows - Memory Layout

**Windows VM (Estágio 1):**
- UISkillListWnd encontrado em: 0x00EE87C8 ✅
- UIWindow embutido em: 0x00EE8EC8 ✅

**Proton/GE-Proton (Estágio 2):**
- Memory scan: 0 candidatos encontrados ❌
- Estruturas encontradas: 50, mas todas com x=0, y=0, width=0 ❌

**Conclusão:** Memory layout difere, objetos estão em endereços diferentes

## Arquivos Modificados

### Criados

- `analysis/STAGE2_PROGRESS.md` - Documentação completa do Estágio 2
- `SESSION_CHECKPOINT.md` - Este arquivo
- `cmd/dll-wrapper/wrapper-minimal.c` - Teste de carregamento
- `cmd/dll-wrapper/wrapper-test.c` - Teste de APIs
- `cmd/dll-wrapper/wrapper-poc.c` - Tentativa de hook
- `cmd/dll-wrapper/wrapper-safe.c` - Versão sem hooks
- `cmd/dll-wrapper/wrapper-scanner.c` - Memory scanner
- `cmd/dll-wrapper/wrapper-debug.c` - Debug scanner
- `cmd/dll-proxy/proxy.c` - DLL proxy (tentativa alternativa)
- `scripts/test-poc-ro.sh` - Script de teste automático
- `scripts/patch-ragexe.sh` - Script de patch (não implementado)

### Modificados

- `cmd/dll-wrapper/wrapper.c` - Adicionados offsets, estruturas e wrappers
- `analysis/STAGE1_PROGRESS.md` - Notas finais da sessão
- `analysis/offsets.json` - Calling convention de AddWindow corrigida

### Backups Criados

Local: `/home/leonardo/RO/Ragnarok/backup/`

- `cps.dll` - Backup do cps.dll original
- `ro-ui-minimal.dll` - Versão minimal
- `ro-ui-test.dll` - Versão de teste
- `ro-ui-scanner.dll` - Versão com scanner
- `ro-ui-full.dll` - Versão completa

## Logs Gerados

Todos em: `/home/leonardo/RO/Ragnarok/`

- `ro-ui-minimal.log` - DLL carregou com sucesso ✅
- `ro-ui-test.log` - Todos os testes passaram ✅
- `ro-ui-poc.log` - Hook instalado, mas crash ao usar
- `ro-ui-scanner.log` - 110 scans, 0 candidatos
- `ro-ui-debug.log` - 50 candidatos, nenhum válido
- `cps-proxy.log` - Teste de DLL proxy (deletado)

## Próximos Passos Imediatos

### Para Próxima Sessão (Windows VM)

1. **Ambiente:**
   - Windows 7+ (nativo ou VM)
   - Visual Studio / MinGW
   - x64dbg
   - Cheat Engine
   - Ragexe.exe cliente 20220406

2. **Validação de offsets:**
   ```bash
   # Executar wrapper-test.dll
   # Verificar se offsets ainda estão corretos
   # Confirmar endereços:
   # - UIWindowMgr singleton: 0x00AE87C8
   # - AddWindow: 0x0062B6C0
   ```

3. **Memory scanning:**
   ```bash
   # Executar wrapper-debug.dll
   # Verificar se encontra UIWindow
   # Confirmar window_id=280 para UISkillListWnd
   ```

4. **POC - Abordagem 1 (Memory Scan):**
   - Encontrar UISkillListWnd via Cheat Engine
   - Usar `set_window_position()` para modificar
   - Validar visualmente

5. **POC - Abordagem 2 (Hook):**
   - Descobrir função que RECEBE ponteiro UIWindow
   - Ou hookar `UpdatePosition` (0x00AFFFC0)
   - Modificar coordenadas antes de update

6. **POC - Abordagem 3 (Criar nova janela):**
   - Alocar UIWindow
   - Chamar constructor (0x1120452)
   - Registrar no UIWindowMgr
   - Renderizar

## Bloqueios/Problemas

### Problema 1: Ambiente Proton Inadequado

**Descrição:** Memory layout e comportamento de APIs diferem entre Proton e Windows nativo

**Evidência:**
- Estágio 1 (Windows VM): ✅ Encontrou UIWindow
- Estágio 2 (Proton): ❌ Memory scan falhou

**Solução:** Retomar em Windows para validação

### Problema 2: Calling Convention de AddWindow

**Descrição:** Função tem assinatura diferente do esperado

**Descoberto:**
```c
// Esperado inicialmente (ERRADO):
void __fastcall AddWindow(void* mgr, void* edx, UIWindow* wnd);

// Real (código descompilado):
bool __thiscall FUN_0062b6c0(int this, int param2);
```

**Implicação:** AddWindow não recebe ponteiro UIWindow, precisa hookar outra função

### Problema 3: UIWindow Estrutura Complexa

**Descrição:** UISkillListWnd CONTÉM UIWindow (composição), não herda diretamente

**Estrutura:**
```
UISkillListWnd @ 0x00EE87C8
  ├─ Campos próprios [0x000-0x6FF]
  └─ UIWindow @ offset 0x700
      └─ Real address: 0x00EE8EC8
```

**Implicação:** Memory scan precisa procurar por estruturas maiores

## Conclusão da Sessão

**Trabalho realizado:**
- ✅ Wrappers C implementados e compilando
- ✅ APIs do Windows validadas (funcionam no Proton)
- ✅ Sistema de testes progressivo criado
- ✅ Calling convention real de AddWindow descoberta

**Bloqueado em:**
- ❌ POC de modificação de janela (requer Windows)
- ❌ Memory scanning (memory layout diferente)

**Próxima ação:**
- Retomar em ambiente Windows nativo
- Validar offsets
- Testar memory scanning
- Implementar POC funcional

**Estimativa:** 1-2 horas em Windows para validar POC

---

**Sessão:** 2025-10-06
**Duração:** ~4 horas
**Tokens utilizados:** ~112k/200k
**Arquivos criados:** 12
**Testes realizados:** 5
**Status final:** 40% do Estágio 2 completo, bloqueado em validação
