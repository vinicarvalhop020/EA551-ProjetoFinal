import crypt
import os
import random
import string

# Caminho que você especificou
DIR_SENHAS = "/home/vinicarvalhop/Documents/EA551_LAB7/senhas"

# Lista de Credenciais para ADMIN (.pass_admin)
# Formato: (usuario, senha_plana)
creds_admin = [
    ("vinicius", "123"),
    ("admin", "admin123")
]

cred_admin2 = [
    ("vinicius", "abc"),  # Mesmo usuário, senha diferente
]

# Lista de Credenciais para ALUNOS (.pass_alunos)
# Adicionei a galera nova aqui:
creds_alunos = [
    ("vinicius", "abc"),      # Mesmo usuário, senha diferente
    ("aluno", "senha_aluno"),
    ("maria", "12345"),
    ("joao", "senha_do_joao"),
    ("pedro", "pedro123")
]

def gerar_arquivo_senha(nome_arquivo, credenciais):
    caminho_completo = os.path.join(DIR_SENHAS, nome_arquivo)
    
    with open(caminho_completo, "w") as f:
        for user, password in credenciais:
            # Gera um salt aleatório SHA-512 ($6$)
            salt = crypt.mksalt(crypt.METHOD_SHA512)
            # Criptografa a senha
            hash_senha = crypt.crypt(password, salt)
            # Escreve no formato user:hash
            f.write(f"{user}:{hash_senha}\n")
            
    print(f"[OK] Arquivo gerado: {caminho_completo}")
    # Mostra quem foi adicionado para conferência
    for user, _ in credenciais:
        print(f"   - Usuário adicionado: {user}")

# 1. Garante que a pasta existe
if not os.path.exists(DIR_SENHAS):
    os.makedirs(DIR_SENHAS)
    print(f"Diretório criado: {DIR_SENHAS}")

# 2. Gera os arquivos
print("--- Gerando arquivos de senha ---")
gerar_arquivo_senha(".pass_admin", creds_admin)
gerar_arquivo_senha(".pass_admin2", cred_admin2)
gerar_arquivo_senha(".pass_alunos", creds_alunos)
print("--- Concluído ---")