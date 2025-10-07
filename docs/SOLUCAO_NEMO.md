# Guia de Instalação - Nemo Patch

## Visão Geral

**Nemo** (Neo Exe Modification Organizer) é um patcher da comunidade Ragnarok Online que modifica o executável de forma segura. Usamos o patch "Use Custom DLL" para adicionar `ro-ui.dll` às import tables do Ragexe.exe.

**Como funciona:** Quando o Ragexe.exe inicia, o Windows loader automaticamente carrega todas as DLLs nas import tables, incluindo nossa ro-ui.dll.

## ✅ Compatibilidade

- Windows 7+ (32/64-bit)
- Wine
- Proton / GE-Proton

✅ **Método RECOMENDADO** - Funciona em todas as plataformas!

## Passo a Passo

### 1. Preparar a DLL

Compile ro-ui.dll e garanta que ela exporte pelo menos uma função:

```go
// cmd/dll/main.go
//export Init
func Init() {
    // Função dummy para import table
}
```

### 2. Criar arquivo de configuração

Crie `Input/ro-ui-dlls.txt` no diretório do Nemo:

```
// ro-ui DLL configuration for Nemo patcher
ro-ui.dll
 Init
```

Ou simplesmente use a versão atual da DLL que já exporta `DllMain`.

### 3. Aplicar o Patch com Nemo

#### Opção A: Usando Nemo GUI (Windows)

1. Baixe Nemo de http://nemo.herc.ws/downloads/
2. Execute NEMO.exe
3. Carregue seu Ragexe.exe
4. Encontre e ative o patch "Use Custom DLL"
5. Quando solicitado, aponte para `Input/ro-ui-dlls.txt`
6. Salve o executável patcheado

#### Opção B: Usando Nemo CLI (Recomendado para automação)

```bash
# No diretório do Nemo
./nemo-cli --exe /path/to/Ragexe.exe --patch UseCustomDLL --input dlls.txt --output Ragexe-patched.exe
```

### 4. Distribuir

Distribua:
- `Ragexe-patched.exe` (executável modificado)
- `ro-ui.dll` (nossa DLL)

Os usuários apenas precisam:
1. Substituir Ragexe.exe pelo patcheado
2. Colocar ro-ui.dll no mesmo diretório
3. Iniciar o jogo normalmente

## Vantagens vs Desvantagens

### ✅ Vantagens
- Funciona em Windows, Wine e Proton
- Não requer privilégios administrativos
- Carregamento automático da DLL
- Reversível
- Amplamente usado pela comunidade

### ⚠️ Desvantagens
- Requer re-patch após atualizações do cliente
- Pode violar ToS de alguns servidores privados

## Verificação

### Teste 1: DLL está nas imports?
```bash
objdump -x Ragexe.exe | grep -A5 "DLL Name: ro-ui.dll"
```

Deve mostrar:
```
DLL Name: ro-ui.dll
  vma:  Hint/Ord Member-Name
  ...   Init
```

### Teste 2: DLL carrega?
```bash
# Windows
Ragexe.exe

# Linux/Wine
WINEDEBUG=+loaddll wine Ragexe.exe 2>&1 | grep ro-ui
```

Deve aparecer:
```
trace:loaddll:load_native_dll Loaded ro-ui.dll at 0x...
```

## Troubleshooting

| Problema | Solução |
|----------|---------|
| Nemo não encontra o patch | Use versão recente do Nemo (http://nemo.herc.ws/) |
| DLL não aparece nas imports | Re-aplique o patch, verifique `nemo-ro-ui.txt` |
| Ragexe crasha | Verifique se DLL é PE32 32-bit: `file ro-ui.dll` |
| Função Init() não encontrada | Recompile: `make build-dll` |

## Notas Importantes

- ⚠️ **Servidores Oficiais**: Pode violar ToS, use apenas em servidores privados
- ⚠️ **Atualizações**: Re-aplique patch após updates do cliente
- ✅ **Desenvolvimento**: Ideal para testar modificações de UI
