#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include "funcoes_auxiliares.h"
#include <signal.h>


Lista *executing_list = NULL;
Lista *scheduled_list = NULL;
Lista *shutdown_list = NULL; // para as pessoas que pedirem shutdown


int main(int argc, char* argv[]) {

    if (argc < 3) {
        print_chamada_sistema(STDERR_FILENO,"Argumentos a menos! -> $ ./controller <comandos-em-paralelo> <política-de-escalonamento>\nPolíticas aceites:\nFIFO -> first in first out\nLIFO -> last in first out\nPRIO -> prioridade de id ( menor id tem maior prioridade)\nRAND -> random\nRNDR -> Round Robin\n ");
        return 1;
    }

    int policy;
    if (strcmp(argv[2], STRING_FIFO) == 0) policy = POLICY_FIFO;
    else if (strcmp(argv[2], STRING_LIFO) == 0) policy = POLICY_LIFO;
    else if (strcmp(argv[2], STRING_PRIO) == 0) policy = POLICY_PRIO;
    else if (strcmp(argv[2], STRING_RAND) == 0) policy = POLICY_RAND;
    else if (strcmp(argv[2], STRING_RNDR) == 0) policy = POLICY_RNDR;
    else {
        print_chamada_sistema(STDERR_FILENO,"Política inválida! Use: FIFO, LIFO, PRIO, RAND ou RNDR\n");
        return 1;
    }

    int max_parallel = atoi(argv[1]);
    int active_commands = 0;
    int shutdown = 0;
    
     // Criar e abrir para leitura o pipe do servidor
    mkfifo("tmp/SERVIDOR", 0644);
    int fd_fifo = open("tmp/SERVIDOR", O_RDWR);
    notificacao_inicial_controller(max_parallel,policy);

    Msg m;
    while (read(fd_fifo, &m, sizeof(Msg)) > 0 || active_commands > 0) {
        
        // 1. Pedido de Execução (-e)
        if (m.type == 1) { 
            if (!shutdown) {
                gettimeofday(&m.tempo_submissao, NULL);
                if (active_commands < max_parallel) {
                    gettimeofday(&m.tempo_inicio, NULL);
                    adicionar_lista(&executing_list, m,POLICY_FIFO,NULL,0);
                    notificacao_execucao(m);
                    enviar_ok_runner(m.pid_runner);
                    active_commands++;
                } else {
                    int *execucao = criar_lista_users_executando(active_commands,&executing_list,policy);
                    adicionar_lista(&scheduled_list, m,policy,execucao,active_commands);
                    if (execucao != NULL) free(execucao);
                    notificacao_espera(m);
                }
            }
            else{
                enviar_nao_runner(m.pid_runner);
                notificacao_recusado(m.pid_runner);
            }
        }
        
        // 2. Consulta de Estado (-c) 
        else if (m.type == 2) listar_estado(m.pid_runner, executing_list, scheduled_list);
        
        // 3. Shutdown (-s)
        else if (m.type == 3) {
            shutdown = 1;
            adicionar_lista(&shutdown_list, m, POLICY_FIFO,NULL,0);
            notificacao_shutdown(m.pid_runner);
        }
        
        // 4. Notificação de Comando executado
        else if (m.type == 4) {
            struct timeval tempo_fim;
            gettimeofday(&tempo_fim, NULL);
            Msg original = remover_da_lista(&executing_list, m.pid_runner);
            atualizar_estatisticas(original, tempo_fim);
            escrever_log(&tempo_fim, original);
            notificao_terminou(original);
            active_commands--;

            if (scheduled_list != NULL) {
                Msg proxima = extrair_proximo(&scheduled_list,policy);
                gettimeofday(&proxima.tempo_inicio, NULL);
                adicionar_lista(&executing_list, proxima,POLICY_FIFO,NULL,0);
                enviar_ok_runner(proxima.pid_runner);
                notificacao_promocao(proxima);
                active_commands++;
            }
        }

        if (shutdown && active_commands == 0 && scheduled_list == NULL) {
            break;
        }
    }

    // avisa os runners que estao a espera bloqueados por terem dado open para leitura no pipe
    while (shutdown_list != NULL) {
        Msg runner_s = extrair_proximo(&shutdown_list,policy);
        enviar_nao_runner(runner_s.pid_runner); //desbloquei a o runner que estava a espera no read
    }


    close(fd_fifo);
    unlink("tmp/SERVIDOR");
    relatorio_final();
    print_chamada_sistema(STDOUT_FILENO, "[.] SHUTDOWN --- Controller encerrado com sucesso.\n\n");
    return 0;
}