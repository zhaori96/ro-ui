#!/bin/bash
# Script para aplicar patch de DLL customizada no Ragexe.exe
# Alternativa ao Nemo Patcher

set -e

# Cores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}================================${NC}"
echo -e "${GREEN}  ro-ui - Ragexe.exe Patcher${NC}"
echo -e "${GREEN}================================${NC}"
echo ""

# Verificar se executável foi passado
if [ -z "$1" ]; then
    echo -e "${RED}Erro: Caminho do Ragexe.exe não fornecido${NC}"
    echo ""
    echo "Uso: $0 <caminho/para/Ragexe.exe>"
    echo ""
    echo "Exemplo:"
    echo "  $0 ~/.steam/steam/steamapps/common/Ragnarok/Ragexe.exe"
    exit 1
fi

RAGEXE_PATH="$1"

# Verificar se arquivo existe
if [ ! -f "$RAGEXE_PATH" ]; then
    echo -e "${RED}Erro: Arquivo não encontrado: $RAGEXE_PATH${NC}"
    exit 1
fi

echo -e "${YELLOW}[1/6]${NC} Verificando executável..."
echo "      Arquivo: $RAGEXE_PATH"

# Verificar se é PE32
file "$RAGEXE_PATH" | grep -q "PE32" || {
    echo -e "${RED}Erro: Arquivo não é um executável PE32 válido${NC}"
    exit 1
}

echo -e "${GREEN}      ✓ Executável PE32 válido${NC}"

# Verificar se já está patcheado
echo ""
echo -e "${YELLOW}[2/6]${NC} Verificando se já está patcheado..."

if strings "$RAGEXE_PATH" | grep -q "ro-ui.dll"; then
    echo -e "${GREEN}      ✓ Já contém ro-ui.dll na import table${NC}"
    echo ""
    echo -e "${YELLOW}Executável já está patcheado!${NC}"
    echo "Se você quer re-aplicar, restaure o backup primeiro:"
    echo "  cp ${RAGEXE_PATH}.backup ${RAGEXE_PATH}"
    exit 0
fi

echo -e "${YELLOW}      - Não patcheado ainda${NC}"

# Fazer backup
echo ""
echo -e "${YELLOW}[3/6]${NC} Criando backup..."

BACKUP_PATH="${RAGEXE_PATH}.backup-$(date +%Y%m%d-%H%M%S)"
cp "$RAGEXE_PATH" "$BACKUP_PATH"

echo -e "${GREEN}      ✓ Backup salvo: $BACKUP_PATH${NC}"

# Verificar se temos ferramentas necessárias
echo ""
echo -e "${YELLOW}[4/6]${NC} Verificando ferramentas..."

# Instalar patchelf se necessário (para Linux binaries, mas vamos usar python)
if ! command -v python3 &> /dev/null; then
    echo -e "${RED}Erro: python3 não encontrado${NC}"
    echo "Instale com: sudo apt install python3"
    exit 1
fi

echo -e "${GREEN}      ✓ Python3 disponível${NC}"

# Criar script Python para patch
echo ""
echo -e "${YELLOW}[5/6]${NC} Aplicando patch (adicionando ro-ui.dll)..."

cat > /tmp/patch_pe_dll.py << 'PYTHON_SCRIPT'
#!/usr/bin/env python3
import sys
import struct

def add_dll_import(exe_path, dll_name, func_name):
    """Adiciona DLL à import table de um PE32"""

    with open(exe_path, 'rb') as f:
        data = bytearray(f.read())

    # Verificar assinatura PE
    if data[0:2] != b'MZ':
        print("Erro: Não é um executável válido (MZ header não encontrado)")
        return False

    # Obter offset do PE header
    pe_offset = struct.unpack('<I', data[0x3C:0x40])[0]

    # Verificar assinatura PE
    if data[pe_offset:pe_offset+4] != b'PE\x00\x00':
        print("Erro: PE signature não encontrada")
        return False

    print(f"✓ PE header encontrado em offset 0x{pe_offset:X}")

    # Esta é uma implementação simplificada
    # Para um patch completo, precisaríamos:
    # 1. Parse completo da PE structure
    # 2. Localizar IMAGE_IMPORT_DESCRIPTOR
    # 3. Adicionar nova entrada
    # 4. Atualizar offsets e sizes

    # Por enquanto, vamos apenas adicionar as strings no final do arquivo
    # e confiar que o Nemo ou outra ferramenta fará o resto

    print("AVISO: Este script requer Nemo Patcher ou ferramenta similar")
    print("       para modificação completa da import table")
    return False

if __name__ == "__main__":
    if len(sys.argv) != 4:
        print("Uso: script.py <exe> <dll> <function>")
        sys.exit(1)

    add_dll_import(sys.argv[1], sys.argv[2], sys.argv[3])
PYTHON_SCRIPT

python3 /tmp/patch_pe_dll.py "$RAGEXE_PATH" "ro-ui.dll" "Init"

# Cleanup
rm /tmp/patch_pe_dll.py

echo ""
echo -e "${YELLOW}[6/6]${NC} Resultado..."

echo ""
echo -e "${YELLOW}════════════════════════════════════════════${NC}"
echo -e "${YELLOW}  ATENÇÃO: Patch automático não implementado${NC}"
echo -e "${YELLOW}════════════════════════════════════════════${NC}"
echo ""
echo "Modificar a import table de um PE32 requer:"
echo "  - Parse completo da estrutura PE"
echo "  - Modificação de IMAGE_IMPORT_DESCRIPTOR"
echo "  - Recálculo de checksums e offsets"
echo ""
echo -e "${GREEN}Solução recomendada:${NC}"
echo ""
echo "1. Use Nemo Patcher no Wine:"
echo "   cd ~/nemo"
echo "   wine Nemo.exe"
echo ""
echo "2. No Nemo:"
echo "   - File → Open → $RAGEXE_PATH"
echo "   - Enable: 'Use Custom DLL'"
echo "   - Selecione: test/nemo-ro-ui.txt"
echo "   - Apply Selected"
echo "   - File → Save"
echo ""
echo -e "${GREEN}Ou use alternativa:${NC}"
echo "   - CFF Explorer (Wine)"
echo "   - PE-bear"
echo "   - Manual hex edit"
echo ""

# Restaurar backup já que não fizemos nada
rm "$BACKUP_PATH"
echo -e "${YELLOW}Backup removido (nenhuma modificação foi feita)${NC}"
