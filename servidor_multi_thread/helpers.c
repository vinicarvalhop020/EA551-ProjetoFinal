#include <ctype.h>
#include "helpers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @details Decodifica uma string URL-encoded.
 * Substitui %HH por seus caracteres correspondentes e '+' por espaço.
 * @param dst Ponteiro para o buffer de destino onde a string decodificada será armazenada.
 * @param src Ponteiro para a string URL-encoded de origem.
 */
void urldecode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if ((*src == '%') &&
            ((a = src[1]) && (b = src[2])) &&
            (isxdigit(a) && isxdigit(b))) {
            
            if (a >= 'a') a -= 'a'-'A';
            if (a >= 'A') a -= ('A' - 10);
            else a -= '0';
            
            if (b >= 'a') b -= 'a'-'A';
            if (b >= 'A') b -= ('A' - 10);
            else b -= '0';
            
            *dst++ = 16*a+b;
            src+=3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

/**
 * @details Atualiza a senha de um usuário em um arquivo de senhas.
 * @param path_arquivo Caminho para o arquivo de senhas.
 * @param usuario Nome do usuário cuja senha será atualizada.
 * @param nova_senha_plana Nova senha em texto plano.
 * @return 0 em caso de sucesso, -1 em caso de erro.
 */
int atualizar_arquivo_senha(const char *path_arquivo, const char *usuario, const char *nova_senha_plana) {

    // Abre o arquivo para leitura
    FILE *fp = fopen(path_arquivo, "r");
    if (!fp) return -1;

    // Buffer para armazenar as linhas do arquivo 
    char linhas[200][1024]; //200 usuários max e 1024 chars por linha
    int total_linhas = 0;
    int usuario_encontrado = 0;
    char buffer[1024]; //buffer para pegar o conteudo do arquivo de senhas
    
    // Lê todo o arquivo para a memória loada no array linhas
    while (fgets(buffer, sizeof(buffer), fp) && total_linhas < 200) {
        buffer[strcspn(buffer, "\n")] = 0;
        
        char temp[512];
        strcpy(temp, buffer);
        
        //o ponteiro sep aponta para o caractere ':' na string temp, esse caractere separa o nome do usuário do hash da senha
        char *sep = strchr(temp, ':');
        if (sep) {
            *sep = '\0'; // Isola o nome do usuário
            if (strcmp(temp, usuario) == 0) { //temp aqui é o nome do usuário

                usuario_encontrado = 1;
                char salt[20];
                strcpy(salt, "$6$"); // Usando SHA-512
                const char *alfanun = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789./";
                
                // Gera 8 caracteres aleatórios
                for(int i=3; i<11; i++) {
                    salt[i] = alfanun[rand() % 64];
                }
                salt[11] = '\0';

                // Gera o novo hash usando crypt
                char *novo_hash = crypt(nova_senha_plana, salt);
                
                // Salva a nova linha: usuario:novo_hash
                snprintf(linhas[total_linhas], 1024, "%s:%s\n", usuario, novo_hash);
            } else {
                // Não é o usuário, mantém a linha original
                snprintf(linhas[total_linhas], 1024, "%s\n", buffer);
            }
        } else {
            // Linha inválida ou vazia, mantém
             snprintf(linhas[total_linhas], 1024, "%s\n", buffer);
        }
        total_linhas++;
    }
    fclose(fp);

    if (!usuario_encontrado) return -1;

    // Abre o arquivo para escrita e sobrescreve com as novas linhas
    fp = fopen(path_arquivo, "w");
    if (!fp) return -1;

    for(int i=0; i<total_linhas; i++) {
        fputs(linhas[i], fp); //puts escreve a linha no arquivo
    }
    fclose(fp);
    return 0;
}

/**
 * @details Retorna o tipo de conteúdo com base na extensão do arquivo.
 * @param path Caminho do arquivo.
 * @return String representando o tipo de conteúdo.
 */
char *get_content_type(const char *path) {
    // Extrai a extensão do arquivo
    const char *dot = strrchr(path, '.'); //avança até o ponto da extensão Ex: arquivo.txt -> .txt
    if (!dot) return "application/octet-stream"; // Padrão se não tiver extensão

    if (strcmp(dot, ".html") == 0 || strcmp(dot, ".htm") == 0) return "text/html";
    if (strcmp(dot, ".txt") == 0) return "text/plain";
    if (strcmp(dot, ".css") == 0) return "text/css";
    if (strcmp(dot, ".js") == 0) return "application/javascript";
    if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(dot, ".png") == 0) return "image/png";
    if (strcmp(dot, ".gif") == 0) return "image/gif";
    if (strcmp(dot, ".pdf") == 0) return "application/pdf";
    if (strcmp(dot, ".tif") == 0 || strcmp(dot, ".tiff") == 0) return "image/tiff";

    return "application/octet-stream"; 
}

