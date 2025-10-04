# Injeção de DLL em Wine/Proton

## Problema com Ptrace

A injeção via ptrace em processos Wine/Proton é extremamente complexa porque:

1. **Virtualização de 32-bit**: Wine executa processos Windows 32-bit em um ambiente virtualizado no Linux 64-bit
2. **Modelo de threads**: Wine usa threads de forma diferente de processos nativos Linux
3. **Estado de registradores**: Quando anexamos com ptrace, os registradores (RIP, etc.) podem estar em estados inválidos (0x0) porque o processo está em syscalls do kernel

## Soluções Alternativas

### 1. WINEDLLOVERRIDES (Recomendado para desenvolvimento)

A forma mais confiável de carregar DLLs customizadas no Wine é usar variáveis de ambiente:

```bash
WINEDLLOVERRIDES="ro-ui=n,b" wine Ragexe.exe
```

**Vantagens:**
- Simples e confiável
- Não requer privilégios root
- Funciona perfeitamente com GE-Proton

**Desvantagens:**
- Requer reiniciar o processo
- Não funciona em processos já em execução

### 2. LD_PRELOAD (Alternativa)

Para processos Wine, podemos usar LD_PRELOAD para carregar código antes do Wine iniciar:

```bash
LD_PRELOAD=/path/to/loader.so wine Ragexe.exe
```

### 3. Ptrace avançado (Complexo)

Para injeção em processos Wine já em execução, seria necessário:

1. Detectar corretamente a arquitetura (32-bit vs 64-bit)
2. Usar estruturas de registradores específicas para 32-bit (user_regs_struct_32)
3. Aguardar o processo sair de syscalls
4. Implementar tratamento especial para Wine's ntdll

## Recomendação

Para o desenvolvimento do ro-ui, **use WINEDLLOVERRIDES**:

1. Compile a DLL: `make build-dll`
2. Copie para um local acessível pelo Wine
3. Inicie o Ragexe com:
   ```bash
   WINEDLLOVERRIDES="ro-ui=n" wine Ragexe.exe
   ```

Quando o projeto estiver maduro e precisar de injeção em runtime, podemos:
- Implementar um loader nativo que usa técnicas avançadas de Wine
- Ou criar um proxy DLL que substitui uma DLL do sistema

## Próximos Passos

- [ ] Criar script launcher que configura WINEDLLOVERRIDES
- [ ] Testar carregamento da DLL via Wine
- [ ] Implementar hooks básicos para verificar que a DLL está funcionando
