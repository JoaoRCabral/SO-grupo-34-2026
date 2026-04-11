#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "funcoes_auxiliares.h"


// Funcao que diz ao runner que pode executar o commando
void enviar_ok_runner(pid_t pid_do_runner) {
    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", pid_do_runner);
    
    int fd_res = open(pipe_name, O_WRONLY);
    if (fd_res == -1) {
        perror("Erro ao abrir pipe de resposta do runner");
        return;
    }

    char ok = '1'; 
    write(fd_res, &ok, 1); 
    close(fd_res);
}