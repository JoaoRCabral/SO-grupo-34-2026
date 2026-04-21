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

void adicionar_lista(Lista **inicio, Msg m) {
    Lista *nova_msg = malloc(sizeof(Lista));
    if (nova_msg == NULL) return; 

    nova_msg->mensagem = m;
    nova_msg->proximo = NULL;

    if (*inicio == NULL) {
        *inicio = nova_msg;
    } else {
        Lista *atual = *inicio;
        while (atual->proximo != NULL) {
            atual = atual->proximo;
        }
        atual->proximo = nova_msg;
    }
}

void listar_estado(pid_t pid_runner, Lista *exec_list, Lista *sched_list) {
    char buffer[4096] = {0};
    char linha[256];

    strcat(buffer, "Executing\n");
    Lista *atual = exec_list;
    while (atual) {
        sprintf(linha, "user-id %d - command-id %d\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
        strcat(buffer, linha);
        atual = atual->proximo;
    }

    strcat(buffer, "---\nScheduled\n");
    atual = sched_list;
    while (atual) {
        sprintf(linha, "user-id %d - command-id %d\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
        strcat(buffer, linha);
        atual = atual->proximo;
    }

    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", pid_runner);
    int fd_res = open(pipe_name, O_WRONLY);
    if (fd_res != -1) {
        write(fd_res, buffer, strlen(buffer));
        close(fd_res);
    }
}

void remover_da_lista(Lista **inicio, pid_t pid) {
    Lista *atual = *inicio;
    Lista *anterior = NULL;

    while (atual != NULL && atual->mensagem.pid_runner != pid) {
        anterior = atual;
        atual = atual->proximo;
    }

    if (atual == NULL) return; // Não encontrou

    if (anterior == NULL) { // Caso de ser o primeiro da lista
        *inicio = atual->proximo;
    } else {
        anterior->proximo = atual->proximo;
    }

    free(atual); 
}

Msg extrair_proximo(Lista **inicio, int policy) {

    Lista *escolhido = NULL;
    Lista *anterior_escolhido = NULL;

    if (policy == POLICY_FIFO) {
        // O primeiro da lista é o que entrou primeiro
        escolhido = *inicio;
        *inicio = (*inicio)->proximo;
    } 

    else if (policy == POLICY_LIFO) {
        // O último da lista é o que entrou por último
        Lista *atual = *inicio;
        Lista *ant = NULL;
        while (atual->proximo != NULL) {
            ant = atual;
            atual = atual->proximo;
        }
        escolhido = atual;
        if (ant == NULL) *inicio = NULL;
        else ant->proximo = NULL;
    }
    
    else if (policy == POLICY_PRIO) {
        // Encontrar o nó com o menor user_id
        Lista *atual = *inicio;
        Lista *ant = NULL;
        escolhido = *inicio;
        Lista *ant_aux = NULL;

        while (atual != NULL) {
            if (atual->mensagem.user_id < escolhido->mensagem.user_id) {
                escolhido = atual;
                anterior_escolhido = ant_aux;
            }
            ant_aux = atual;
            atual = atual->proximo;
        }

        if (anterior_escolhido == NULL) *inicio = escolhido->proximo;
        else anterior_escolhido->proximo = escolhido->proximo;
    }

    Msg m = escolhido->mensagem;
    free(escolhido);
    return m;
}