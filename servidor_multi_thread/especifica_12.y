%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdbool.h>
    #include "parser.h"

    int yylex();
    int yyerror(const char *s);

    Campo *lista_campos = NULL;
    ParametroHTTP *lista_parametros_http = NULL;

    void adicionar_campo(char *nome);
    void adicionar_valor(char *campo_nome, char *valor_nome);
    void remove_campo(char *nome);
    void imprime_valores();
    void imprime_parametros_http();
    void adicionar_parametro_http(char *parametro);
    void free_lista_campos();
    void free_lista_parametros_http();
    char campo_atual[100];
%}


%union {
    char *nome_var; 
}

%token <nome_var> METODO_HTTP VERSAO_HTTP CAMINHO CAMPO VALOR
%token DOIS_PONTOS VIRGULA NOVA_LINHA
%token COMENTARIO 

%%


prog_fonte : linha_http linhas 
          |
          linhas 
          ;
linhas : linha linhas 
       |
       linha 
       | comentario linhas
       ;
linha_http : METODO_HTTP CAMINHO VERSAO_HTTP NOVA_LINHA {
        adicionar_parametro_http($1);
        adicionar_parametro_http($2);
        adicionar_parametro_http($3);
    }
    ;

linha : nova_entrada valores NOVA_LINHA
      | NOVA_LINHA { strcpy(campo_atual, ""); }
      | error NOVA_LINHA { 
          yyerrok;
          remove_campo(campo_atual); 
          if (strlen(campo_atual) > 0) 
              printf("O campo %s possui valores invalidos\n", campo_atual);
      }
      ;

valores :
        |
        valores VIRGULA VALOR {adicionar_valor(campo_atual, $3);}
        |
        VALOR {adicionar_valor(campo_atual, $1);}
        ;

nova_entrada : CAMPO DOIS_PONTOS { 
        adicionar_campo($1); 
        strcpy(campo_atual, $1);
    }
    ;

comentario : COMENTARIO NOVA_LINHA
    ;

%%

void adicionar_parametro_http(char *parametro) {
    ParametroHTTP *novo_param = malloc(sizeof(ParametroHTTP));
    strncpy(novo_param->valor, parametro, 99);
    novo_param->valor[99] = '\0';
    novo_param->prox = NULL;
    
    if (lista_parametros_http == NULL) {
        lista_parametros_http = novo_param;
    } else {
        ParametroHTTP *ultimo = lista_parametros_http;
        while (ultimo->prox != NULL) {
            ultimo = ultimo->prox;
        }
        ultimo->prox = novo_param;
    }
}

void adicionar_campo(char *nome){
    Campo *atual = lista_campos;
    while (atual != NULL) {
        if (strcmp(atual->nome, nome) == 0) {
            return;
        }
        atual = atual->prox;
    }
    Campo *novo_campo = malloc(sizeof(Campo));
    strcpy(novo_campo->nome, nome);
    novo_campo->valores = NULL;
    novo_campo->prox = NULL;
    if (lista_campos == NULL) {
        lista_campos = novo_campo;
    } else {
        Campo *ultimo_campo = lista_campos;
        while (ultimo_campo->prox != NULL) {
            ultimo_campo = ultimo_campo->prox;
        }
        ultimo_campo->prox = novo_campo;
    }
}

void adicionar_valor(char *campo_nome, char *valor_nome){
    Campo *campo_atual = lista_campos;
    while (campo_atual != NULL) {
        if (strcmp(campo_atual->nome, campo_nome) == 0) {
            Valor *novo_valor = malloc(sizeof(Valor));
            strcpy(novo_valor->nome, valor_nome);
            novo_valor->prox = NULL; 
            if (campo_atual->valores == NULL) {
                campo_atual->valores = novo_valor;
            } else {
                Valor *ultimo_valor = campo_atual->valores;
                while (ultimo_valor->prox != NULL) {
                    ultimo_valor = ultimo_valor->prox;
                }
                ultimo_valor->prox = novo_valor;
            }
            return;
        }
        campo_atual = campo_atual->prox;
    }
}

void imprime_valores() {
    printf("\n=== CAMPOS HTTP ===\n");
    Campo *atual_campo = lista_campos;
    while (atual_campo != NULL) {
        printf("Campo: %s\n", atual_campo->nome);
        printf("Valores:\n");
        Valor *atual_valor = atual_campo->valores;
        while (atual_valor != NULL) {
            printf("  - %s\n", atual_valor->nome);
            atual_valor = atual_valor->prox;
        }
        printf("\n");
        atual_campo = atual_campo->prox;
    }
}

void imprime_parametros_http() {
    printf("=== LINHA DE REQUISIÇÃO HTTP ===\n");
    ParametroHTTP *atual = lista_parametros_http;
    printf("Parâmetros da requisição:\n");
    while (atual != NULL) {
        printf("  - %s\n", atual->valor);
        atual = atual->prox;
    }
    printf("\n");
}

void remove_campo(char *nome) {
    Campo *atual = lista_campos;
    Campo *anterior = NULL;

    while (atual != NULL) {
        if (strcmp(atual->nome, nome) == 0) {
            if (anterior == NULL) {
                lista_campos = atual->prox;
            } else {
                anterior->prox = atual->prox;
            }

            Valor *atual_valor = atual->valores;
            while (atual_valor != NULL) {
                Valor *temp = atual_valor;
                atual_valor = atual_valor->prox;
                free(temp);
            }

            free(atual);
            return;
        }
        anterior = atual;
        atual = atual->prox;
    }
}

void free_lista_campos() {
    Campo *atual = lista_campos;
    while (atual != NULL) {
        Campo *temp_campo = atual;
        atual = atual->prox;

        Valor *atual_valor = temp_campo->valores;
        while (atual_valor != NULL) {
            Valor *temp_valor = atual_valor;
            atual_valor = atual_valor->prox;
            free(temp_valor);
        }

        free(temp_campo);
    }
    lista_campos = NULL;
}

void free_lista_parametros_http() {
    ParametroHTTP *atual = lista_parametros_http;
    while (atual != NULL) {
        ParametroHTTP *temp = atual;
        atual = atual->prox;
        free(temp);
    }
    lista_parametros_http = NULL;
}

int yyerror(const char *s) {
    return 0;
}