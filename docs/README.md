# ro-ui

Sistema de UI customizada para Ragnarok Online usando injeção de DLL e Lua scripting.

## Funcionalidades

- ✅ Injeção de DLL em Ragexe.exe (Windows nativo e Wine/Proton)
- 🚧 Hooks para funções de UI do cliente
- 🚧 API Lua para criar janelas customizadas
- 🚧 Envio de pacotes de rede via scripts
- 🚧 Leitura de arquivos do cliente

## Compatibilidade

- **Windows**: Windows 7+ (32-bit e 64-bit) ✅ **FUNCIONAL**
- **Linux**: Wine, Proton, GE-Proton ✅ **FUNCIONAL** (via Nemo patch)
- **Ragexe**: Testado com cliente 2024-10-02

💡 **RECOMENDADO**: Use o patch Nemo para máxima compatibilidade entre plataformas. Veja [SOLUCAO_NEMO.md](SOLUCAO_NEMO.md).

## Build

### Requisitos

- Go 1.25+
- MinGW (i686-w64-mingw32-gcc) para compilação cross-platform da DLL

### Compilar

```bash
# Compilar tudo (DLL + injector)
make build

# Apenas DLL (Windows 32-bit)
make build-dll

# Apenas injector (plataforma atual)
make build-injector

# Limpar builds
make clean
```

## Uso

### Método 1: Nemo Patch (Recomendado - Funciona em Windows E Linux)

1. **Compile a DLL**:
   ```bash
   make build-dll
   ```

2. **Baixe o Nemo**: http://nemo.herc.ws/downloads/

3. **Aplique o patch**:
   - Abra Ragexe.exe no Nemo
   - Ative o patch "Use Custom DLL"
   - Selecione o arquivo `nemo-ro-ui.txt`
   - Salve o executável patcheado

4. **Instale**:
   - Substitua Ragexe.exe pelo patcheado
   - Copie `build/ro-ui.dll` para o diretório do Ragnarok
   - Inicie o jogo normalmente

✅ **Funciona em Windows, Wine, Proton e GE-Proton**

Veja [SOLUCAO_NEMO.md](SOLUCAO_NEMO.md) para detalhes completos.

### Método 2: Injector em Runtime (Apenas Windows)

1. **Compile o projeto**:
   ```bash
   make build
   ```

2. **Inicie o Ragexe.exe** normalmente

3. **Execute o injector**:
   ```bash
   ./build/injector.exe
   ```

⚠️ **Não funciona no Wine/Proton** - Use o Método 1 para Linux.

## Estrutura do Projeto

```
ro-ui/
├── cmd/
│   ├── dll/          # Código fonte da DLL injetada
│   └── injector/     # Código fonte do injector
├── pkg/
│   └── memory/       # Utilitários de manipulação de memória
├── scripts/          # Scripts auxiliares
├── build/            # Binários compilados
├── analysis/         # Análise reversa do Ragexe
└── Makefile          # Build automation
```

## Desenvolvimento

### Próximos passos

- [ ] Implementar hooks inline para funções de UI
- [ ] Criar API Lua básica
- [ ] Parser de pacotes de rede
- [ ] Sistema de janelas customizadas
- [ ] Hot-reload de scripts Lua

### Debugging

Para habilitar logs de debug do Wine:

```bash
WINEDEBUG=+loaddll WINEDLLOVERRIDES="ro-ui=n,b" wine Ragexe.exe
```

### Limitações Conhecidas

- **Injeção via ptrace no Wine**: Não suportada devido a limitações da virtualização 32-bit. Use `WINEDLLOVERRIDES`.
- **GE-Proton**: Requer configuração manual das opções de lançamento no Steam.

Veja [WINE_INJECTION.md](WINE_INJECTION.md) para detalhes técnicos.

## Documentação

- [ARCHITECTURE.md](ARCHITECTURE.md) - Arquitetura do sistema
- [PLANO_IMPLEMENTACAO.md](PLANO_IMPLEMENTACAO.md) - Plano de implementação
- [ESCOPO_EXTENSAO.md](ESCOPO_EXTENSAO.md) - Escopo estendido com scripting
- [WINE_INJECTION.md](WINE_INJECTION.md) - Detalhes técnicos de injeção no Wine

## Licença

MIT

## Autor

Nicolas Leonardo - nleonascimento96@gmail.com
