#include <crypt.h>

void urldecode(char *dst, const char *src);
int atualizar_arquivo_senha(const char *path_arquivo, const char *usuario, const char *nova_senha_plana);
char *get_content_type(const char *path);