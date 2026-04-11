#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include "funcoes_auxiliares.h"

Lista *executing_list = NULL;
Lista *scheduled_list = NULL;


int main(int argc, char* argv[]) {

    if (argc < 3) {
        printf("Argumentos a menos! -> $ ./controller <parallel-commands> <sched-policy>\nPolíticas aceites:\nfifo -> first in first out\nlifo -> last in first out\nprio -> prioridade de id ( menor id tem maior prioridade)\n");
        return 1;
    }

    int sched_policy;
    if (strcmp(argv[2], STRING_FIFO) == 0) sched_policy = POLICY_FIFO;
    else if (strcmp(argv[2], STRING_LIFO) == 0) sched_policy = POLICY_LIFO;
    else if (strcmp(argv[2], STRING_PRIO) == 0) sched_policy = POLICY_PRIO;
    else {
        printf("Política inválida! Use: fifo, lifo ou prio\n");
        return 1;
    }

    int max_parallel = atoi(argv[1]);
    int active_commands = 0;
    int shutdown = 0;
    
    // Criar e abrir para leitura o 
    mkfifo("tmp/SERVIDOR", 0644);
    int fd_fifo = open("tmp/SERVIDOR", O_RDWR);

    Msg m;
    while (read(fd_fifo, &m, sizeof(Msg)) > 0 || active_commands > 0) {
        
        // 1. Pedido de Execução (-e)
        if (m.type == 1 && !shutdown) { 
            if (active_commands < max_parallel) {
                // Adiciona à lista de execução e avisa o runner
                // adicionar_lista(&executing_list, m);
                enviar_ok_runner(m.pid_runner);
                active_commands++;
            } else {
                // Está cheio: vai para a fila de espera
                // adicionar_lista(&scheduled_list, m);
            }
        }
        
        // 2. Consulta de Estado (-c) 
        else if (m.type == 2) { 
            // Envia para o runner o conteúdo de executing_list e scheduled_list
            // listar_estado(m.pid_runner, executing_list, scheduled_list);
        }
        
        // 3. Shutdown (-s)
        else if (m.type == 3) {
            shutdown = 1;
            printf("Shutdown solicitado. A aguardar fim dos processos ativos...\n");
        }
        
        // 4. Notificação de Comando executado
        else if (m.type == 4) {
            // Um processo terminou: remover da lista de execução
            // remover_da_lista(&executing_list, m.pid_runner);
            active_commands--;
            
            // Se houver alguém em espera e não for shutdown, promove o próximo
            if (!shutdown && scheduled_list != NULL) {
                // Msg proxima = extrair_proximo(&scheduled_list, sched_policy);
                // adicionar_lista(&executing_list, proxima);
                // enviar_ok_runner(proxima.pid_runner);
                active_commands++;
            }
        }

        // Condição de saída: recebemos ordem de fechar e já ninguém está a correr
        if (shutdown && active_commands == 0) {
            break;
        }
    }

    // Limpeza final de memória (dar free nas listas se ainda houver algo)
    close(fd_fifo);
    unlink("tmp/SERVIDOR");
    printf("Controller encerrado com sucesso.\n");
    return 0;
}