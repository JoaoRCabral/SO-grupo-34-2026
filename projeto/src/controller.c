#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include "funcoes_auxiliares.h"


int main(int argc, char* argv[]) {
    
    // Criar e abrir para leitura o 
    mkfifo("tmp/SERVIDOR", 0644);
    int fd_fifo = open("tmp/SERVIDOR", O_RDONLY);

    Msg m;
    while (read(fd_fifo, &m, sizeof(Msg)) > 0) {
        if (m.type == 1) { // Pedido de execução
            // processar_execucao(m);
        }
        else if (m.type == 2) { // Consulta de um pedido
            // listar_comandos();
        }
        else if (m.type == 3) { // fechar controller( garantir que acabam os processos que ainda nao acabaram)
            break; 
        }
    }
    unlink("tmp/SERVIDOR");
    return 0;
}