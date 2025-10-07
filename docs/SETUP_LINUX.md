# Setup de Ferramentas - Linux (Ubuntu + Proton)

## Ambiente

- **OS:** Ubuntu/Linux
- **Ragnarok:** Instalado via Steam com GE-Proton
- **Prefixo Wine:** Steam gerenciado automaticamente

## Desafio

As ferramentas de reverse engineering são **Windows-only**, mas podemos rodá-las via Wine no mesmo prefixo do Ragnarok ou usar alternativas Linux nativas.

---

## 🎯 Estratégia Recomendada

### Opção A: Ferramentas via Wine (RECOMENDADO)

Usar as ferramentas Windows rodando no Wine, idealmente no **mesmo prefixo** do Steam para acessar o processo do Ragexe.

### Opção B: Ferramentas Nativas Linux

Usar alternativas Linux quando disponíveis.

### Opção C: Máquina Virtual Windows

Setup completo no Windows para debugging mais confiável.

---

## 📦 Instalação das Ferramentas

### 1. Cheat Engine (via Wine)

**Opção A: Wine padrão do sistema**

```bash
# Instalar Wine se não tiver
sudo apt update
sudo apt install wine64 wine32 winetricks

# Baixar Cheat Engine
cd ~/Downloads
wget https://github.com/cheat-engine/cheat-engine/releases/download/7.5/CheatEngine75.exe

# Instalar
wine CheatEngine75.exe
```

**Opção B: No prefixo do Steam (MELHOR para acessar Ragexe)**

```bash
# Localizar prefixo do Steam
# Geralmente em: ~/.steam/steam/steamapps/compatdata/<APP_ID>/pfx

# Descobrir APP_ID do seu jogo
ls ~/.steam/steam/steamapps/compatdata/

# Exemplo de uso (substitua APP_ID pelo correto)
WINEPREFIX=~/.steam/steam/steamapps/compatdata/<APP_ID>/pfx wine ~/Downloads/CheatEngine75.exe
```

**Limitações:**
- ⚠️ Cheat Engine no Wine pode ter bugs de interface
- ⚠️ Pode não anexar corretamente a processos Proton

**Alternativa Linux:** `scanmem` / `GameConqueror`

```bash
sudo apt install scanmem gameconqueror

# Uso
gameconqueror
# Interface similar ao Cheat Engine
```

---

### 2. ReClass.NET (via Wine ou Mono)

**Opção A: Wine**

```bash
# Baixar ReClass.NET
cd ~/Downloads
wget https://github.com/ReClassNET/ReClass.NET/releases/download/1.2/ReClass.NET_1.2_x64.zip

# Extrair
unzip ReClass.NET_1.2_x64.zip -d ReClass.NET

# Executar
wine ReClass.NET/ReClass.NET.exe
```

**Opção B: Versão Mono (pode funcionar nativamente)**

ReClass.NET é feito em .NET, então pode rodar com Mono:

```bash
sudo apt install mono-complete

# Tentar executar
mono ReClass.NET/ReClass.NET.exe
```

**Limitações:**
- Interface pode ter problemas no Wine/Mono
- Anexar a processos pode não funcionar

---

### 3. x64dbg (via Wine)

**Instalação:**

```bash
# Baixar x32dbg (versão 32-bit para processos 32-bit)
cd ~/Downloads
wget https://github.com/x64dbg/x64dbg/releases/download/snapshot/snapshot_2024-01-01_12-00.zip

# Extrair
unzip snapshot_2024-01-01_12-00.zip -d x64dbg

# Executar versão 32-bit
wine x64dbg/release/x32/x32dbg.exe
```

**Limitações:**
- ⚠️ x64dbg no Wine é **muito instável**
- Debugging de processos Proton é problemático

**Alternativa Linux:** `gdb` com interface gráfica

```bash
sudo apt install gdb gdb-multiarch

# Interface gráfica para GDB
sudo apt install gdbgui

# Ou
sudo apt install kdbg
```

---

### 4. Ghidra (NATIVO Linux - MELHOR opção)

```bash
# Instalar Java
sudo apt install openjdk-17-jdk

# Baixar Ghidra
cd ~/Downloads
wget https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_11.0_build/ghidra_11.0_PUBLIC_20231222.zip

# Extrair
unzip ghidra_11.0_PUBLIC_20231222.zip

# Executar
cd ghidra_11.0_PUBLIC
./ghidraRun

# Abrir projeto
# File → Import → Ragexe.exe
```

✅ **Ghidra funciona perfeitamente no Linux!**

---

## 🔧 Abordagem Recomendada para Linux

### Cenário 1: Análise Estática (SEM processo rodando)

✅ **Use Ghidra (nativo Linux)**

- Análise completa do executável
- Descoberta de funções
- Criação de patterns
- Mapeamento de estruturas básicas

```bash
# Abrir Ragexe.exe no Ghidra
./ghidraRun

# Ou usar código já descompilado
cat analysis/Ragexe.exe.c | grep -A20 "UIWindow"
```

### Cenário 2: Análise Dinâmica (COM processo rodando)

Aqui ficamos limitados porque as ferramentas Windows não funcionam bem via Wine com processos Proton.

**Opções:**

#### A) Usar GDB nativo

```bash
# Encontrar PID do Ragexe
pgrep -f Ragexe.exe

# Anexar GDB
sudo gdb -p <PID>

# Examinar memória
(gdb) x/20x 0x12345678  # Ver 20 valores em hex
(gdb) set {int}0x12345678 = 100  # Modificar valor
```

#### B) Criar scripts Python para automação

```python
# read_memory.py
import struct
import os

def read_int(pid, address):
    mem_file = f"/proc/{pid}/mem"
    with open(mem_file, 'rb') as f:
        f.seek(address)
        data = f.read(4)
        return struct.unpack('i', data)[0]

# Uso
pid = 12345  # PID do Ragexe
address = 0x12345678
value = read_int(pid, address)
print(f"Value at {hex(address)}: {value}")
```

#### C) **Usar Windows VM (MELHOR para debugging)**

Setup completo no Windows para Estágio 1:

```
VirtualBox/VMware com Windows 10
├── Ragexe.exe copiado
├── Cheat Engine instalado nativamente
├── ReClass.NET instalado
└── x64dbg instalado

Após mapear estruturas → voltar para Linux
```

---

## 🎯 Estratégia HÍBRIDA (Recomendada)

### Fase 1: Análise Estática (Linux)

**Ferramentas:** Ghidra + análise manual do código descompilado

```bash
# 1. Revisar código descompilado
grep -n "UIWindow::vftable" analysis/Ragexe.exe.c
grep -n "UIBitmapButton" analysis/Ragexe.exe.c

# 2. Analisar construtor
sed -n '1120452,1120486p' analysis/Ragexe.exe.c

# 3. Documentar offsets estimados
# (já feito em analysis/structures/UIWindow.h)
```

**Resultado:** Offsets estimados, funções identificadas

### Fase 2: Validação Dinâmica (Windows VM)

**Ferramentas:** Cheat Engine, ReClass.NET, x64dbg (nativos)

```
1. Copiar Ragexe.exe para VM Windows
2. Rodar em servidor de teste
3. Usar Cheat Engine para validar offsets
4. Usar ReClass.NET para mapear estruturas
5. Usar x64dbg para breakpoints
6. Documentar descobertas
```

**Resultado:** Offsets confirmados, estruturas validadas

### Fase 3: Implementação (Linux)

**Desenvolvimento:** Linux com código validado

```bash
# Atualizar wrappers C com offsets confirmados
vim cmd/dll-wrapper/wrapper.c

# Compilar
make build-dll

# Testar no Proton
```

---

## 📋 Setup Passo-a-Passo

### Opção 1: Tudo no Linux (Limitado)

```bash
# 1. Instalar Ghidra
sudo apt install openjdk-17-jdk
# Baixar e extrair Ghidra

# 2. Instalar ferramentas auxiliares
sudo apt install scanmem gameconqueror gdb python3

# 3. Análise estática
./ghidraRun
# Importar Ragexe.exe

# 4. Para memória em runtime
pgrep Ragexe.exe
sudo gdb -p <PID>
```

**Limitações:**
- Difícil anexar a processos Proton
- Interface de debug não tão amigável

---

### Opção 2: Windows VM (RECOMENDADO)

```bash
# 1. Instalar VirtualBox
sudo apt install virtualbox

# 2. Criar VM Windows 10
# Download ISO: https://www.microsoft.com/software-download/windows10

# 3. Copiar Ragexe.exe para VM
# Compartilhar pasta ou usar pendrive

# 4. Instalar ferramentas na VM:
# - Cheat Engine
# - ReClass.NET
# - x64dbg

# 5. Fazer análise dinâmica na VM

# 6. Documentar offsets descobertos

# 7. Voltar para Linux para implementação
```

**Vantagens:**
- Ferramentas funcionam perfeitamente
- Debugging confiável
- Melhor DX (developer experience)

---

## 🎮 Configuração do Ragexe para Testes

### Problema: Ragexe está no Proton

O Ragexe só roda via Steam + Proton, difícil de debugar.

### Solução: Extrair para teste standalone

```bash
# 1. Localizar instalação do Ragnarok
ls ~/.steam/steam/steamapps/common/

# 2. Copiar para diretório de testes
cp -r ~/.steam/steam/steamapps/common/Ragnarok ~/ragnarok-test

# 3. Tentar rodar com Wine padrão (pode não funcionar)
cd ~/ragnarok-test
wine Ragexe.exe

# 4. Se não funcionar, copiar para Windows VM
```

---

## 📝 Recomendação Final

### Para Estágio 1 (Engenharia Reversa):

**Setup IDEAL:**

```
┌─────────────────────────────────────┐
│  Análise Estática: Linux            │
│  - Ghidra                            │
│  - Análise do código descompilado   │
│  - Estimativa de offsets            │
└─────────────────────────────────────┘
              ↓
┌─────────────────────────────────────┐
│  Validação Dinâmica: Windows VM     │
│  - Cheat Engine (encontrar offsets) │
│  - ReClass.NET (mapear estruturas)  │
│  - x64dbg (breakpoints, VTable)     │
└─────────────────────────────────────┘
              ↓
┌─────────────────────────────────────┐
│  Implementação: Linux               │
│  - Atualizar wrapper.c              │
│  - Compilar DLL                     │
│  - Testar no Proton                 │
└─────────────────────────────────────┘
```

### Setup Mínimo (se não quiser VM):

```bash
# Análise estática apenas
sudo apt install openjdk-17-jdk
# Baixar Ghidra

# Usar código descompilado
vim analysis/Ragexe.exe.c

# Estimar offsets manualmente
# Validar via tentativa/erro no código
```

---

## 🚀 Próximos Passos

**AGORA (sem VM):**
1. ✅ Continuar análise estática com Ghidra/código
2. ✅ Refinar offsets estimados
3. ✅ Documentar funções descobertas
4. ⏳ Criar patterns preliminares

**DEPOIS (com VM Windows):**
1. Setup VM Windows
2. Validar offsets com Cheat Engine
3. Mapear estruturas com ReClass.NET
4. Confirmar tudo

**OU:**

**ALTERNATIVA:** Você tem acesso a uma máquina Windows? Mesmo temporariamente?

---

## ❓ Decisão

Qual abordagem você prefere:

**A)** Continuar análise estática no Linux (lento mas possível)
**B)** Setup Windows VM (mais trabalho inicial, melhor resultado)
**C)** Acesso a Windows nativo (ideal)

Me diga e ajusto o próximo passo do Estágio 1!

---

**Criado em:** 2025-10-04
