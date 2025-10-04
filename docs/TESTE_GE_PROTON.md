# Teste com GE-Proton

## Passo a Passo

### 1. Compile a DLL

```bash
cd /home/leonardo/Projetos/lets-try
make build-dll
```

Isso criará `build/ro-ui.dll`

### 2. Copie a DLL para o diretório do Ragnarok

```bash
cp build/ro-ui.dll /home/leonardo/RO/Ragnarok/
```

### 3. Adicione WINEDLLOVERRIDES ao comando ragnarok

Você precisa modificar seu comando `ragnarok` para incluir a variável de ambiente.

**Opção A: Modificar temporariamente**

```bash
WINEDLLOVERRIDES="ro-ui=n,b" ragnarok
```

**Opção B: Criar alias permanente**

Adicione ao seu `~/.bashrc` ou `~/.zshrc`:

```bash
alias ragnarok-mod='WINEDLLOVERRIDES="ro-ui=n,b" ragnarok'
```

Depois use:

```bash
ragnarok-mod
```

### 4. Verificar se a DLL foi carregada

#### Método 1: Verificar processos

```bash
# Encontre o PID do Ragexe
pgrep Ragexe.exe

# Verifique os módulos carregados (substitua 12345 pelo PID real)
cat /proc/12345/maps | grep ro-ui
```

Você deve ver algo como:

```
7c000000-7c001000 r-xp 00000000 103:02 12345678 /home/leonardo/RO/Ragnarok/ro-ui.dll
```

#### Método 2: Wine debug output

Inicie com debug habilitado:

```bash
WINEDEBUG=+loaddll WINEDLLOVERRIDES="ro-ui=n,b" ragnarok 2>&1 | grep ro-ui
```

Procure por linhas como:

```
0100:trace:loaddll:load_native_dll Trying native DLL ro-ui.dll
0100:trace:loaddll:load_native_dll Loaded ro-ui.dll at 0x7c000000
```

### 5. Testar funcionalidade

Por enquanto, a DLL apenas:
- Anexa ao processo (DLL_PROCESS_ATTACH)
- Cria uma goroutine que imprime "ro-ui initialized"
- Desanexa ao fechar (DLL_PROCESS_DETACH)

Para ver os outputs, você precisa:

1. **Redirecionar stdout para arquivo**:
   ```bash
   WINEDLLOVERRIDES="ro-ui=n,b" ragnarok > /tmp/ro-ui.log 2>&1
   ```

2. **Monitorar o log**:
   ```bash
   tail -f /tmp/ro-ui.log
   ```

Procure por mensagens da DLL (quando implementarmos logging apropriado).

## Troubleshooting

### DLL não é carregada

1. Verifique se o arquivo existe:
   ```bash
   ls -lh /home/leonardo/RO/Ragnarok/ro-ui.dll
   ```

2. Verifique permissões:
   ```bash
   chmod 644 /home/leonardo/RO/Ragnarok/ro-ui.dll
   ```

3. Teste com Wine debug:
   ```bash
   WINEDEBUG=+loaddll,+module WINEDLLOVERRIDES="ro-ui=n,b" ragnarok
   ```

### Ragexe crasha

1. Verifique se a DLL está corretamente compilada para 32-bit:
   ```bash
   file build/ro-ui.dll
   ```
   Deve mostrar: `PE32 executable (DLL) (console) Intel 80386`

2. Remova a DLL e teste se o Ragexe inicia normalmente
3. Verifique logs do Wine em `~/.steam/steam/logs/`

## Próximos Passos

Quando a DLL estiver carregando com sucesso:

1. Implementar MessageBox nativa do Windows para feedback visual
2. Criar hooks para funções de UI
3. Implementar API Lua
