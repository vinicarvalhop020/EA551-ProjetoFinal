#include "auth.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "base64.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <crypt.h>     
#include <sys/stat.h>
#include <libgen.h>    
#include <errno.h>

extern char *web_path; // Caminho raiz do servidor global


int read_htaccess(char *path_htaccess, char *password_path){
    //abre o arquivo .htaccess em modo leitura
    FILE *file = fopen(path_htaccess, "r");
    if (file == NULL) {
        return -1; 
    }
    //le o arquivo e salva o caminho no buffer password_path
    if (fgets(password_path, 256, file) == NULL) {
        fclose(file);
        return -1; 
    }

    //remove o caractere de nova linha do final da string, se presente
    size_t len = strlen(password_path);
    if (len > 0 && password_path[len - 1] == '\n')
        password_path[len - 1] = '\0';
    
    fclose(file);
    return 0;
}

int validar_usuario_arquivo(char * password_path, char *usuario, char *senha){

    //abre o arquivo de senhas em modo leitura
    FILE *file = fopen(password_path, "r");
    if (file == NULL) {
        return -1; 
    }

    char linha[256];

    //le o arquivo de senhas linha por linha
    //a condicao de parada é quando chega no final do arquivo pois fgets retorna NULL
    while (fgets(linha, sizeof(linha), file)) {

        //remove o \n no final da linha
        linha[strcspn(linha, "\n")] = 0;

        char *sep = strchr(linha, ':'); //ponteiro do separador aponta para o caractere de divisao user:password
        if (sep == NULL) {
            continue; 
        }

        
        *sep = '\0'; //faz a substituicao de : para \0 para quebrar a string 
        char *usuario_arquivo = linha; //ponteiro aponta para o usuario no comeco da linha 
        char *hash = sep + 1; //O servidor guarda a senha criptografa com salt


        if (strcmp(usuario, usuario_arquivo) == 0) { //compara o usuario fornecido com o usuario do arquivo
            char *senha_gerada = crypt(senha, hash); //gera a senha criptografada a partir da senha fornecida + o salt do hash armazenado
            if (strcmp(senha_gerada, hash) == 0) { //compara a senha do banco com a senha fornecida
                fclose(file);
                return 1; 
            } else {
                fclose(file); //senha errada, usuario certo
                return 0; 
            }
        }
    }

    fclose(file);
    return 0; 
}

int encontra_primeiro_htaccess(char *path_htaccess, char *caminho_recurso){
    /*
    retorna 0 se encontrar o .htaccess
    -1 se nao encontrar (nao tem protecao)
    */

    //a estrategia é ir subindo na arvore de diretorios ate achar o primeiro .htaccess
    struct stat st;
    char caminho_atual[512];
    char temp_path[512]; //temp para usar com dirname, ele modifica a string passada

    strncpy(temp_path, caminho_recurso, 512);
    char *dir_inicial = dirname(temp_path); //pega o diretorio do recurso requisitado
    strncpy(caminho_atual, dir_inicial, 512);

    while(strncmp(caminho_atual, web_path, strlen(web_path)) == 0){ //enquanto nao for a raiz
        //debug ir printando o caminho atual
        printf("Procurando .htaccess em: %s\n", caminho_atual);
        snprintf(path_htaccess, 512, "%s/.htaccess", caminho_atual); //cria um caminho possivel para o .htaccess
        if (stat(path_htaccess, &st) == 0) {
            return 0; //encontrou o .htaccess
        }
        //sobe um nivel na arvore de diretorios
        char *dir_pai = dirname(caminho_atual);
        strcpy(caminho_atual, dir_pai); //atualiza o caminho atual para o diretorio pai
    }
    return -1; //nao encontrou nenhum .htaccess
}

int verificar_autorizacao(RequestState *req, char *caminho_recurso){
    //verifica se no caminho para o recurso requisitado tem .htaccess
    //o arquivo dominante é o .htaccess mais proximo do recurso requisitado
    char path_htaccess[512];
    printf("DEBUG AUTH: Iniciando busca de .htaccess para %s\n", caminho_recurso);
    if (encontra_primeiro_htaccess(path_htaccess, caminho_recurso) == -1){
        printf("DEBUG AUTH: Nenhum .htaccess encontrado. Acesso publico liberado.\n");
        return AUTH_OK; //nao tem protecao
    }
    //le o .htaccess para pegar o caminho do arquivo de senhas
    printf("DEBUG AUTH: .htaccess encontrado em: %s\n", path_htaccess);
    if (read_htaccess(path_htaccess, req->password_file) == -1){
        return AUTH_INTERNAL_ERROR; //erro ao ler o .htaccess
    }

    //Realm 
    snprintf(req->realm, sizeof(req->realm), "Acesso Restrito");

    //verifica se o cliente enviou credenciais

    if (strlen(req->auth_header) == 0){
        return AUTH_REQUIRED; //nao enviou credenciais
    }

    //pega a senha codificada do header Authorization: Basic
    char *encoded_password = req->auth_header + 6; //pula "Basic "
    //decodifica a senha usando o decoder do base64
    char decoded[200];

    if (base64_decode(encoded_password, strlen(encoded_password), decoded) != 0){
        return AUTH_INTERNAL_ERROR; //erro ao decodificar
    }

    //separa usuario e senha
    char *sep = strchr(decoded, ':'); //sep aponta para o caractere de divisao user:password
    if (sep == NULL){
        return AUTH_REQUIRED; //formato invalido
    }
    *sep = '\0'; //faz a substituicao de : para \0 para quebrar a string
    strncpy(req->usuario_auth, decoded, sizeof(req->usuario_auth)); //salva na struct RequestState o usuario decodificado
    strncpy(req->senha_auth, sep + 1, sizeof(req->senha_auth)); //salva na struct RequestState a senha decodificada

    //valida a senha do usuario com o arquivo de senhas
    if (validar_usuario_arquivo(req->password_file, req->usuario_auth, req->senha_auth) == 1){
        req->authenticated = 1; //autenticado com sucesso
        return AUTH_OK;
    } else {
        return AUTH_REQUIRED; //usuario ou senha invalidos
    }

}

void resposta_401_unauthorized(RequestState *req, char *realm) {
    char corpo[512];
    int tamanho_corpo = snprintf(corpo, sizeof(corpo),
        "<html><head><title>401 Authorization Required</title></head>\r\n"
        "<body><h1>401 Acesso Restrito</h1>"
        "<p>Voce precisa se autenticar para acessar %s.</p></body></html>\r\n", 
        realm);

    char cabecalho[512];
    int len = snprintf(cabecalho, sizeof(cabecalho),
        "HTTP/1.1 401 Authorization Required\r\n"
        "Date: %s"
        "Server: Servidor HTTP Vinicius\r\n"
        "WWW-Authenticate: Basic realm=\"%s\"\r\n"
        "Content-Type: text/html\r\n"
        "Content-Length: %d\r\n"
        "Connection: keep-alive\r\n" 
        "\r\n",
        formatar_data(),
        realm,
        tamanho_corpo
    );

    escrever_cabecalho(req, cabecalho, len);
    escrever_corpo(req, corpo, tamanho_corpo);
}

