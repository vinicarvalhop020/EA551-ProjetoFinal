#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>    
#include <sys/types.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <sys/time.h>
#include "parser.h" 
#include "server_utils.h"
#include <stdlib.h>
#include <limits.h> 
#include <errno.h>
#include <pthread.h>
#include "auth.h"
#include "request.h" 

extern char *web_path;
extern char *log_file;

char *formatar_data() {
    static char buffer[100];
    time_t agora = time(NULL);
    struct tm *tm_info = localtime(&agora);
    strftime(buffer, 100, "%a %b %d %H:%M:%S %Y BRT\r\n", tm_info);
    return buffer;
}

char *formatar_ultima_modificacao(time_t mtime) {
    static char buffer[100];
    struct tm *tm_info = localtime(&mtime);
    strftime(buffer, 100, "%a %b %d %H:%M:%S %Y BRT\r\n", tm_info);
    return buffer;
}

void limpar_buffers_resposta(RequestState *req) {
    req->len_cabecalho = 0;
    req->len_corpo = 0;
    req->buf_cabecalho[0] = '\0';
    req->buf_corpo[0] = '\0';
}

void escrever_cabecalho(RequestState *req, const char *data, size_t len) {
    if (req->len_cabecalho + len > tamanho_buff_cabecalho) {
        len = tamanho_buff_cabecalho - req->len_cabecalho; 
    }
    
    if (len > 0) {
        memcpy(req->buf_cabecalho + req->len_cabecalho, data, len);
        req->len_cabecalho += len;
    }
}

void escrever_corpo(RequestState *req, const char *data, size_t len) {
    if (req->is_head) return; 
    if (req->len_corpo + len > tamanho_buff_corpo) {
        len = tamanho_buff_corpo - req->len_corpo; 
    }
    
    if (len > 0) {
        memcpy(req->buf_corpo + req->len_corpo, data, len);
        req->len_corpo += len;
    }
}

int stat_path(RequestState *req, const char *path) {
    if (stat(path, &req->statinfo) == -1) {
        error_handler(req, 404);
        return -1;
    }
    return 0;
}

int can_read_file(RequestState *req, const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd == -1) {
        error_handler(req, 403);
        return -1;
    }
    close(fd);
    return 0;
}

int resolve_directory_index(RequestState *req, const char *dir, char *out, size_t outsz) {
    struct stat aux;
    char tmp[512];
    int ultimo_errno = 0; 

    snprintf(tmp, sizeof(tmp), "%s/index.html", dir);
    if (stat(tmp, &aux) == 0) {
        strncpy(out, tmp, outsz);
        out[outsz - 1] = '\0';
        return 0;
    }

    snprintf(tmp, sizeof(tmp), "%s/welcome.html", dir);
    if (stat(tmp, &aux) == 0) {
        strncpy(out, tmp, outsz);
        out[outsz - 1] = '\0';
        return 0;
    }

    ultimo_errno = errno; 

    if (errno == EACCES || ultimo_errno == EACCES) {
        error_handler(req, 403);
    } else {
        error_handler(req, 404);
    }
    return -1;
}

void cabecalho_sucesso(RequestState *req){

    char cabecalho[512]; 
    int len = snprintf(cabecalho, sizeof(cabecalho),
        "HTTP/1.1 200 OK\r\n"
        "Date: %s"
        "Server: Servidor HTTP ver. 0.1 de Vinicius\r\n"
        "Connection: %s\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n"
        "Last-Modified: %s"
        "\r\n",
        formatar_data(),
        req->connection,
        req->content_type,
        req->statinfo.st_size,
        formatar_ultima_modificacao(req->statinfo.st_mtime)
    );

    escrever_cabecalho(req, cabecalho, len);
}

void html_error(RequestState *req, int code, char *mensagem){
    char corpo[512];

    int tamanho_corpo = snprintf(corpo, sizeof(corpo),
        "<html><head><title>%d %s</title></head>\r\n"
        "<body><h1>%d %s</h1></body></html>\r\n",
        code, mensagem, code, mensagem);

   char cabecalho[512];
   int len = snprintf(cabecalho, sizeof(cabecalho),
        "HTTP/1.1 %d %s\r\n"
        "Date: %s" 
        "Server: Servidor HTTP ver. 0.1 de Vinicius\r\n"
        "Connection: %s\r\n"
        "Content-Type: text/html\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "Content-Length: %d\r\n"
        "\r\n", // Linha final em branco
        code, mensagem,
        formatar_data(),
        req->connection,
        tamanho_corpo
    );
    escrever_cabecalho(req, cabecalho, len);

    escrever_corpo(req, corpo, tamanho_corpo);
}

void error_handler(RequestState *req, int code){
    char msg[50];
    switch(code){
        // 4xx - Client Errors
        case 400: strcpy(msg, "Bad Request"); break;
        case 401: strcpy(msg, "Unauthorized"); break;
        case 403: strcpy(msg, "Forbidden"); break;
        case 404: strcpy(msg, "Not Found"); break;
        case 405: strcpy(msg, "Method Not Allowed"); break;
        case 406: strcpy(msg, "Not Acceptable"); break;
        case 407: strcpy(msg, "Proxy Authentication Required"); break;
        case 408: strcpy(msg, "Request Timeout"); break;
        case 409: strcpy(msg, "Conflict"); break;
        case 410: strcpy(msg, "Gone"); break;
        case 411: strcpy(msg, "Length Required"); break;
        case 412: strcpy(msg, "Precondition Failed"); break;
        case 413: strcpy(msg, "Content Too Large"); break;
        case 415: strcpy(msg, "Unsupported Media Type"); break;
        case 416: strcpy(msg, "Range Not Satisfiable"); break;
        case 417: strcpy(msg, "Expectation Failed"); break;
        case 418: strcpy(msg, "(Unused)"); break;
        case 421: strcpy(msg, "Misdirected Request"); break;
        case 422: strcpy(msg, "Unprocessable Content"); break;
        case 426: strcpy(msg, "Upgrade Required"); break;
        // 5xx - Server Errors
        case 500: strcpy(msg, "Internal Server Error"); break;
        case 501: strcpy(msg, "Not Implemented"); break;
        case 502: strcpy(msg, "Bad Gateway"); break;
        case 503: strcpy(msg, "Service Unavailable"); break;
        case 504: strcpy(msg, "Gateway Timeout"); break;
        case 505: strcpy(msg, "HTTP Version Not Supported"); break;        
        default:  strcpy(msg, "Internal Server Error"); code = 500; break;
    }
    req->sinal = 1; 
    html_error(req, code, msg);
}

size_t return_response(RequestState *req, char *buffer_saida) {
    /*
    Funcao responsavel por montar a resposta final no buffer de saida
    e escrever no arquivo de log
    */
    if (req->fd_log != -1) {
        write(req->fd_log, req->buf_cabecalho, req->len_cabecalho);
        write(req->fd_log, "\n---\n", 5); 
    }
    
    size_t total_len = 0;
    if (req->len_cabecalho > 0) {
        memcpy(buffer_saida, req->buf_cabecalho, req->len_cabecalho);
        total_len += req->len_cabecalho;
    }

    if (req->is_head == 0 && req->len_corpo > 0) { // Não copia corpo se for HEAD
        memcpy(buffer_saida + total_len, req->buf_corpo, req->len_corpo);
        total_len += req->len_corpo;
    }
    
    buffer_saida[total_len] = '\0'; // Garante terminação nula
    return total_len; 
}

int check_path_security(char* resolved_path_out, char *recurso) {
    
    // Usa as globais 'web_path' e 'recurso'
    char unresolved_path[PATH_MAX];
    char resolved_web_path[PATH_MAX]; // O caminho REAL para a raiz

    // Resolve o caminho real do web_path 
    if (realpath(web_path, resolved_web_path) == NULL) {
        perror("Erro critico: realpath do web_path falhou");
        return 500;
    }

    // Constroi e resolve o caminho do recurso solicitado
    snprintf(unresolved_path, PATH_MAX, "%s%s", web_path, recurso);
    
    if (realpath(unresolved_path, resolved_path_out) == NULL) {
        if (errno == ENOENT) return 404; //nao existe
        if (errno == EACCES) return 403; //arquivo proibido
        return 404; 
    }
    
    //strstr retorna um ponteiro para a primeira ocorrencia de resolved_web_path em resolved_path_out
    //para nao ser uma tentativa se path traversal, o ponteiro retornado deve ser igual ao inicio de resolved_path_out
    if (strstr(resolved_path_out, resolved_web_path) != resolved_path_out) { 
        return 403; // Path Traversal
    }

    return 0; 
}

int ler_restante_corpo(int socket, char *buffer, size_t *total_lidos_ptr, int content_length, int header_size) {
    
    int total_esperado = header_size + content_length;
    int bytes_ja_temos = *total_lidos_ptr;
    
    // Se o que lemos no main é menor que Header + ContentLength, precisamos ler mais
    while (bytes_ja_temos < total_esperado) {
        
        // CUIDADO: Não estourar o buffer
        if (bytes_ja_temos >= tamanho_buf - 1) return -1;

        ssize_t n = read(socket, buffer + bytes_ja_temos, tamanho_buf - bytes_ja_temos - 1);
        
        if (n <= 0) return -1; // Erro ou fechou conexão
        
        bytes_ja_temos += n;
    }
    
    buffer[bytes_ja_temos] = '\0';
    *total_lidos_ptr = bytes_ja_temos; // Atualiza o total para quem chamou
    return 0;
}

int enviar_arquivo_chunks(int socket, int fd_arquivo){
    char buffer[8192];
    ssize_t n_lidos = 0;
    while ((n_lidos = read(fd_arquivo, buffer, sizeof(buffer))) > 0) {
        if (write(socket, buffer, n_lidos) <= 0) {
            return -1; // Erro de rede ou cliente fechou
        }
    }
    return 0;
}

size_t process_msg(RequestState *req, char *buffer_saida, int socket_cliente){

    /*recebe como parametros o a estrutura RequestState e o buffer de saida
    a estrutura ja foi populada e ja possui os campos necessarios*/

    req->sinal = 0;    
    req->is_head = 0;
    req->fd_log = -1;

    char resolved_path[PATH_MAX]; 

    if (strcmp(req->requisicao, "GET") == 0 || strcmp(req->requisicao, "HEAD") == 0 || strcmp(req->requisicao, "POST") == 0) {
        int error_code = check_path_security(resolved_path, req->recurso);
        if (error_code != 0) {
            error_handler(req, error_code);
        }
    } 

    req->fd_log = open(log_file, O_WRONLY | O_CREAT | O_APPEND , 0644);
    if (req->fd_log == -1) {
        perror("Falha ao abrir log_file");
    }

    printf("Resolved path: %s\n", resolved_path);
    req->content_type = get_content_type(resolved_path);

    //autenticacao
    printf("Verificando autorizacao para o recurso: %s\n", resolved_path);
    int auth_status = verificar_autorizacao(req, resolved_path);
    printf("Status da autorizacao: %d\n", auth_status);

    if (auth_status != AUTH_OK) {
        // Se não passou na autenticação:
        
        if (auth_status == AUTH_REQUIRED) {
            resposta_401_unauthorized(req, req->realm);
        } else {
            // Outros erros (ex: 500 erro interno, 403 forbidden)
            error_handler(req, auth_status);
        }
        
        size_t tamanho_total = return_response(req, buffer_saida);
        if (req->fd_log != -1) { close(req->fd_log); req->fd_log = -1; }
        return tamanho_total;
    }


    if (req->sinal == 0){
        if (strcmp(req->requisicao, "GET") == 0) {
            GET_OU_HEAD(req, resolved_path, socket_cliente);
            return 0;
        } 
        else if (strcmp(req->requisicao, "HEAD") == 0) {
            GET_OU_HEAD(req, resolved_path, socket_cliente);
        }
        else if (strcmp(req->requisicao, "OPTIONS") == 0) {
            OPTIONS(req);
        }
        else if (strcmp(req->requisicao, "TRACE") == 0) {
            TRACE(req);
        }
        else if (strcmp(req->requisicao, "POST") == 0) {
            POST(req, resolved_path);
        } 
        else {
            error_handler(req, 405); 
        }
    }

    size_t tamanho_total = return_response(req, buffer_saida);

    if (req->fd_log != -1) {
        close(req->fd_log);
        req->fd_log = -1; 
    }

    return tamanho_total;   
}