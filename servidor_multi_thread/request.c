#include "request.h"

#define MAX_PATH 512

extern char *formatar_data();

void GET_OU_HEAD(RequestState *req, char *path, int socket_cliente) {
    char path_final[MAX_PATH];
    
    if (stat_path(req, path) == -1) return;

    if (S_ISDIR(req->statinfo.st_mode)) {
        // Tenta resolver para index.html
        if (resolve_directory_index(req, path, path_final, sizeof(path_final)) == -1) {
            // Se falhar (403/404), envia o erro gerado imediatamente
            write(socket_cliente, req->buf_cabecalho, req->len_cabecalho);
            write(socket_cliente, req->buf_corpo, req->len_corpo);
            return;
        }
        // Atualiza stat para pegar o tamanho do index.html (não da pasta)
        if (stat_path(req, path_final) == -1) return;
        
    } else if (S_ISREG(req->statinfo.st_mode)) { 
        // É arquivo normal
        strncpy(path_final, path, MAX_PATH);
        
    } else {
        // Arquivo especial (device, etc)
        error_handler(req, 403);
        write(socket_cliente, req->buf_cabecalho, req->len_cabecalho);
        write(socket_cliente, req->buf_corpo, req->len_corpo);
        return;
    }

    if (can_read_file(req, path_final) == -1) {
        // Se falhar permissão leitura
        write(socket_cliente, req->buf_cabecalho, req->len_cabecalho);
        write(socket_cliente, req->buf_corpo, req->len_corpo);
        return;
    }

    req->content_type = get_content_type(path_final);

    // Gera o cabeçalho 200 OK
    cabecalho_sucesso(req); 
    
    // Envia cabeçalho
    write(socket_cliente, req->buf_cabecalho, req->len_cabecalho);
        
    // Log
    if (req->fd_log != -1) {
        dprintf(req->fd_log, "REQUEST: %s %s\n", req->requisicao, req->recurso);
        write(req->fd_log, req->buf_cabecalho, req->len_cabecalho);
        write(req->fd_log, "\n---\n", 5);
    }

    // Envia Corpo (Streaming) se não for HEAD
    if (!req->is_head) {
        int fd = open(path_final, O_RDONLY);
        if (fd != -1) {
            enviar_arquivo_chunks(socket_cliente, fd);
            close(fd);
        }
    }
    
    limpar_buffers_resposta(req);
}

/**
 * @details Processa requisição OPTIONS
 * primeiro faz o log da requisição, e depois escreve o cabeçalho padrão
 * para OPTIONS. que tem como objetivo informar os métodos suportados pelo servidor. 
 * @param req Struct referente ao estado da requisição
 */
void OPTIONS(RequestState *req){
    if (req->fd_log != -1) {
        dprintf(req->fd_log, "REQUEST: %s %s\n", req->requisicao, req->recurso);
    }

    // 2. Resposta Padrão
    char cabecalho[512];
    int len = snprintf(cabecalho, sizeof(cabecalho),
        "HTTP/1.1 200 OK\r\n"
        "Date: %s" 
        "Server: Servidor HTTP ver. 0.1 de Vinicius\r\n"
        "Content-Length: 0\r\n"
        "Allow: GET, HEAD, OPTIONS, TRACE, POST\r\n" // Adicionei POST na lista de permitidos
        "\r\n", 
        formatar_data()
    );
    escrever_cabecalho(req, cabecalho, len);
}

void TRACE(RequestState *req){
    
    // 1. Log da Requisição (Consistência)
    if (req->fd_log != -1) {
        dprintf(req->fd_log, "REQUEST: %s %s\n", req->requisicao, req->recurso);
    }

    // 2. Monta o corpo (Eco da requisição)
    char corpo[1024]; // Aumentei um pouco
    int len_corpo = snprintf(corpo, sizeof(corpo),
        "%s %s HTTP/1.1\r\nHost: %s\r\n\r\n",
        req->requisicao, req->recurso, req->host);

    // 3. Monta o cabeçalho
    char cabecalho[512];
    int len_cabecalho = snprintf(cabecalho, sizeof(cabecalho),
        "HTTP/1.1 200 OK\r\n"
        "Date: %s" 
        "Server: Servidor HTTP ver. 0.1 de Vinicius\r\n"
        "Content-Type: message/http\r\n" // <--- CORREÇÃO: Tipo correto para TRACE
        "Content-Length: %d\r\n" 
        "\r\n",
        formatar_data(),
        // removeu req->content_type daqui
        len_corpo 
    );
    
    escrever_cabecalho(req, cabecalho, len_cabecalho);
    escrever_corpo(req, corpo, len_corpo);
}

void POST(RequestState *req, char *path){
    /*
      Processa formulário de troca de senha.
      Formato esperado no corpo (x-www-form-urlencoded):
      usuario=...&senha_antiga=...&senha_nova=...&confirma_senha=...
    */

    // --- 1. LOG DA REQUISIÇÃO (NOVIDADE) ---
    // Grava "REQUEST: POST /admin/trocar_senha.html" no log.txt antes de qualquer coisa
    if (req->fd_log != -1) {
        dprintf(req->fd_log, "REQUEST: %s %s\n", req->requisicao, req->recurso);
        // Opcional: registrar o tamanho para debug
        // dprintf(req->fd_log, "Content-Length: %d\n", req->len_body); 
    }
    // ---------------------------------------

    // 2. Validar se tem corpo
    if (req->len_body == 0) {
        html_error(req, 400, "Bad Request: Corpo vazio");
        return;
    }

    // 3. Preparar variáveis para o parse
    char f_user[100] = {0};
    char f_old[100] = {0};
    char f_new[100] = {0};
    char f_conf[100] = {0};

    // Fazemos uma cópia pois strtok modifica a string
    char body_copy[4096];
    size_t copy_len = (req->len_body < sizeof(body_copy)) ? req->len_body : sizeof(body_copy)-1;
    strncpy(body_copy, req->corpo_post, copy_len);
    body_copy[copy_len] = '\0';
    
    // 4. Parsear os campos (chave=valor&chave=valor)
    char *par = strtok(body_copy, "&");
    while (par != NULL) {
        char *eq = strchr(par, '=');
        if (eq) {
            *eq = '\0';
            char *key = par;
            char *val_encoded = eq + 1;
            char val_decoded[256];
            
            urldecode(val_decoded, val_encoded); // Decodifica %20, %40, etc.

            // Mapeia para as variáveis locais
            if (strcmp(key, "usuario") == 0) strcpy(f_user, val_decoded);
            else if (strcmp(key, "senha_antiga") == 0) strcpy(f_old, val_decoded);
            else if (strcmp(key, "senha_nova") == 0) strcpy(f_new, val_decoded);
            else if (strcmp(key, "confirma_senha") == 0) strcpy(f_conf, val_decoded);
        }
        par = strtok(NULL, "&");
    }

    // 5. Validações Lógicas
    if (strlen(f_user) == 0 || strlen(f_old) == 0 || strlen(f_new) == 0) {
        html_error(req, 400, "Campos faltando no formulario");
        return;
    }

    if (strcmp(f_new, f_conf) != 0) { 
        html_error(req, 400, "Erro: A nova senha e a confirmacao nao conferem");
        return;
    }

    // 6. Encontrar arquivo de senhas correto (Logica do .htaccess)
    char path_htaccess[512];
    char path_password_file[512];

    printf("Procurando .htaccess a partir de: %s\n", path); // Debug no terminal
    if (encontra_primeiro_htaccess(path_htaccess, path) == -1) {
        html_error(req, 403, "Erro: Este diretorio nao esta protegido. Nenhuma senha para trocar.");
        return;
    }
    
    if (read_htaccess(path_htaccess, path_password_file) == -1) {
        html_error(req, 500, "Erro interno: Falha ao ler configuracao de senhas (.htaccess invalido)");
        return;
    }

    // 7. Autenticar (Validar se a senha antiga está certa)
    if (validar_usuario_arquivo(path_password_file, f_user, f_old) == 0) {
        html_error(req, 403, "Erro: Usuario invalido ou senha antiga incorreta");
        return;
    }

    // 8. Atualizar a senha no arquivo
    if (atualizar_arquivo_senha(path_password_file, f_user, f_new) == 0) {
        // Sucesso! Retorna página bonita
        char corpo[512];
        int len = snprintf(corpo, sizeof(corpo), 
            "<html><head><title>Sucesso</title></head>"
            "<body><h1>Senha Alterada com Sucesso!</h1>"
            "<p>A senha para o usuario <b>%s</b> foi atualizada.</p>"
            "<p><a href=\"javascript:history.back()\">Voltar</a></p></body></html>", f_user);
        
        char cab[512];
        int lenc = snprintf(cab, sizeof(cab), 
            "HTTP/1.1 200 OK\r\n"
            "Date: %s"
            "Content-Type: text/html\r\n" // Resposta do POST é sempre HTML
            "Content-Length: %d\r\n\r\n", formatar_data(), len);
        
        escrever_cabecalho(req, cab, lenc);
        escrever_corpo(req, corpo, len);
    } else {
        html_error(req, 500, "Erro interno ao gravar a nova senha");
    }
}