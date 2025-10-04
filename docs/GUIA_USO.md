# Guia de Uso - ro-ui

## Status Atual

✅ **Windows Nativo**: Funcional via injector
❌ **Wine/Proton**: Não funcional (limitações técnicas)

## Como Usar no Windows

### 1. Compilar o Projeto

No Linux (cross-compile) ou Windows:

```bash
make build
```

Isso cria:
- `build/ro-ui.dll` - DLL principal
- `build/injector.exe` - Injector para Windows

### 2. Copiar Arquivos para Windows

Copie para sua máquina Windows:
```
build/
├── ro-ui.dll
└── injector.exe
```

### 3. Executar

No Windows:

1. **Inicie o Ragexe.exe normalmente**

2. **Execute o injector**:
   ```
   injector.exe
   ```

3. **Verificação**: Você verá uma mensagem de sucesso:
   ```
   =====================================
     ro-ui Injector
   =====================================

   [INFO] Platform: windows/386
   [INFO] Target process: Ragexe.exe
   [INFO] DLL path: C:\...\ro-ui.dll

   [1/4] Finding target process... OK (PID: 12345)
   [2/4] Opening process... OK
   [3/4] Allocating memory in target process... OK
   [4/4] Injecting DLL... OK

   [SUCCESS] DLL injected successfully!
   ```

## Por que não funciona no Wine/Proton?

### Limitações Técnicas

1. **WINEDLLOVERRIDES não funciona**
   - Wine só carrega DLLs que estão nas import tables do executável
   - ro-ui.dll não é referenciada pelo Ragexe.exe

2. **Ptrace falha**
   - Processos Wine 32-bit em kernel 64-bit têm estado especial
   - Registradores (RIP) ficam em 0 durante syscalls
   - Impossível injetar código de forma confiável

3. **Launcher não herda DLLs**
   - Processos filho não herdam DLLs carregadas dinamicamente
   - ShellExecute/CreateProcess criam processos isolados

### Soluções Futuras para Wine/Proton

#### Opção 1: Proxy DLL (Recomendado)

Substituir uma DLL do sistema que o Ragexe já carrega:

```bash
# 1. Descobrir quais DLLs o Ragexe carrega
WINEDEBUG=+loaddll wine Ragexe.exe 2>&1 | grep "Loaded"

# 2. Escolher uma DLL comum (ex: version.dll)
# 3. Criar proxy que:
#    - Exporta funções da DLL original
#    - Carrega ro-ui.dll no DllMain
#    - Redireciona chamadas
```

**Estrutura**:
```
Ragnarok/
├── version.dll        (nossa proxy)
├── version_orig.dll   (DLL original do sistema)
├── ro-ui.dll          (nossa DLL)
└── Ragexe.exe
```

#### Opção 2: Modificar Import Table

Usar ferramentas como CFF Explorer para adicionar ro-ui.dll nas imports do Ragexe.exe.

**Desvantagens**:
- Precisa refazer a cada atualização
- Pode violar ToS

## Recomendação

### Para Desenvolvimento

Use **Windows** (VM, dual-boot, ou máquina real):
- Desenvolvimento rápido
- Testes confiáveis
- Debugging fácil

### Para Produção

Quando o projeto estiver maduro:
- **Windows**: Distribuir injector
- **Linux**: Implementar Proxy DLL

## Próximos Passos

1. [x] Criar sistema de injeção (Windows ✅, Linux ❌)
2. [ ] Implementar hooks inline
3. [ ] Criar API Lua
4. [ ] Sistema de UI customizada
5. [ ] Proxy DLL para Wine/Proton

## Suporte

- **Windows nativo**: Totalmente suportado
- **Wine/Proton**: Não suportado atualmente
  - Acompanhe issues em [CONCLUSAO_WINE.md](CONCLUSAO_WINE.md)

## Arquivos Importantes

- `cmd/injector/injector_windows.go` - Injector funcional
- `cmd/dll/main.go` - DLL principal
- `CONCLUSAO_WINE.md` - Análise técnica Wine/Proton
- `WINE_INJECTION.md` - Detalhes de limitações
