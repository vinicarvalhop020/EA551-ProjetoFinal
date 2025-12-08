#include "parser.h"
#include "server_utils.h"
#define TIMEOUT_M_SECS 20
void buscar_parametros_http(char *buffer, int indice);
void buscar_valor_campo(char *nome_campo, char *buffer);
void read_request(Server_utilities *server, int *controle_timeout, RequestState *req);