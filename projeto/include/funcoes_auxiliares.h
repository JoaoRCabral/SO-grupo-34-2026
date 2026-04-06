#ifndef FUNCOES_AUXILIARES_H
#define FUNCOES_AUXILIARES_H

#include <sys/types.h>

typedef struct msg {
    int type;           // Tipo de pedido (Submetido, Em Execução, Terminado)
    int user_id;        // Identificador do utilizador 
    pid_t pid_runner;   // PID do runner
    char command[1024]; // O comando e argumentos 
} Msg;


#endif