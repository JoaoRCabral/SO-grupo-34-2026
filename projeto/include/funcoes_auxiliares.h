#ifndef FUNCOES_AUXILIARES_H
#define FUNCOES_AUXILIARES_H

#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>

// Identificadores das políticas
#define POLICY_FIFO 1  // first in first out
#define POLICY_LIFO 2  // last in first out
#define POLICY_PRIO 3  // prioridade de id (id menor tem prioridade)
#define POLICY_RNDR 4  // round robin

// strings que são aceites no terminal
#define STRING_FIFO "FIFO"
#define STRING_LIFO "LIFO"
#define STRING_PRIO "PRIO"
#define STRING_RNDR "RNDR"

#define QUANTUM 5 // para o Round Robin



typedef struct msg {
    int type;                           // Tipo de pedido (1 -> Submetido, 2-> Em Execução, 3-> Terminar controlador, 4 -> Notificacao comando executado, 5 -> comando metido para executar no Round Robin )
    int user_id;                        // Identificador do utilizador 
    pid_t pid_runner;                   // PID do runner
    char command[1024];                 // O comando e argumentos 
    struct timeval tempo_submissao;     // para medir a duracao do comando
    struct timeval tempo_inicio;        // para estatisticas finais
    // struct timeval tempo_inicio_quantum;// tempo no inicio do quantum para o round robin             
    // pid_t pid_filho;                    // pid do filho para o round robin
    // int iniciado;                       // int (1 ou 0) para sbaer se o processo já foi iniciado para o round robin
} Msg;

typedef struct lista{
    Msg mensagem;
    struct lista *proximo;
} Lista;


void enviar_ok_runner(pid_t pid_do_runner);
void enviar_nao_runner(pid_t pid_do_runner);
void adicionar_lista(Lista **inicio, Msg m, int policy);
void listar_estado(pid_t pid_runner, Lista *exec_list, Lista *sched_list);
Msg remover_da_lista(Lista **inicio, pid_t pid);
Msg extrair_proximo(Lista **inicio);
void escrever_log(struct timeval *fim, Msg m);


void print_chamada_sistema(int fd, char *str);
void notificacao_execucao(Msg m);
void notificacao_espera(Msg m);
void notificao_terminou(Msg m);
void notificacao_recusado(pid_t pid);
void notificacao_shutdown(pid_t pid);
void notificacao_promocao(Msg m);
void notificacao_retoma(Msg m);
void notificacao_inicial_controller(int max_parallel, int policy);


void executar(char *comando);
void executar_aux(char *comando);


double time_diff(struct timeval start, struct timeval end);
void atualizar_estatisticas(Msg m, struct timeval tempo_fim);
void relatorio_final();


#endif