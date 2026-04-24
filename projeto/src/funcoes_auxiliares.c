#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h> 
#include <string.h> 
#include "funcoes_auxiliares.h"

// Funcao que diz ao runner que pode executar o commando
void enviar_ok_runner(pid_t pid_do_runner) {
    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", pid_do_runner);
    
    int fd_res = open(pipe_name, O_WRONLY);
    if (fd_res == -1) {
        print_chamada_sistema(STDERR_FILENO,"[!] Erro ao abrir pipe de resposta do runner\n");
        return;
    }

    char ok = '1'; 
    write(fd_res, &ok, 1); 
    close(fd_res);
}

void enviar_nao_runner(pid_t pid_do_runner) {
    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", pid_do_runner);
    
    int fd_res = open(pipe_name, O_WRONLY);
    if (fd_res == -1) {
        print_chamada_sistema(STDERR_FILENO,"[!] Erro ao abrir pipe de resposta do runner\n");
        return;
    }

    char ok = '0'; 
    write(fd_res, &ok, 1); 
    close(fd_res);
}

void adicionar_lista(Lista **inicio, Msg m, int policy) {
    Lista *novo = malloc(sizeof(Lista));
    if (novo == NULL) return;
    novo->mensagem = m;
    novo->proximo = NULL;

    // Se for LIFO, ou se a lista estiver vazia, ou se for PRIO e o novo ID for menor que o primeiro da lista
    if (*inicio == NULL || policy == POLICY_LIFO || 
       (policy == POLICY_PRIO && m.user_id < (*inicio)->mensagem.user_id)) {
        novo->proximo = *inicio;
        *inicio = novo;
        return;
    }

    Lista *atual = *inicio;
    
    if (policy == POLICY_FIFO) {
        while (atual->proximo != NULL) atual = atual->proximo;
        atual->proximo = novo;
    } 
    else if (policy == POLICY_PRIO) {
        while (atual->proximo != NULL && atual->proximo->mensagem.user_id <= m.user_id) {
            atual = atual->proximo;
        }
        novo->proximo = atual->proximo;
        atual->proximo = novo;
    }
}

void listar_estado(pid_t pid_runner, Lista *exec_list, Lista *sched_list) {
    char buffer[4096] = {0};
    char linha[256];

    if (exec_list != NULL || sched_list != NULL){

        strcat(buffer, "\n ┌──────────────────────────────────────────────────┐\n");
        strcat(buffer, " │            RELATÓRIO DE ESTADO                   │\n");
        strcat(buffer, " ├──────────────────────────────────────────────────┤\n");

        strcat(buffer, " │ [EM EXECUÇÃO]                                    │\n");
        Lista *atual = exec_list;
        while (atual) {
            sprintf(linha, " │   # Utilizador: %-4d | Comando PID: %-10d   │\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
            strcat(buffer, linha);
            atual = atual->proximo;
        }

        strcat(buffer, " ├──────────────────────────────────────────────────┤\n");
        strcat(buffer, " │ [EM ESPERA / FILA]                               │\n");
        if (sched_list == NULL) strcat(buffer, " │   (fila de espera vazia)                         │\n");
        atual = sched_list;
        while (atual) {
            sprintf(linha, " │   # Utilizador: %-4d | Comando PID: %-10d   │\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
            strcat(buffer, linha);
            atual = atual->proximo;
        }

        strcat(buffer, " └──────────────────────────────────────────────────┘\n");
    }

    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", pid_runner);
    int fd_res = open(pipe_name, O_WRONLY);
    if (fd_res != -1) {
        write(fd_res, buffer, strlen(buffer));
        close(fd_res);
    }
}

Msg remover_da_lista(Lista **inicio, pid_t pid) {
    Lista *atual = *inicio;
    Lista *anterior = NULL;
    Msg msg_encontrada;
    memset(&msg_encontrada, 0, sizeof(Msg));

    while (atual != NULL && atual->mensagem.pid_runner != pid) {
        anterior = atual;
        atual = atual->proximo;
    }

    if (atual != NULL) {
        msg_encontrada = atual->mensagem;

        if (anterior == NULL) {
            *inicio = atual->proximo;
        } else {
            anterior->proximo = atual->proximo;
        }
        free(atual);
    }

    return msg_encontrada;
}

Msg extrair_proximo(Lista **inicio) {

    Lista *escolhido = *inicio;
    *inicio = (*inicio)->proximo; 

    Msg m = escolhido->mensagem;
    free(escolhido);
    return m;
}

void escrever_log(struct timeval *fim, Msg m) {
    long seg = fim->tv_sec - m.tempo_submissao.tv_sec;
    long useg = fim->tv_usec - m.tempo_submissao.tv_usec;
    
    if (useg < 0) {
        seg--;
        useg += 1000000;
    }
    double duracao = seg + (useg / 1000000.0);

    int fd = open("log.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd != -1) {
        char buffer[256];
        int len = sprintf(buffer, "Utilizador: %d | Comando: %d | Duração: %.3f s\n", m.user_id, m.pid_runner, duracao);
        write(fd, buffer, len);
        close(fd);
    }
}

// -------------------------------------------------------------------------------------------------------------------------------------------------------

void print_chamada_sistema(int fd, char *str) {
    write(fd, str, strlen(str));
}

void notificacao_execucao(Msg m) {
    char buf[256];
    sprintf(buf, "[+] EXECUÇÃO --- comando %d do utilizador %d iniciado.\n", m.pid_runner, m.user_id);
    print_chamada_sistema(STDOUT_FILENO, buf);
}

void notificacao_espera(Msg m) {
    char buf[256];
    sprintf(buf, "[/] ESPERA --- comando %d do utilizador %d foi colocado na lista de espera.\n", m.pid_runner, m.user_id);
    print_chamada_sistema(STDOUT_FILENO, buf);
}

void notificao_terminou(Msg m) {
    char buf[256];
    sprintf(buf, "[-] TERMINADO --- comando %d foi concluído. Log registado.\n", m.pid_runner);
    print_chamada_sistema(STDOUT_FILENO, buf);
}

void notificacao_recusado(pid_t pid) {
    char buf[256];
    sprintf(buf, "[X] RECUSADO --- Pedido do runner %d recusado (Shutdown em curso).\n", pid);
    print_chamada_sistema(STDOUT_FILENO, buf);
}

void notificacao_shutdown(pid_t pid) {
    char buf[256];
    sprintf(buf, "[!] SHUTDOWN --- solicitado pelo runner %d. A aguardar fim dos processos...\n", pid);
    print_chamada_sistema(STDOUT_FILENO, buf);
}

void notificacao_promocao(Msg m){
    char buf[256];
    sprintf(buf, "[+] PROMOÇÃO --- comando %d do utilizador %d saiu da fila e iniciou execução.\n", m.pid_runner, m.user_id);
    print_chamada_sistema(STDOUT_FILENO, buf);
}

void notificacao_inicial_controller(int max_parallel, int policy){
    print_chamada_sistema(STDOUT_FILENO, "\n ┌──────────────────────────────────────────────┐\n");
    print_chamada_sistema(STDOUT_FILENO, " │ [SISTEMA] Controlador iniciado com sucesso!  │\n");
    print_chamada_sistema(STDOUT_FILENO, " ├──────────────────────────────────────────────┤\n");

    char info[256];
    sprintf(info, " │ Capacidade: %-3d comandos em paralelo         │\n", max_parallel);
    print_chamada_sistema(STDOUT_FILENO, info);

    char *policy_name;
    if(policy == POLICY_FIFO) policy_name = STRING_FIFO;
    else if (policy == POLICY_LIFO) policy_name = STRING_LIFO;
    else policy_name = STRING_PRIO;
    sprintf(info, " │ Política:   %-32s │\n", policy_name);
    print_chamada_sistema(STDOUT_FILENO, info);

    print_chamada_sistema(STDOUT_FILENO, " │ Pipe:       tmp/SERVIDOR (A aguardar...)     │\n");
    print_chamada_sistema(STDOUT_FILENO, " └──────────────────────────────────────────────┘\n\n");
}