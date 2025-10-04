# Teste com Nemo Patch

## Passo a Passo Rápido

### 1. Prepare os arquivos

```bash
# Compile a DLL
cd /home/leonardo/Projetos/lets-try
make build-dll

# Arquivos necessários:
# - build/ro-ui.dll (DLL compilada)
# - nemo-ro-ui.txt (configuração do patch)
# - Ragexe.exe (seu cliente)
```

### 2. Baixe e instale o Nemo

**Opção A: Windows**
- Baixe de http://nemo.herc.ws/downloads/
- Extraia NEMO.exe

**Opção B: Wine (Linux)**
```bash
cd analysis/Nemo
wine NEMO.exe
```

### 3. Aplique o Patch

1. Abra NEMO.exe
2. `File > Load Client` → selecione seu `Ragexe.exe`
3. Na lista de patches, encontre **"Use Custom DLL"**
4. Marque a checkbox para ativar
5. Quando aparecer o diálogo de arquivo, selecione `nemo-ro-ui.txt`
6. `File > Save Client` → salve como `Ragexe-modded.exe`

### 4. Teste

```bash
# Copie os arquivos para o diretório do Ragnarok
cp build/ro-ui.dll /home/leonardo/RO/Ragnarok/
cp Ragexe-modded.exe /home/leonardo/RO/Ragnarok/Ragexe.exe

# Execute normalmente
cd /home/leonardo/RO/Ragnarok
wine Ragexe.exe
# ou
ragnarok  # se você tem o alias configurado
```

### 5. Verificação

Se funcionou, você verá um console aparecer com:

```
=====================================
  ro-ui - Ragnarok Online UI Mod
=====================================

[ro-ui] DLL successfully injected
[ro-ui] Initializing subsystems...
[ro-ui] Initialization complete
[ro-ui] Waiting for game events...
```

### 6. Debug

Se não aparecer nada:

```bash
# Verifique se a DLL está na import table
objdump -x Ragexe.exe | grep -A5 "DLL Name: ro-ui.dll"

# Deve mostrar algo como:
# DLL Name: ro-ui.dll
#   vma:  Hint/Ord Member-Name
#   ...   Init
```

### 7. Teste no Wine com debug

```bash
WINEDEBUG=+loaddll wine Ragexe.exe 2>&1 | grep ro-ui
```

Deve mostrar:
```
trace:loaddll:load_native_dll Loaded ro-ui.dll at 0x...
```

## Troubleshooting

### DLL não carrega

**Problema**: Nemo não encontrou o patch
- Verifique se está usando uma versão recente do Nemo
- O patch "Use Custom DLL" existe desde versões antigas

**Problema**: Arquivo nemo-ro-ui.txt não encontrado
- Coloque o arquivo na pasta `Input/` do Nemo
- Ou use caminho absoluto ao selecionar

**Problema**: DLL não aparece no processo
```bash
# Verifique exports da DLL
objdump -x build/ro-ui.dll | grep "Export Name"
# Deve mostrar "Init"
```

### Ragexe crashea

**Problema**: DLL está corrompida
```bash
# Verifique se é PE32 (32-bit)
file build/ro-ui.dll
# Deve mostrar: PE32 executable (DLL) (console) Intel 80386
```

**Problema**: Função Init() não está exportada corretamente
- Recompile com `make build-dll`
- Verifique se `//export Init` está no código

## Próximos Passos

Quando o patch funcionar:
1. ✅ DLL carrega automaticamente
2. ✅ Funciona em Windows E Wine/Proton
3. [ ] Implementar hooks para UI
4. [ ] Adicionar API Lua
5. [ ] Criar janelas customizadas
