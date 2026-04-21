#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "funcoes_auxiliares.h"


int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Argumentos a menos! -> $ ./runner -e <user-id> <command> <arg1> <arg2> <...>\n");
        return 1;
    }

    Msg m;
    memset(&m, 0, sizeof(Msg));
    m.pid_runner = getpid();

    if (strcmp(argv[1], "-e") == 0 && argc >= 4) {
        m.type = 1;
        m.user_id = atoi(argv[2]);
        for (int i = 3; i < argc; i++) {
            strcat(m.command, argv[i]);
            if (i < argc - 1) strcat(m.command, " ");
        }
    }
    else if (strcmp(argv[1], "-c") == 0) {
        m.type = 2;
    }
    else if (strcmp(argv[1], "-s") == 0) {
        m.type = 3;
    }
    else {
        printf("Modo de utilização errado! -> use -e (executar), -c (consultar) ou -s (matar controlador)\n");
        return 1;
    }

    // criar pipe para o controlador responder
    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", m.pid_runner);
    mkfifo(pipe_name, 0644);

    // Enviar a mensagem para o controlador
    int fd_servidor = open("tmp/SERVIDOR", O_WRONLY);
    if (fd_servidor == -1) {
        perror("O controlador não está a correr");
        unlink(pipe_name);
        return 1;
    }
    write(fd_servidor, &m, sizeof(Msg));
    close(fd_servidor);



    // Se for Shutdown (-s), o runner termina logo
    if (m.type == 3) {
        unlink(pipe_name);
        return 0;
    }

    //  Abre o pipe para ler a resposta do controlador
    int fd_res = open(pipe_name, O_RDONLY);

    if (m.type == 1) { // Caso seja Execução
        char ok;
        read(fd_res, &ok, 1); // Bloqueia aqui até receber o '1' do controller
        close(fd_res);
        unlink(pipe_name);

        printf("Executando: %s\n", m.command);


        // --- Lógica de Execução ---

        pid_t pid = fork();

        if (pid < 0) {
            perror("Erro ao criar filho");
            exit(1);
        } 

        // Codigo filho
        if (pid == 0) {
            char *args[64];
            int i = 0;

            // Array para guardar os argumentos do execvp
                char *token = strtok(m.command, " ");

                while (token != NULL && i < 63) {
                    args[i++] = token;
                    token = strtok(NULL, " ");
                }
                args[i] = NULL; 

            execvp(args[0], args);


            // se chegar aqui e pq o execvp n deu
            perror("Erro ao exectar o comando");
            _exit(1); 
        } 
        
        else {
            // Codigo do Pai
            int status;
            wait(&status); 

            printf("[runner] command %d finished\n", m.pid_runner);

            // Notifica o controller
            Msg m_terminou = {0};
            m_terminou.type = 4;
            m_terminou.pid_runner = m.pid_runner;

            int fd_serv = open("tmp/SERVIDOR", O_WRONLY);
            if (fd_serv != -1) {
                write(fd_serv, &m_terminou, sizeof(Msg));
                close(fd_serv);
            } else {    
                perror("Erro a notificar servidor");
            }
        }


    }

    else if (m.type == 2) { // Caso seja Consulta (-c)
        char buffer[4096]; 
        ssize_t bytes_read = read(fd_res, buffer, sizeof(buffer) - 1);
        
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0'; 
            printf("---------\n%s", buffer);
        } else {
            printf("Nenhum comando em execução ou em espera.\n");
        }
        
        close(fd_res);
    }

    unlink(pipe_name);
    return 0;

}