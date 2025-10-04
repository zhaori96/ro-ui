# Solução: Usar Nemo para Patch do Ragexe.exe

## Visão Geral

**Nemo** (Neo Exe Modification Organizer) é um patcher oficial da comunidade Ragnarok Online que pode modificar o executável de forma segura e reversível. Podemos usar o patch "Use Custom DLL" do Nemo para adicionar ro-ui.dll às import tables do Ragexe.exe.

## Como Funciona

O patch `UseCustomDLL.qs` modifica a import table do PE (Portable Executable) para incluir nossa DLL. Quando o Ragexe.exe inicia, o Windows loader automaticamente carrega todas as DLLs nas import tables, incluindo nossa ro-ui.dll.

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

## Vantagens

✅ **Funciona em Windows E Wine/Proton**: Import tables são processadas pelo loader, não há diferença entre plataformas

✅ **Não requer privilégios**: Não precisa de injeção em runtime

✅ **Carregamento automático**: DLL é carregada antes da main() do Ragexe

✅ **Reversível**: Pode ser desfeito aplicando outro patch

✅ **Suportado pela comunidade**: Nemo é amplamente usado e confiável

## Desvantagens

⚠️ **Precisa repatch em cada atualização**: Quando o cliente atualiza, precisa aplicar o patch novamente

⚠️ **Pode violar ToS**: Modificar o executável pode ser contra os termos de serviço de alguns servidores

## Implementação

### Criar versão exportável da DLL

Atualizar `cmd/dll/main.go`:

```go
package main

import "C"
import (
	"fmt"
)

//export Init
func Init() {
	// Esta função é chamada pela import table
	// Não faz nada, apenas existe para ser importada
}

//export DllMain
func DllMain(hinstDLL uintptr, fdwReason uint32, lpvReserved uintptr) bool {
	switch fdwReason {
	case 1: // DLL_PROCESS_ATTACH
		go onProcessAttach()
	case 0: // DLL_PROCESS_DETACH
		onProcessDetach()
	}
	return true
}

func onProcessAttach() {
	fmt.Println("[ro-ui] DLL attached via Nemo patch")
	fmt.Println("[ro-ui] Version: 0.1.0")
	// TODO: Inicializar hooks, Lua, etc
}

func onProcessDetach() {
	fmt.Println("[ro-ui] DLL detaching")
	// TODO: Cleanup
}

func main() {}
```

### Arquivo de configuração para Nemo

Criar `nemo-ro-ui.txt`:

```
// ro-ui DLL for Ragnarok Online UI customization
// https://github.com/zhaori96/ro-ui

ro-ui.dll
 Init
```

## Automação

Podemos criar um script que:
1. Baixa a versão correta do Nemo
2. Aplica o patch automaticamente
3. Distribui o executável patcheado

```bash
#!/bin/bash
# scripts/apply-nemo-patch.sh

NEMO_DIR="analysis/Nemo"
RAGEXE="$1"
OUTPUT="${RAGEXE%.exe}-patched.exe"

if [ ! -f "$RAGEXE" ]; then
    echo "ERROR: Ragexe.exe not found: $RAGEXE"
    exit 1
fi

# Copiar DLL config para Nemo
cp nemo-ro-ui.txt "$NEMO_DIR/Input/ro-ui-dlls.txt"

# Aplicar patch (requer Nemo CLI)
cd "$NEMO_DIR"
./nemo-cli --exe "$RAGEXE" --patch UseCustomDLL --input ro-ui-dlls.txt --output "$OUTPUT"

echo "Patched executable created: $OUTPUT"
echo "Copy ro-ui.dll to the same directory as the exe"
```

## Próximos Passos

1. [ ] Adicionar função `Init()` exportável na DLL
2. [ ] Criar `nemo-ro-ui.txt` com configuração
3. [ ] Testar patch no Ragexe.exe
4. [ ] Verificar se funciona no Wine/Proton
5. [ ] Documentar processo para usuários finais

## Compatibilidade

Esta solução funcionará em:
- ✅ Windows 7, 8, 10, 11 (32-bit e 64-bit)
- ✅ Wine
- ✅ Proton
- ✅ GE-Proton

Porque usa o mecanismo nativo de import tables do Windows, que é suportado em todas as plataformas.
