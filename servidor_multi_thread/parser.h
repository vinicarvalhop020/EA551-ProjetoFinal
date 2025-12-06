#ifndef PARSER_H
#define PARSER_H

//ESTRUTURA DE DADOS
typedef struct valor {
    char nome[100];
    struct valor *prox;
} Valor;

typedef struct campo {
    char nome[100];
    struct valor *valores;
    struct campo *prox;
} Campo;

typedef struct parametro_http {
    char valor[100];
    struct parametro_http *prox;
} ParametroHTTP;

extern Campo *lista_campos;
extern ParametroHTTP *lista_parametros_http;

int yyparse(void);
void yy_scan_string(const char *str); 
void buscar_valor_campo(char *nome_campo, char *buffer);
void imprime_parametros_http();
void buscar_parametros_http(char *buffer, int indice);
void imprime_valores();
void free_lista_campos();
void free_lista_parametros_http();

#endif // PARSER_H