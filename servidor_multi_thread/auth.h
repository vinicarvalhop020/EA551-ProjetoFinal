#include "server_utils.h"

#define AUTH_OK 0
#define AUTH_REQUIRED 401  
#define AUTH_FORBIDDEN 403
#define AUTH_INTERNAL_ERROR 500

int verificar_autorizacao(RequestState *req, char *caminho_recurso);
int encontra_primeiro_htaccess(char *path_htaccess, char *caminho_recurso);
int read_htaccess(char *path_htaccess, char *password_path);
int validar_usuario_arquivo(char * password_path, char *usuario, char *senha);
void resposta_401_unauthorized(RequestState *req, char *realm); 