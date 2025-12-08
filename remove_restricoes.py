import os
import sys

def restaurar_permissoes(webspace_root):
    """
    Restaura permissões padrão recursivamente:
    - Diretórios: 755 (rwxr-xr-x) -> Permite entrar e listar
    - Arquivos: 644 (rw-r--r--)   -> Permite ler e alterar (pelo dono)
    """
    webspace_abs = os.path.abspath(webspace_root)
    
    print(f"--- Restaurando Permissões em: {webspace_abs} ---")
    
    count_dirs = 0
    count_files = 0

    # Percorre a árvore de diretórios
    for root, dirs, files in os.walk(webspace_abs):
        # 1. Corrige Diretórios (incluindo a própria raiz e subpastas bloqueadas)
        for d in dirs:
            path = os.path.join(root, d)
            try:
                # 755: Dono(RWX), Grupo(RX), Outros(RX)
                os.chmod(path, 0o755)
                count_dirs += 1
            except Exception as e:
                print(f"[ERRO] Não foi possível corrigir pasta {path}: {e}")

        # 2. Corrige Arquivos (incluindo sem_leitura.txt)
        for f in files:
            path = os.path.join(root, f)
            try:
                # 644: Dono(RW), Grupo(R), Outros(R)
                os.chmod(path, 0o644) 
                count_files += 1
            except Exception as e:
                print(f"[ERRO] Não foi possível corrigir arquivo {path}: {e}")
    
    # Corrige a raiz do webspace também (caso esteja travada)
    try:
        os.chmod(webspace_abs, 0o755)
    except:
        pass

    print(f"\n[SUCESSO] Permissões restauradas!")
    print(f"Diretórios processados: {count_dirs}")
    print(f"Arquivos processados: {count_files}")
    print("Agora você pode compactar (zip/tar) a pasta sem perder arquivos.")

def main():
    if len(sys.argv) < 2:
        print("Uso: python3 restaura_permissoes.py <caminho_do_webspace>")
        sys.exit(1)

    webspace_arg = sys.argv[1]
    if not os.path.exists(webspace_arg):
        print(f"Erro: O diretório '{webspace_arg}' não existe.")
        sys.exit(1)

    restaurar_permissoes(webspace_arg)

if __name__ == "__main__":
    main()