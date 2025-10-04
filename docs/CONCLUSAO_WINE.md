# Conclusão: Injeção de DLL no Wine/Proton

## Resumo da Investigação

Após implementar e testar múltiplas abordagens, concluímos que **injeção de DLL em tempo de execução no Wine/Proton é extremamente complexa** e tem limitações fundamentais.

## Abordagens Testadas

### 1. Ptrace + LoadLibraryA ❌
**Status**: Falhou

**Problema**:
- Processos Wine 32-bit em kernel 64-bit têm tratamento especial de registradores
- RIP = 0 quando processo está em syscall
- Impossível definir instruction pointer válido sem conhecimento profundo do estado interno do Wine

### 2. WINEDLLOVERRIDES ❌
**Status**: Falhou

**Problema**:
- Wine apenas carrega DLLs listadas em WINEDLLOVERRIDES se elas estiverem nas **import tables** do executável
- Como ro-ui.dll não é referenciada pelo Ragexe.exe, ela é ignorada
- Testado e confirmado: variável de ambiente está definida corretamente, mas DLL não é carregada

### 3. Launcher que carrega DLL + executa Ragexe ❌
**Status**: Falhou

**Problema**:
- Quando o launcher usa `CreateProcess` ou `ShellExecute`, cria um **novo processo**
- A DLL carregada no launcher NÃO é herdada pelo processo filho
- DLLs não são transferidas entre processos no Windows/Wine

## Soluções Viáveis

### Solução 1: Windows Nativo ✅
**RECOMENDADO PARA DESENVOLVIMENTO**

O injector via `CreateRemoteThread` funciona perfeitamente no Windows nativo:

```bash
# No Windows
make build
./build/injector.exe
```

**Vantagens**:
- Funciona 100%
- Simples e confiável
- Permite desenvolvimento e teste rápido

### Solução 2: Proxy DLL (Futuro)
**PARA PRODUÇÃO NO WINE/PROTON**

Substituir uma DLL que o Ragexe já carrega (ex: `version.dll`) por uma nossa que:
1. Carrega ro-ui.dll
2. Faz proxy das funções originais

**Passos**:
1. Identificar DLL do sistema que Ragexe carrega (via `ldd` no Wine)
2. Criar proxy DLL que:
   - Exporta todas as funções da DLL original
   - Carrega ro-ui.dll no DllMain
   - Redireciona chamadas para DLL original
3. Substituir DLL no diretório do Ragexe

**Exemplo**: Se Ragexe carrega `version.dll`:
```
Ragexe/
├── version.dll (nossa proxy)
├── version_original.dll (DLL real do sistema)
└── ro-ui.dll
```

### Solução 3: Modificar Ragexe.exe (Futuro)
**MAIS INVASIVO, MAS DEFINITIVO**

Usar ferramentas como CFF Explorer ou LordPE para adicionar ro-ui.dll nas import tables do Ragexe.exe.

**Vantagens**:
- Funciona tanto no Windows quanto no Wine
- DLL é carregada automaticamente

**Desvantagens**:
- Requer modificação do executável
- Pode violar ToS do servidor
- Precisa ser refeito em cada atualização

## Recomendação Final

### Para Desenvolvimento (Agora)
1. Use **Windows nativo** (VM, dual-boot, ou Windows real)
2. Use o injector: `./build/injector.exe`
3. Desenvolva e teste todas as funcionalidades

### Para Produção (Futuro)
1. Implemente **Proxy DLL** para Wine/Proton
2. Teste extensivamente
3. Distribua versões separadas:
   - Windows: Injector
   - Linux: Proxy DLL

## Arquivos Relevantes

- `cmd/injector/injector_windows.go` - Injector funcional para Windows
- `cmd/launcher/main.go` - Launcher experimental (não funciona como esperado)
- `WINE_INJECTION.md` - Detalhes técnicos das limitações
- `pkg/memory/inject_linux.go` - Tentativa de ptrace (incompleta)

## Próximos Passos

1. ✅ Focar desenvolvimento no Windows
2. ⏳ Implementar hooks e funcionalidades core
3. ⏳ Criar API Lua
4. ⏳ Implementar Proxy DLL para Wine (quando projeto estiver maduro)
