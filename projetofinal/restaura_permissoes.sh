#!/bin/bash

# Verifica se o argumento foi passado
if [ -z "$1" ]; then
    echo "Uso: $0 <caminho_do_webspace>"
    exit 1
fi

WEBSPACE_ARG="$1"

# Verifica se o diretório existe
if [ ! -d "$WEBSPACE_ARG" ]; then
    echo "Erro: O diretório '$WEBSPACE_ARG' não existe."
    exit 1
fi

# Resolve o caminho absoluto para evitar ambiguidades
WEBSPACE_ABS=$(realpath "$WEBSPACE_ARG")

echo "--- Restaurando Permissões em: $WEBSPACE_ABS ---"

# 1. Primeiro, garantimos que o próprio dono tenha acesso total recursivamente (u+rwX)
# Isso evita erros de "Permissão Negada" ao tentar entrar nas pastas bloqueadas para listar os arquivos
chmod -R u+rwX "$WEBSPACE_ABS"

# 2. Ajusta todos os DIRETÓRIOS para 755 (drwxr-xr-x)
echo "Aplicando chmod 755 em diretórios..."
find "$WEBSPACE_ABS" -type d -exec chmod 755 {} \;

# 3. Ajusta todos os ARQUIVOS para 644 (-rw-r--r--)
echo "Aplicando chmod 644 em arquivos..."
find "$WEBSPACE_ABS" -type f -exec chmod 644 {} \;

echo "--- Concluído! ---"
echo "Todas as restrições foram removidas."
echo "Agora você pode zipar/tar a pasta '$WEBSPACE_ARG' com segurança."
