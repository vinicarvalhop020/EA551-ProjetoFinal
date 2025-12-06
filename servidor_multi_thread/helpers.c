#include <ctype.h>
#include "helpers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Decodifica URL (ex: "user%40email" -> "user@email", "a+b" -> "a b")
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

int atualizar_arquivo_senha(const char *path_arquivo, const char *usuario, const char *nova_senha_plana) {
    FILE *fp = fopen(path_arquivo, "r");
    if (!fp) return -1;

    // Buffer para armazenar as linhas do arquivo (simplificado para o Lab)
    // Em produção, usaríamos arquivo temporário para evitar corrupção
    char linhas[200][1024]; 
    int total_linhas = 0;
    int usuario_encontrado = 0;
    char buffer[1024]; //buffer para pegar o conteudo do arquivo de senhas
    
    // 1. Lê todo o arquivo para a memória
    while (fgets(buffer, sizeof(buffer), fp) && total_linhas < 200) {
        // Remove \n para processamento
        buffer[strcspn(buffer, "\n")] = 0;
        
        // Verifica se essa linha é a do usuário
        char temp[512];
        strcpy(temp, buffer);
        
        char *sep = strchr(temp, ':');
        if (sep) {
            *sep = '\0'; // Isola o nome do usuário
            if (strcmp(temp, usuario) == 0) {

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
                // Não é o usuário, mantém a linha original (adiciona \n de volta)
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

    // 2. Reescreve o arquivo com os dados atualizados
    fp = fopen(path_arquivo, "w");
    if (!fp) return -1;

    for(int i=0; i<total_linhas; i++) {
        fputs(linhas[i], fp);
    }
    fclose(fp);
    return 0;
}


char *get_content_type(const char *path) {
    // Extrai a extensão do arquivo
    const char *dot = strrchr(path, '.'); //avança até o ponto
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

    return "application/octet-stream"; // Fallback [cite: 1748]
}

