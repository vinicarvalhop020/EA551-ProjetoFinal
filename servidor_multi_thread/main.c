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
#include <poll.h>
#include <pthread.h> 
#include "parser.h"
#include "server_utils.h"
#include "read_request.h"

int g_porta = 3330;

extern FILE *yyin; // para fazer com que o parser leia de um arquivo

//globais para salvar os nomes
char *web_path;
char *log_file;
volatile int g_num_threads = 0;
pthread_mutex_t g_parser_mutex = PTHREAD_MUTEX_INITIALIZER; //mutex para proteger o parser do acesso concorrente
pthread_mutex_t g_count_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * @details Função que cada thread executa para atender um cliente.
 * Lê requisições, processa e envia respostas até que o cliente feche a conexão ou ocorra um timeout/erro.
 * @param arg Ponteiro para o socket do cliente, esse é o canal de comunicação entre cliente e servidor.
 */
void *thread_atender_cliente(void *arg)
{
    int soquete_msg = *(int *)arg;
    free(arg);
    pthread_detach(pthread_self());
    printf("Thread %ld atendendo cliente (socket %d).\n", pthread_self(), soquete_msg);
    // Estruturas de dados do servidor e da requisição
    Server_utilities server; 
    server.soquete_msg = soquete_msg; 
    RequestState req_thread; 

    while (1){ 
        // Variável para indicar erro ou timeout na leitura da requisição
        int erro_ou_timeout = 0;

        memset(server.buf_entrada, 0, tamanho_buf); //seta o buffer como zero para nova leitura
        read_request(&server, &erro_ou_timeout, &req_thread); // Lê a requisição do cliente cabeçalho e corpo (se for POST)
        
        //quebra o loop se houve erro ou timeout na leitura
        if (erro_ou_timeout) {
            break; 
        }

        // Processa a mensagem e prepara a resposta
        size_t bytes_enviar = process_msg(&req_thread, server.buf_saida, server.soquete_msg); //
        write (server.soquete_msg, server.buf_saida, bytes_enviar); //envia a resposta ao cliente
        memset(server.buf_saida, 0, tamanho_buf);
        
        if (strcmp(req_thread.connection, "Close") == 0) {
            printf("Thread %ld: Cliente pediu para fechar.\n", pthread_self());
            break; 
        }
    }
    // Fecha o socket do cliente após sair do loop
    close(server.soquete_msg); 
    printf("Thread %ld: Conexão fechada. Terminando.\n", pthread_self());

    // Atualiza o contador de threads ativas variavel global logo protegida por mutex
    pthread_mutex_lock(&g_count_mutex);
    g_num_threads--;
    printf("Thread terminou. Total de threads: %d\n", g_num_threads);
    pthread_mutex_unlock(&g_count_mutex);
    
    pthread_exit(NULL);
}


/**
 * @details Função principal do servidor. Configura o socket, escuta por conexões e cria threads para atender clientes.
 * recebe os argumentos da linha de comando para porta, webspace, número máximo de threads e arquivo de log.
 * @param argc Número de argumentos da linha de comando.
 * @param argv Vetor de strings com os argumentos da linha de comando.
 * @return Código de saída do programa.
 */
int main(int argc, char *argv[]){
    
    log_file = (char *)malloc(256 * sizeof(char));

    if (argc < 5) { 
        fprintf(stderr, "Uso: %s <porta> <webspace> <num_threads> <log_file>\n", argv[0]);
        exit(1);
    }

    g_porta = atoi(argv[1]);
    web_path = argv[2]; 
    int num_max_threads = atoi(argv[3]);
    strcpy(log_file, argv[4]);

    if (num_max_threads <= 0) {
         fprintf(stderr, "Erro: Numero maximo de threads deve ser > 0.\n");
         exit(1);
    }

    strcpy(log_file, "log.txt");   

    Server_utilities server; //cria a estrutura do servidor
    // cria a logica de soquete leitura e escrita no buffer

    //cria o socket do servidor
    server.soquete = socket(AF_INET, SOCK_STREAM, 0);
    if (server.soquete < 0) {
        perror("Erro na criacao do socket");
        exit(1);
    }

    int opt = 1;
    if (setsockopt(server.soquete, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Erro no setsockopt(SO_REUSEADDR)");
        exit(1);
    }

    //configuracoes
    server.servidor.sin_family = AF_INET;
    server.servidor.sin_port = htons(g_porta);
    server.servidor.sin_addr.s_addr = INADDR_ANY;
    server.num_conexoes = 5; 
    
    if (bind(server.soquete, (struct sockaddr *)&server.servidor, sizeof(server.servidor)) < 0) {
        perror("Erro no bind");
        exit(1);
    }
    
    listen(server.soquete, server.num_conexoes);
    server.tam_endereco = sizeof(server.cliente);

    printf("Servidor HTTP rodando na porta %d\n", g_porta);

    //LOOP DO PAI
    while(1){
        
        server.soquete_msg = accept(server.soquete, (struct sockaddr *)&server.cliente, &server.tam_endereco);

        if (server.soquete_msg < 0) {
            perror("Erro no accept");
            continue; 
        }

        // Verifica se o número máximo de threads foi atingido e envia resposta de erro 503 caso positivo
        pthread_mutex_lock(&g_count_mutex);
        if (g_num_threads >= num_max_threads) {
            //numero max de requisicoes atingido
            printf("Numero maximo de threads atingido. Rejeitando conexao.\n");
            const char *response = "HTTP/1.1 503 Service Unavailable\r\n"
                                   "Content-Length: 0\r\n"
                                   "Connection: close\r\n"
                                   "\r\n\r\n";

            write(server.soquete_msg, response, strlen(response));
            close(server.soquete_msg);
            pthread_mutex_unlock(&g_count_mutex);
            continue; 
        }

        g_num_threads++; // Incrementa o contador
        printf("Thread criada. Total de threads: %d\n", g_num_threads);
        pthread_mutex_unlock(&g_count_mutex); 

        int *soquete_cliente = malloc(sizeof(int));
        *soquete_cliente = server.soquete_msg;

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, thread_atender_cliente, (void *)soquete_cliente) != 0) {
            perror("Erro ao criar thread");
            close(server.soquete_msg);
            free(soquete_cliente);
        }
    }

    close(server.soquete); 
    return 0;
}
