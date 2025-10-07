#!/bin/bash

# Script para testar ro-ui.dll via Steam+GE-Proton

set -e

echo "========================================="
echo "  ro-ui - Teste POC via GE-Proton"
echo "========================================="
echo ""

# Configurações
RO_DIR="/home/leonardo/RO/Ragnarok"
PROTON_PATH="/home/leonardo/.steam/debian-installation/compatibilitytools.d/GE-Proton10-15"

# Detectar STEAM_COMPAT_DATA_PATH automaticamente (procurar compatdata do RO)
if [ -z "$STEAM_COMPAT_DATA_PATH" ]; then
    echo "Procurando prefixo do Ragnarok..."

    # Tentar encontrar automaticamente
    RO_COMPAT=$(find ~/.steam -path "*/compatdata/*/pfx/drive_c/RO" -type d 2>/dev/null | head -1)

    if [ -n "$RO_COMPAT" ]; then
        # Extrair o compatdata path
        STEAM_COMPAT_DATA_PATH=$(echo "$RO_COMPAT" | sed 's|/pfx/drive_c/RO||')
        echo "✓ Prefixo encontrado: $STEAM_COMPAT_DATA_PATH"
    else
        echo ""
        echo "ERRO: Não foi possível encontrar o prefixo do Ragnarok automaticamente."
        echo ""
        echo "Por favor, defina manualmente:"
        echo "  export STEAM_COMPAT_DATA_PATH=\"/home/leonardo/.steam/debian-installation/steamapps/compatdata/APP_ID\""
        echo ""
        echo "Onde APP_ID é o Steam App ID do Ragnarok"
        exit 1
    fi
fi

export STEAM_COMPAT_CLIENT_INSTALL_PATH="/home/leonardo/.steam/debian-installation"
export STEAM_COMPAT_DATA_PATH
export SteamAppId=${SteamAppId:-0}

echo ""
echo "Configuração:"
echo "  Ragnarok Dir: $RO_DIR"
echo "  Proton: $PROTON_PATH"
echo "  Prefixo: $STEAM_COMPAT_DATA_PATH"
echo ""

# Verificar se DLL existe
if [ ! -f "$RO_DIR/ro-ui.dll" ]; then
    echo "ERRO: ro-ui.dll não encontrada em $RO_DIR"
    echo "Execute: cp build/ro-ui.dll $RO_DIR/"
    exit 1
fi

echo "✓ DLL encontrada: $(ls -lh "$RO_DIR/ro-ui.dll" | awk '{print $5}')"

# Verificar patch Nemo
if ! strings "$RO_DIR/Ragexe.exe" | grep -q "ro-ui.dll"; then
    echo "AVISO: ro-ui.dll não encontrada na import table do Ragexe.exe"
    echo "       Nemo patch pode não ter sido aplicado corretamente"
fi

echo ""
echo "========================================="
echo "  Iniciando Ragnarok com logging..."
echo "========================================="
echo ""
echo "Pressione Ctrl+C para parar"
echo ""

# Limpar logs antigos
rm -f "$RO_DIR/ro-ui.log" "$RO_DIR/ro-ui-loaded.txt"

# Mudar para diretório do jogo
cd "$RO_DIR"

# Executar com logging habilitado
WINEDEBUG=+loaddll,+module \
PROTON_LOG=1 \
"$PROTON_PATH/proton" run Ragexe.exe 2>&1 | tee /tmp/ro-proton.log &

PROTON_PID=$!

echo "Processo iniciado (PID: $PROTON_PID)"
echo ""
echo "Aguardando 10 segundos para DLL carregar..."
sleep 10

echo ""
echo "========================================="
echo "  Verificando se DLL carregou..."
echo "========================================="
echo ""

# Verificar logs
if [ -f "$RO_DIR/ro-ui-loaded.txt" ]; then
    echo "✓ SUCESSO! Arquivo ro-ui-loaded.txt criado"
    cat "$RO_DIR/ro-ui-loaded.txt"
else
    echo "✗ Arquivo ro-ui-loaded.txt NÃO foi criado"
fi

echo ""

if [ -f "$RO_DIR/ro-ui.log" ]; then
    echo "✓ Log principal encontrado:"
    echo "---"
    head -20 "$RO_DIR/ro-ui.log"
    echo "---"
else
    echo "✗ ro-ui.log NÃO foi criado"
fi

echo ""
echo "========================================="
echo "  Verificando log do Proton..."
echo "========================================="
echo ""

if grep -qi "ro-ui" /tmp/ro-proton.log; then
    echo "✓ Menções a 'ro-ui' encontradas no log do Proton:"
    grep -i "ro-ui" /tmp/ro-proton.log
else
    echo "✗ Nenhuma menção a 'ro-ui' no log do Proton"
fi

echo ""
echo "========================================="
echo "  Instruções de Teste"
echo "========================================="
echo ""
echo "Se o jogo iniciou:"
echo "  1. Faça login com um personagem"
echo "  2. Pressione Ctrl+S para abrir janela de Skills"
echo "  3. A janela deveria aparecer em posição (400, 300)"
echo ""
echo "Depois de testar, verifique o log completo:"
echo "  cat $RO_DIR/ro-ui.log"
echo ""
echo "Para parar o jogo:"
echo "  kill $PROTON_PID"
echo ""
