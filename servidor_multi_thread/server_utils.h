#ifndef SERVER_UTILS_H
#define SERVER_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#define tamanho_buf 8192
#define tamanho_buff_cabecalho 8192
#define tamanho_buff_corpo 8192

typedef struct{

    int soquete, soquete_msg;
    struct sockaddr_in cliente;		
    struct sockaddr_in servidor;	
    socklen_t tam_endereco;
    char buf_entrada[tamanho_buf]; 
    char buf_saida[tamanho_buf];
    unsigned short porta;
    int num_conexoes;
} Server_utilities;


typedef struct {
    // Buffers de resposta
    char buf_cabecalho[tamanho_buff_cabecalho];
    char buf_corpo[tamanho_buff_corpo];
    size_t len_cabecalho;
    size_t len_corpo;

    // Variáveis de estado
    int sinal;
    int is_head;
    struct stat statinfo;

    // Dados do Parser (serão copiados das globais)
    char requisicao[20];
    char* content_type;
    char content_length_str[20];
    char connection[20];
    char recurso[100];    
    char host[100];
    char corpo_post[4096];
    char *body;
    int len_body;
    
    // Log
    int fd_log;
    int content_length;
    //campos para autenticação
    char auth_header[256];      
    char usuario_auth[100];     
    char senha_auth[100];      
    int authenticated;          
    char realm[100];            
    char password_file[256];    

} RequestState;

//prototipos de funcoes
char *formatar_data();
char *formatar_ultima_modificacao(time_t mtime);
void limpar_buffers_resposta(RequestState *req);
void escrever_cabecalho(RequestState *req, const char *data, size_t len);
void escrever_corpo(RequestState *req, const char *data, size_t len);
void cabecalho_sucesso(RequestState *req);
void html_error(RequestState *req, int code, char *mensagem);
void error_handler(RequestState *req, int code);
int stat_path(RequestState *req, const char *path);
int can_read_file(RequestState *req, const char *path);
int enviar_arquivo_chunks(int socket, int fd_arquivo);
int resolve_directory_index(RequestState *req, const char *dir, char *out, size_t outsz);
size_t return_response(RequestState *req, char *buffer_saida);
size_t process_msg(RequestState *req, char *buffer_saida, int socket_cliente);

#endif // SERVER_UTILS_H
