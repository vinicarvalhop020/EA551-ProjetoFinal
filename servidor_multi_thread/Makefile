# Compilador C
CC = gcc
# Flags do C: 
# -g (debug), -Wall (avisos), -pthread (threads)
CFLAGS = -g -pthread -Wno-format-truncation
# Ferramentas Lex e Yacc
LEX = flex
YACC = bison
YFLAGS = -d

# Bibliotecas (linker flags)
# -lfl: Flex library
# -pthread: Threading support
# -lcrypt: Criptografia (NECESSÁRIO para auth.c e helpers.c)
LDLIBS = -lfl -pthread -lcrypt

# Nome do executável final
TARGET = servidor_multithread

# Arquivos fonte (.c)
# Note que removi 'request.c' pois parece que 'read_request.c' o substituiu
SOURCES = main.c servidor_backend.c helpers.c auth.c read_request.c base64.c request.c
# Arquivos gerados pelo Flex/Bison
GENERATED_C = especifica_12.tab.c lex.yy.c

# Objetos (.o)
OBJECTS = $(SOURCES:.c=.o) $(GENERATED_C:.c=.o)

# Header gerado pelo Bison
GENERATED_H = especifica_12.tab.h

# Regra principal
all: $(TARGET)

# Linkagem
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET) $(LDLIBS)

# Compilação genérica de .c para .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Regras para Flex e Bison
especifica_12.tab.c $(GENERATED_H): especifica_12.y parser.h
	$(YACC) $(YFLAGS) especifica_12.y

lex.yy.c: especifica_12.l $(GENERATED_H)
	$(LEX) especifica_12.l

# Limpeza
clean:
	rm -f $(TARGET) $(OBJECTS) $(GENERATED_C) $(GENERATED_H) lex.yy.c

.PHONY: all clean