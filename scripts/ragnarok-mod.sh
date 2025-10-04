#!/bin/bash

# Script para executar Ragnarok com ro-ui.dll carregada via WINEDLLOVERRIDES

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

echo "====================================="
echo "  Ragnarok com ro-ui.dll"
echo "====================================="
echo ""

# Verifica se a DLL existe
DLL_PATH="$PROJECT_DIR/build/ro-ui.dll"
if [ ! -f "$DLL_PATH" ]; then
    echo "ERRO: DLL não encontrada em $DLL_PATH"
    echo "Execute: make build-dll"
    exit 1
fi

# Copia DLL para diretório do Ragnarok
RAGNAROK_DIR="/home/leonardo/RO/Ragnarok"
if [ ! -d "$RAGNAROK_DIR" ]; then
    echo "ERRO: Diretório do Ragnarok não encontrado: $RAGNAROK_DIR"
    exit 1
fi

echo "[INFO] Copiando ro-ui.dll para $RAGNAROK_DIR"
cp "$DLL_PATH" "$RAGNAROK_DIR/"

# Verifica se as variáveis do Proton estão definidas
if [ -z "$STEAM_COMPAT_CLIENT_INSTALL_PATH" ] || [ -z "$STEAM_COMPAT_DATA_PATH" ]; then
    echo ""
    echo "ERRO: Variáveis de ambiente do Proton não estão definidas."
    echo ""
    echo "Configure em seu ~/.bashrc ou ~/.zshrc:"
    echo ""
    echo "export STEAM_COMPAT_CLIENT_INSTALL_PATH=\"/home/leonardo/.steam/debian-installation\""
    echo "export STEAM_COMPAT_DATA_PATH=\"/home/leonardo/.steam/debian-installation/steamapps/compatdata/3222764377\""
    echo ""
    exit 1
fi

# Copiar launcher para diretório do Ragnarok
LAUNCHER_SRC="$PROJECT_DIR/build/ro-ui-launcher.exe"
LAUNCHER_DST="$RAGNAROK_DIR/ro-ui-launcher.exe"

if [ ! -f "$LAUNCHER_SRC" ]; then
    echo ""
    echo "ERRO: Launcher não encontrado em $LAUNCHER_SRC"
    echo "Execute: make build-launcher"
    exit 1
fi

echo "[INFO] Copiando launcher para $RAGNAROK_DIR"
cp "$LAUNCHER_SRC" "$LAUNCHER_DST"

echo ""
echo "============================================"
echo "  Usando Launcher"
echo "============================================"
echo ""
echo "O launcher (ro-ui-launcher.exe) irá:"
echo "1. Carregar ro-ui.dll no processo"
echo "2. Executar Ragexe.exe"
echo ""
echo "Isso funciona tanto no Windows quanto no Wine/Proton"
echo ""
echo "Iniciando em 3 segundos..."
sleep 3

# Chama o script proton-run.sh com o launcher ao invés do Ragexe
/home/leonardo/.scripts/proton-run.sh "$RAGNAROK_DIR" ro-ui-launcher.exe
