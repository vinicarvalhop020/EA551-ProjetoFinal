import os
import sys
import crypt
import stat

# --- CONFIGURAÇÕES DE USUÁRIOS ---
# Admin Nível 1
creds_admin = [
    ("vinicius", "123"), 
    ("admin", "admin123")
]

# Admin Nível 2 (Segredos 2 - Novo Arquivo!)
creds_segredos2 = [
    ("chefe", "topsecret"), 
    ("vinicius", "senha_especial") # Mesmo usuário, senha diferente em outra área!
]

# Alunos
creds_alunos = [
    ("vinicius", "abc"), 
    ("maria", "12345"), 
    ("joao", "senha_do_joao")
]
# ---------------------------------

def gerar_hash_senha(senha_plana):
    """Gera hash SHA-512 com salt aleatório."""
    salt = crypt.mksalt(crypt.METHOD_SHA512)
    return crypt.crypt(senha_plana, salt)

def criar_arquivo_senhas(caminho_arquivo, credenciais):
    """Escreve o arquivo de senhas no formato user:hash."""
    try:
        with open(caminho_arquivo, "w") as f:
            for user, pwd in credenciais:
                hash_pwd = gerar_hash_senha(pwd)
                f.write(f"{user}:{hash_pwd}\n")
        print(f"[OK] Senhas geradas em: {caminho_arquivo}")
    except IOError as e:
        print(f"[ERRO] Falha ao escrever senhas: {e}")

def configurar_htaccess(webspace_root, sub_dir, password_file_abs):
    """Cria o .htaccess apontando para o arquivo de senhas absoluto."""
    target_dir = os.path.join(webspace_root, sub_dir)
    htaccess_path = os.path.join(target_dir, ".htaccess")
    
    # Garante que o diretório existe
    if not os.path.exists(target_dir):
        try:
            os.makedirs(target_dir)
        except OSError:
            print(f"[ERRO] Não foi possível criar diretório: {sub_dir}")
            return

    try:
        with open(htaccess_path, "w") as f:
            f.write(password_file_abs)
        print(f"[OK] .htaccess configurado em: {sub_dir}")
    except IOError as e:
        print(f"[ERRO] Falha ao escrever .htaccess: {e}")

def aplicar_permissao(caminho, modo_chmod, descricao):
    """Aplica permissões específicas via chmod."""
    if os.path.exists(caminho):
        os.chmod(caminho, modo_chmod)
        print(f"[OK] {descricao}: {caminho}")
    else:
        try:
            if descricao == "Removendo execução (pasta)":
                os.makedirs(caminho, exist_ok=True)
            else:
                os.makedirs(os.path.dirname(caminho), exist_ok=True)
                with open(caminho, "w") as f:
                    f.write("Arquivo de teste de permissao.")
            
            os.chmod(caminho, modo_chmod)
            print(f"[CRIADO+OK] {descricao}: {caminho}")
        except Exception as e:
            print(f"[ERRO] Falha ao aplicar permissão em {caminho}: {e}")

def main():
    if len(sys.argv) < 2:
        print("Uso: python3 configura_webspace.py <caminho_do_webspace>")
        sys.exit(1)

    webspace_arg = sys.argv[1]
    webspace_abs = os.path.abspath(webspace_arg)
    project_root = os.path.dirname(webspace_abs)
    senhas_dir = os.path.join(project_root, "senhas")

    print(f"--- Configurando Ambiente ---")
    print(f"Webspace: {webspace_abs}")
    print(f"Senhas Dir: {senhas_dir}")

    # 1. Resetar permissões iniciais
    print("\n>>> Resetando permissões iniciais...")
    for root, dirs, files in os.walk(webspace_abs):
        for d in dirs:
            os.chmod(os.path.join(root, d), 0o755)
        for f in files:
            os.chmod(os.path.join(root, f), 0o644)
    
    # 2. Gerar Pasta e Arquivos de Senha
    print("\n>>> Gerando Senhas...")
    if not os.path.exists(senhas_dir):
        os.makedirs(senhas_dir)
    
    pass_admin = os.path.join(senhas_dir, ".pass_admin")
    pass_segredos2 = os.path.join(senhas_dir, ".pass_segredos2") # <--- NOVO ARQUIVO
    pass_alunos = os.path.join(senhas_dir, ".pass_alunos")
    
    criar_arquivo_senhas(pass_admin, creds_admin)
    criar_arquivo_senhas(pass_segredos2, creds_segredos2) # <--- GERA O NOVO ARQUIVO
    criar_arquivo_senhas(pass_alunos, creds_alunos)

    # 3. Configurar .htaccess (Caminhos Absolutos)
    print("\n>>> Configurando .htaccess...")
    
    # Admin Raiz (Usa pass_admin)
    configurar_htaccess(webspace_abs, "admin", pass_admin)
    
    # Admin Profundo (AGORA USA pass_segredos2!)
    configurar_htaccess(webspace_abs, "admin/segredos/segredos2", pass_segredos2)
    
    # Alunos (Usa pass_alunos)
    configurar_htaccess(webspace_abs, "alunos", pass_alunos)

    # 4. Aplicar Permissões de Teste
    print("\n>>> Aplicando Permissões de Teste...")
    
    # sem_leitura.txt -> Sem permissão de Leitura
    caminho_txt1 = os.path.join(webspace_abs, "sem_leitura.txt")
    aplicar_permissao(caminho_txt1, 0o000, "Removendo leitura (arquivo)")

    # texto2.html -> Sem permissão de Leitura
    caminho_txt2 = os.path.join(webspace_abs, "dir1/texto2.html")
    aplicar_permissao(caminho_txt2, 0o000, "Removendo leitura (arquivo)")

    # dir2 -> Sem permissão de Leitura na pasta
    caminho_dir2 = os.path.join(webspace_abs, "dir2")
    aplicar_permissao(caminho_dir2, 0o111, "Removendo leitura (pasta)")

    # pasta_bloqueada -> Sem permissão de Execução
    caminho_bloq = os.path.join(webspace_abs, "pasta_bloqueada")
    aplicar_permissao(caminho_bloq, 0o444, "Removendo execução (pasta)")
    
    print("\n--- Configuração Concluída com Sucesso ---")

if __name__ == "__main__":
    main()