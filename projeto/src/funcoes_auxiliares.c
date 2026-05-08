#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h> 
#include <string.h> 
#include "funcoes_auxiliares.h"

double total_tat = 0;
double total_response_time = 0;
int total_completed_tasks = 0;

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

int *criar_lista_users_executando(int active_commands,Lista **executing_list,int policy) {

    if (executing_list == NULL || *executing_list == NULL || active_commands <= 0) {
        return NULL;
    }

    int *execucao = malloc(sizeof(int) * active_commands);
    if (execucao == NULL) {
        return NULL;
    }

    Lista *aux = *executing_list;
    int i = 0;

    while (aux != NULL && i < active_commands) {
        execucao[i++] = aux->mensagem.user_id;
        aux = aux->proximo;
    }

    return execucao;
}

void adicionar_lista(Lista **inicio, Msg m, int policy,int *execucao, int n_exec) {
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

    if (policy == POLICY_RNDR) {

        Lista *anterior = NULL;

        // verifica se o user está a executar
        int esta_executando = 0;
        for (int i = 0; i < n_exec; i++) {
            if (execucao[i] == m.user_id) {
                esta_executando = 1;
                break;
            }
        }

        while (atual != NULL) {
            int atual_executando = 0;
            for (int i = 0; i < n_exec; i++) {
                if(atual->mensagem.user_id == m.user_id) esta_executando = 1; //encontrou um do mesmo id na final, logo perdeu a prioridade que poderia ter
                if (execucao[i] == atual->mensagem.user_id) {
                    atual_executando = 1;
                    break;
                }
            }
            // novo não executa passa à frente dos que executam
            if (!esta_executando && atual_executando) break;

            // novo executa fica atrás de não executa
            if (esta_executando && !atual_executando) {
                anterior = atual;
                atual = atual->proximo;
                continue;
            }
            anterior = atual;
            atual = atual->proximo;
        }

        if (anterior == NULL) {
            novo->proximo = *inicio;
            *inicio = novo;
        } else {
            novo->proximo = atual;
            anterior->proximo = novo;
        }
        return;
    }
    
    if (policy == POLICY_FIFO || policy == POLICY_RAND) {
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

//void listar_estado(pid_t pid_runner, Lista *exec_list, Lista *sched_list) {
//    char buffer[4096] = {0};
//    char linha[256];
//
//    if (exec_list != NULL || sched_list != NULL){
//
//        strcat(buffer, "\n ┌──────────────────────────────────────────────────┐\n");
//        strcat(buffer, " │            RELATÓRIO DE ESTADO                   │\n");
//        strcat(buffer, " ├──────────────────────────────────────────────────┤\n");
//
//        strcat(buffer, " │ [EM EXECUÇÃO]                                    │\n");
//        Lista *atual = exec_list;
//        while (atual) {
//            sprintf(linha, " │   # Utilizador: %-4d | Comando PID: %-10d   │\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
//            strcat(buffer, linha);
//            atual = atual->proximo;
//        }
//
//        strcat(buffer, " ├──────────────────────────────────────────────────┤\n");
//        strcat(buffer, " │ [EM ESPERA / FILA]                               │\n");
//        if (sched_list == NULL) strcat(buffer, " │   (fila de espera vazia)                         │\n");
//        atual = sched_list;
//        while (atual) {
//            sprintf(linha, " │   # Utilizador: %-4d | Comando PID: %-10d   │\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
//            strcat(buffer, linha);
//            atual = atual->proximo;
//        }
//
//        strcat(buffer, " └──────────────────────────────────────────────────┘\n");
//    }
//
//    char pipe_name[64];
//    sprintf(pipe_name, "tmp/resposta_%d", pid_runner);
//    int fd_res = open(pipe_name, O_WRONLY);
//    if (fd_res != -1) {
//        write(fd_res, buffer, strlen(buffer));
//        close(fd_res);
//    }
//}


// pus os comandos em execução e em espera exatamente como está no enunciado ,
//  nao sei se é realmente necessario ou nao, qlqr coisa apaga se esta

//corrigi o bug do buffer overflow, caso o buffer q tinha aq ultrapasse os 4096 
void listar_estado(pid_t pid_runner, Lista *exec_list, Lista *sched_list) {
    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", pid_runner);
    
    int fd_res = open(pipe_name, O_WRONLY);
    if (fd_res == -1) return;

    if (exec_list != NULL || sched_list != NULL) {
        char linha[256];
        int len;

        len = sprintf(linha, "Executing\n");
        write(fd_res, linha, len);
        
        Lista *atual = exec_list;
        while (atual) {
            len = sprintf(linha, "user-id %d\ncommand-id %d\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
            write(fd_res, linha, len);
            atual = atual->proximo;
        }

        len = sprintf(linha, "Scheduled\n");
        write(fd_res, linha, len);
        
        atual = sched_list;
        while (atual) {
            len = sprintf(linha, "user-id %d\ncommand-id %d\n", atual->mensagem.user_id, atual->mensagem.pid_runner);
            write(fd_res, linha, len);
            atual = atual->proximo;
        }
    }
    
    close(fd_res);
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




Msg extrair_proximo(Lista **inicio, int policy) {
    if(policy == POLICY_RAND && (*inicio)->proximo != NULL ){
        int tamanho = 0;
        Lista *l = *inicio;
        while (l != NULL) {
            tamanho++;
            l = l->proximo;
        }
        int indice_escolhido = rand() % tamanho;
        if(indice_escolhido != 0){
            Lista *anterior = *inicio;
            for (int i = 0; i < indice_escolhido - 1; i++) {
                anterior = anterior->proximo;
            }

            Lista *escolhido = anterior->proximo;
            anterior->proximo = escolhido->proximo; 

            Msg m = escolhido->mensagem;
            free(escolhido);
            return m;
        }
    }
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
    else if (policy == POLICY_PRIO) policy_name = STRING_PRIO;
    else policy_name = STRING_RNDR;
    sprintf(info, " │ Política:   %-32s │\n", policy_name);
    print_chamada_sistema(STDOUT_FILENO, info);

    print_chamada_sistema(STDOUT_FILENO, " │ Pipe:       tmp/SERVIDOR (A aguardar...)     │\n");
    print_chamada_sistema(STDOUT_FILENO, " └──────────────────────────────────────────────┘\n\n");
}


// --------------------------------------------------------------------------------------------------------------------------------

void executar(char *comando) {
    // ve se tem o operador dos pipes, da direita para a esquerda para a recussividade no caso de ter varios pipes
    char *ponto_pipe = strrchr(comando, '|');

    if (ponto_pipe != NULL) {
        *ponto_pipe = '\0';
        char *cmd_esq = comando;
        char *cmd_dir = ponto_pipe + 1;

        int p[2];
        pipe(p);// cria o canal

        if (fork() == 0) { 
            close(p[0]); // fecha a parte da leitura
            dup2(p[1], STDOUT_FILENO); // substituiu a escrita no ecrã pela escrita no pipe
            close(p[1]); // fechamos a parte original de escrita do pipe pois o dup2 faz uma cópia
            executar(cmd_esq);
            _exit(1);
        }

        close(p[1]); 
        dup2(p[0], STDIN_FILENO); // substituiu a leitura do teclado pela do pipe
        close(p[0]);
        executar_aux(cmd_dir);
        _exit(1);
    } else {
        // CASO SEM PIPE
        executar_aux(comando);
    }
}



void executar_aux(char *comando) {
    char *args[64];
    int i = 0;
    char *token = strtok(comando, " ");

    while (token != NULL && i < 63) {
        args[i++] = token;
        token = strtok(NULL, " ");
    }
    args[i] = NULL;

    // ver se existe os operadores >, <, 2>
    int j = 0;
    while (args[j] != NULL) {
        int encontrado = 0;
        int fd = -1;

        if (strcmp(args[j], ">") == 0) {
            fd = open(args[j+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, STDOUT_FILENO);
            encontrado = 1;
        } 
        else if (strcmp(args[j], "2>") == 0) {
            fd = open(args[j+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, STDERR_FILENO);
            encontrado = 1;
        } 
        else if (strcmp(args[j], "<") == 0) {
            fd = open(args[j+1], O_RDONLY);
            dup2(fd, STDIN_FILENO);
            encontrado = 1;
        }
        if (encontrado == 1) {
            if (fd != -1) close(fd);

            // meter tudo o que esta a frente do nome do ficheiro para tras para contar no comando a executar
            int k;
            for (k = j; args[k+2] != NULL; k++) {
                args[k] = args[k+2];
            }
            args[k] = NULL; 
        }
        else j++;
    }

    execvp(args[0], args);
    _exit(1);
}


// ----------------------------------------------------------------------------------------



double time_diff(struct timeval start, struct timeval end) {
    return (double)(end.tv_sec - start.tv_sec) + (double)(end.tv_usec - start.tv_usec) / 1000000.0;
}

void atualizar_estatisticas(Msg m, struct timeval tempo_fim) {
    double tat = time_diff(m.tempo_submissao, tempo_fim); // turn around time
    double resp = time_diff(m.tempo_submissao, m.tempo_inicio); // average response time
    
    total_tat += tat;
    total_response_time += resp;
    total_completed_tasks++;
}


void relatorio_final() {
    char buffer[256]; // Buffer para formatar as linhas com variáveis
    
    //nao podemos usar printfs , de acordo com o faq

    print_chamada_sistema(STDOUT_FILENO, "\n ┌──────────────────────────────────────────────┐\n");
    print_chamada_sistema(STDOUT_FILENO,   " │        ESTATÍSTICAS DE DESEMPENHO            │\n");
    print_chamada_sistema(STDOUT_FILENO,   " ├──────────────────────────────────────────────┤\n");
    
    if (total_completed_tasks > 0) {
        char linha[100];
        
        sprintf(linha, " Tarefas Concluídas: %d", total_completed_tasks);
        sprintf(buffer, " │ %-44s │\n", linha);
        print_chamada_sistema(STDOUT_FILENO, buffer);
        
        sprintf(linha, " Avg Turnaround Time: %.3f s", total_tat / total_completed_tasks);
        sprintf(buffer, " │ %-44s │\n", linha);
        print_chamada_sistema(STDOUT_FILENO, buffer);
        
        sprintf(linha, " Avg Response Time:   %.3f s", total_response_time / total_completed_tasks);
        sprintf(buffer, " │ %-44s │\n", linha);
        print_chamada_sistema(STDOUT_FILENO, buffer);
    } else {
        sprintf(buffer, " │ %-44s │\n", " Nenhuma tarefa foi concluída.");
        print_chamada_sistema(STDOUT_FILENO, buffer);
    }
    
    print_chamada_sistema(STDOUT_FILENO, " └──────────────────────────────────────────────┘\n\n");
}
