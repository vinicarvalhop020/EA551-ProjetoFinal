#include "server_utils.h"
#include "parser.h"
#include "auth.h"
#include "helpers.h"
#include <sys/stat.h>
#include "auth.h"
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>

void GET_OU_HEAD(RequestState *req, char *path, int socket_cliente);
void OPTIONS(RequestState *req);
void TRACE(RequestState *req);
void POST(RequestState *req, char *path);