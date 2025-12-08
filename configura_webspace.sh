#!/bin/bash

# Verifica argumentos
if [ -z "$1" ]; then
    echo "Uso: $0 <caminho_do_webspace>"
    exit 1
fi

# 1. Resolver caminhos absolutos
WEBSPACE_ARG="$1"
WEBSPACE_ABS=$(realpath "$WEBSPACE_ARG")
PROJECT_ROOT=$(dirname "$WEBSPACE_ABS")
SENHAS_DIR="$PROJECT_ROOT/senhas"

echo "--- Configurando Ambiente ---"
echo "Webspace: $WEBSPACE_ABS"
echo "Senhas Dir: $SENHAS_DIR"

# Função auxiliar para adicionar usuário ao arquivo de senha
add_user() {
    local arquivo="$1"
    local user="$2"
    local pass="$3"
    local hash=$(openssl passwd -6 "$pass")
    echo "$user:$hash" >> "$arquivo"
}

# Função auxiliar para criar dummy file se não existir
ensure_file() {
    local file="$1"
    if [ ! -e "$file" ]; then
        mkdir -p "$(dirname "$file")"
        echo "Arquivo de teste criado automaticamente." > "$file"
        echo "[CRIADO] $file"
    fi
}

# Função auxiliar para criar diretório se não existir
ensure_dir() {
    local dir="$1"
    if [ ! -d "$dir" ]; then
        mkdir -p "$dir"
        echo "[CRIADO] $dir"
    fi
}

# ---------------------------------------------------------
# 2. Resetar permissões iniciais (chmod 755 e 644)
# ---------------------------------------------------------
echo -e "\n>>> Resetando permissões iniciais..."
if [ -d "$WEBSPACE_ABS" ]; then
    find "$WEBSPACE_ABS" -type d -exec chmod 755 {} \;
    find "$WEBSPACE_ABS" -type f -exec chmod 644 {} \;
else
    echo "Erro: O diretório $WEBSPACE_ABS não existe."
    exit 1
fi

# ---------------------------------------------------------
# 3. Gerar Pasta e Arquivos de Senha
# ---------------------------------------------------------
echo -e "\n>>> Gerando Senhas..."
rm -rf "$SENHAS_DIR"
mkdir -p "$SENHAS_DIR"

PASS_ADMIN="$SENHAS_DIR/.pass_admin"
PASS_SEGREDOS2="$SENHAS_DIR/.pass_segredos2"
PASS_ALUNOS="$SENHAS_DIR/.pass_alunos"
PASS_DIR4="$SENHAS_DIR/.pass_dir4"  # <--- NOVO ARQUIVO

# Admin Nível 1
add_user "$PASS_ADMIN" "vinicius" "123"
add_user "$PASS_ADMIN" "admin" "admin123"
echo "[OK] Senhas geradas em: .pass_admin"

# Admin Nível 2 (Segredos 2)
add_user "$PASS_SEGREDOS2" "chefe" "topsecret"
add_user "$PASS_SEGREDOS2" "vinicius" "senha_especial"
echo "[OK] Senhas geradas em: .pass_segredos2"

# Alunos
add_user "$PASS_ALUNOS" "vinicius" "abc"
add_user "$PASS_ALUNOS" "maria" "12345"
add_user "$PASS_ALUNOS" "joao" "senha_do_joao"
echo "[OK] Senhas geradas em: .pass_alunos"

# Dir4 (Teste de Recursividade Profunda)
add_user "$PASS_DIR4" "vinicius" "senha_dir4"  # <--- NOVO USUÁRIO
echo "[OK] Senhas geradas em: .pass_dir4"

# ---------------------------------------------------------
# 4. Configurar .htaccess (Caminhos Absolutos)
# ---------------------------------------------------------
echo -e "\n>>> Configurando .htaccess..."

config_htaccess() {
    local subdir="$1"
    local passfile="$2"
    local target="$WEBSPACE_ABS/$subdir"
    
    mkdir -p "$target"
    echo "$passfile" > "$target/.htaccess"
    echo "[OK] .htaccess em: $subdir"
}

config_htaccess "admin" "$PASS_ADMIN"
config_htaccess "admin/segredos/segredos2" "$PASS_SEGREDOS2"
config_htaccess "alunos" "$PASS_ALUNOS"
config_htaccess "dir4" "$PASS_DIR4"  # <--- NOVO HTACCESS (Protege dir4 e filhos)

# ---------------------------------------------------------
# 5. Aplicar Permissões de Teste
# ---------------------------------------------------------
echo -e "\n>>> Aplicando Permissões de Teste..."

# Cenários Originais
FILE="$WEBSPACE_ABS/sem_leitura.txt"
ensure_file "$FILE"
chmod 000 "$FILE"
echo "[OK] chmod 000 sem_leitura.txt"

FILE="$WEBSPACE_ABS/dir1/texto2.html"
ensure_file "$FILE"
chmod 000 "$FILE"
echo "[OK] chmod 000 dir1/texto2.html"

DIR="$WEBSPACE_ABS/dir2"
ensure_dir "$DIR"
chmod 111 "$DIR"
echo "[OK] chmod 111 dir2 (Sem leitura)"

DIR="$WEBSPACE_ABS/pasta_bloqueada"
ensure_dir "$DIR"
ensure_file "$DIR/index.html"
chmod 444 "$DIR"
echo "[OK] chmod 444 pasta_bloqueada (Sem execução)"

# Novos Cenários
FILE="$WEBSPACE_ABS/teste.txt"
ensure_file "$FILE"
chmod ugo-r "$FILE"
echo "[OK] chmod ugo-r teste.txt"

DIR="$WEBSPACE_ABS/dir"
ensure_dir "$DIR"
chmod ugo-x "$DIR"
echo "[OK] chmod ugo-x ./dir"

FILE="$WEBSPACE_ABS/dir3/index.html"
ensure_file "$FILE"
chmod ugo-r "$FILE"
echo "[OK] chmod ugo-r ./dir3/index.html"

# Garante que a estrutura dir4 existe para o teste funcionar
mkdir -p "$WEBSPACE_ABS/dir4/dir41/dir411"
echo "[OK] Estrutura dir4/dir41/dir411 garantida"

FILE="$WEBSPACE_ABS/dir4/index.html"
ensure_file "$FILE"
chmod ugo-r "$FILE"
echo "[OK] chmod ugo-r ./dir4/index.html"

FILE="$WEBSPACE_ABS/dir4/welcome.html"
ensure_file "$FILE"
chmod ugo-r "$FILE"
echo "[OK] chmod ugo-r ./dir4/welcome.html"

echo -e "\n--- Configuração Concluída com Sucesso ---"
