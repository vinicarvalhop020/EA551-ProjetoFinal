%{
#include "especifica_12.tab.h"
#include <string.h>
#include <ctype.h>

char* trim(char *str) {
    char *end;
    char *start = str;
    while(isspace((unsigned char)*start)) {
        start++;
    }
    if(*start == 0) {
        *str = '\0';
        return str;
    }
    end = start + strlen(start) - 1;
    while(end > start && isspace((unsigned char)*end)) {
        end--;
    }
    *(end + 1) = '\0';
    if (str != start) {
        memmove(str, start, strlen(start) + 1);
    }
    return str;
}
%}

%option noyywrap

%x VALORES

EOL             (\r\n|\n|\r)

metodo_http     (GET|POST|PUT|DELETE|OPTIONS|TRACE|HEAD|CONNECT|PATCH)
versao_http     HTTP\/[0-9]+\.[0-9]+
caminho         \/[^ \t\r\n]*
campo           ^[a-zA-Z][a-zA-Z0-9-]*
dois_pontos     :
virgula         ,

valor_aspas     \"([^\"\\\r\n]|\\.)*\"
valor_parenteses \([^)]*\)
valor_simples   [^,\r\n"()]+
valor           ({valor_aspas}|{valor_parenteses}|{valor_simples})+

Comentario      ^#[^\r\n]*
linha_invalida  ^:.*{EOL}
campo_invalido  ^(([0-9][a-zA-Z0-9_-]*)|([a-zA-Z][a-zA-Z0-9_-]*_[a-zA-Z0-9_-]*)).*
%%

<INITIAL>{metodo_http}      { yylval.nome_var = strdup(yytext); return METODO_HTTP; }
<INITIAL>{versao_http}      { yylval.nome_var = strdup(yytext); return VERSAO_HTTP; }
<INITIAL>{caminho}          { yylval.nome_var = strdup(yytext); return CAMINHO; }
<INITIAL>{campo}            { yylval.nome_var = strdup(yytext); return CAMPO; }

<*>{dois_pontos}            { BEGIN(VALORES); return DOIS_PONTOS; }

<VALORES>[ \t]*{valor}            {
    char* val_com_espacos = strdup(yytext);
    yylval.nome_var = trim(val_com_espacos);
    return VALOR;
}

<VALORES>{virgula}          { return VIRGULA; }

<*>{Comentario}             { BEGIN(INITIAL); return COMENTARIO; }

<INITIAL>{linha_invalida}   { printf("Linha inválida\n"); }

<INITIAL>{campo_invalido}   { printf("Campo inválido\n"); }

<*>[ \t]                    ;
<*>{EOL}                    { BEGIN(INITIAL); return NOVA_LINHA; }
%%