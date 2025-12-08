#include "read_request.h"
#include <string.h>
#include <pthread.h>
#include <poll.h>

extern pthread_mutex_t g_parser_mutex;

/**
 * @details Busca o parâmetro HTTP pelo índice e copia seu valor para o buffer fornecido. 
 * indice 0 = método, 1 = recurso, 2 = versão
 * @param buffer Buffer onde o valor do parâmetro será copiado.
 * @param indice Índice do parâmetro a ser buscado.
 */
void buscar_parametros_http(char *buffer, int indice){
    ParametroHTTP *atual = lista_parametros_http; 

    for (int i = 0; i < indice && atual != NULL; i++) {
        atual = atual->prox;
    }

    if (atual != NULL) {
        strcpy(buffer, atual->valor); 
    } else {
        buffer[0] = '\0'; 
    }
}

/**
 * @details Busca o valor de um campo HTTP pelo nome e copia para o buffer fornecido.
 * @param nome_campo Nome do campo HTTP a ser buscado.
 * @param buffer Buffer onde o valor do campo será copiado.
 */
void buscar_valor_campo(char *nome_campo, char *buffer){
    Campo *atual = lista_campos;
    while (atual != NULL) {
        if (strcmp(atual->nome, nome_campo) == 0) {
            if (atual->valores != NULL) {
                strcpy(buffer, atual->valores->nome);
            } else {
                buffer[0] = '\0'; 
            }
            return;
        }
        atual = atual->prox;
    }
    buffer[0] = '\0'; 
}

/**
 * @details Lê a requisição HTTP do socket, faz o parsing e popula a struct RequestState.
 * em caso de requisicao POST também lê o corpo da requisição.
 * @param server Ponteiro para a struct Server_utilities contendo informações do servidor.
 * @param controle_timeout Ponteiro para variável de controle de timeout.
 * @param req Ponteiro para a struct RequestState onde os dados da requisição serão armazenados.
 */
void read_request(Server_utilities *server, int *controle_timeout, RequestState *req){
    size_t total_bytes_lidos = 0;
    char* p_fim_cabecalho = NULL;

    // 1. Loop de leitura até encontrar \r\n\r\n
    while (p_fim_cabecalho == NULL) {

        // Configura poll para aguardar dados com timeout
        struct pollfd pfd;
        pfd.fd = server->soquete_msg;
        pfd.events = POLLIN;
        int timeout_ms = TIMEOUT_M_SECS * 1000;

        int n = poll(&pfd, 1, timeout_ms);
        
        if (n <= 0) {
            if (n == 0) printf("Thread %ld: Timeout.\n", pthread_self());
            else perror("Erro no poll");
            *controle_timeout = 1;
            break; 
        }

        if (pfd.revents & POLLIN){    
            if (total_bytes_lidos >= tamanho_buf - 1) {
                printf("Erro: Request muito longo.\n");
                *controle_timeout = 1;
                break; 
            }

            // Lê dados do socket e armazena no buffer de entrada, faz offset pelo total já lido e deixa espaço para null terminator
            ssize_t bytes_lidos_agora = read(server->soquete_msg, server->buf_entrada + total_bytes_lidos, tamanho_buf - total_bytes_lidos - 1); 

            if (bytes_lidos_agora <= 0) {
                if (bytes_lidos_agora == 0) printf("Thread %ld: Cliente desconectou.\n", pthread_self());
                else perror("Erro no read");
                *controle_timeout = 1;
                break; 
            }

            total_bytes_lidos += bytes_lidos_agora;
            server->buf_entrada[total_bytes_lidos] = '\0'; // Garante null termination
            p_fim_cabecalho = strstr(server->buf_entrada, "\r\n\r\n"); //condicão de fim do cabeçalho, strstr retorna NULL se não encontrar \r\n\r\n
        }
    } 

    if (*controle_timeout) return; 

    // Parser (Popula a Struct)
    memset(req, 0, sizeof(RequestState)); 

    pthread_mutex_lock(&g_parser_mutex);
        yy_scan_string(server->buf_entrada);
        yyparse();

        buscar_parametros_http(req->requisicao, 0);
        buscar_parametros_http(req->recurso, 1);
        buscar_valor_campo("Host", req->host);
        buscar_valor_campo("Connection", req->connection);
        buscar_valor_campo("Content-Length", req->content_length_str);
        req->len_body = atoi(req->content_length_str); 
        buscar_valor_campo("Authorization", req->auth_header);

        free_lista_campos();
        free_lista_parametros_http();
    pthread_mutex_unlock(&g_parser_mutex);

    //Lógica do POST 
    if (strcmp(req->requisicao, "POST") == 0 && req->len_body > 0) {
        
        // Proteção contra buffer overflow no destino
        if (req->len_body >= sizeof(req->corpo_post)) {
             printf("Erro: Corpo muito grande para buffer interno.\n");
             *controle_timeout = 1;
             return;
        }

        // Calcula onde termina o cabeçalho EXATAMENTE
        // p_fim_cabecalho aponta para o primeiro \r do \r\n\r\n
        long tamanho_header = (p_fim_cabecalho - server->buf_entrada) + 4; // +4 inclui o \r\n\r\n
        
        // Verifica se lemos algo além do cabeçalho (sobras)
        long bytes_sobrando = total_bytes_lidos - tamanho_header;

        // Copia o que já temos no buffer para o corpo_post
        if (bytes_sobrando > 0) {
            // Se tiver mais bytes sobrando do que o Content-Length diz, copia só o necessário
            size_t copiar = (bytes_sobrando > req->len_body) ? req->len_body : bytes_sobrando;
            memcpy(req->corpo_post, server->buf_entrada + tamanho_header, copiar);
        }

        // Se ainda falta ler dados do socket
        size_t bytes_faltam = req->len_body - bytes_sobrando;
        size_t offset = bytes_sobrando;

        //le o o que falta do corpo do POST com base em bytes_faltam
        if ((long)bytes_faltam > 0) {
            size_t lidos_post = 0;
            while (lidos_post < bytes_faltam) {
                ssize_t n = read(server->soquete_msg, req->corpo_post + offset + lidos_post, bytes_faltam - lidos_post);
                if (n <= 0) {
                    *controle_timeout = 1;
                    return;
                }
                lidos_post += n;
            }
        }
        
        req->corpo_post[req->len_body] = '\0';
        req->body = req->corpo_post; 
    }
}