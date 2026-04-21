#ifndef FUNCOES_AUXILIARES_H
#define FUNCOES_AUXILIARES_H

#include <sys/types.h>
#include <unistd.h>
#include <string.h>

// Identificadores das políticas
#define POLICY_FIFO 1  // first in first out
#define POLICY_LIFO 2  // last in first out
#define POLICY_PRIO 3  // prioridade de id (id menor tem prioridade)

// strings que são aceites no terminal
#define STRING_FIFO "fifo"
#define STRING_LIFO "lifo"
#define STRING_PRIO "prio"


typedef struct msg {
    int type;           // Tipo de pedido (1 -> Submetido, 2-> Em Execução, 3-> Terminar controlador, 4 -> Notificacao comando executado )
    int user_id;        // Identificador do utilizador 
    pid_t pid_runner;   // PID do runner
    char command[1024]; // O comando e argumentos 
} Msg;

typedef struct lista{
    Msg mensagem;
    struct lista *proximo;
} Lista;


void enviar_ok_runner(pid_t pid_do_runner);
void adicionar_lista(Lista **inicio, Msg m);
void listar_estado(pid_t pid_runner, Lista *exec_list, Lista *sched_list);
void remover_da_lista(Lista **inicio, pid_t pid);
Msg extrair_proximo(Lista **inicio, int policy);

#endif