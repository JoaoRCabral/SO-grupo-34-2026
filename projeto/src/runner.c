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
        print_chamada_sistema(STDERR_FILENO,"[!] Argumentos a menos! -> $ ./runner -e <id-utilizador> <comando> <arg1> <arg2> <...>\n");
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
        print_chamada_sistema(STDERR_FILENO,"[!] Modo de utilização errado! -> use -e (executar), -c (consultar) ou -s (shutdown no controlador)\n");
        return 1;
    }

    // criar pipe para o controlador responder
    char pipe_name[64];
    sprintf(pipe_name, "tmp/resposta_%d", m.pid_runner);
    mkfifo(pipe_name, 0644);

    // Enviar a mensagem para o controlador
    int fd_servidor = open("tmp/SERVIDOR", O_WRONLY);
    if (fd_servidor == -1) {
        print_chamada_sistema(STDERR_FILENO,"O controlador não está a correr\n");
        unlink(pipe_name);
        return 1;
    }
    write(fd_servidor, &m, sizeof(Msg));
    close(fd_servidor);



    // Se for Shutdown (-s), o runner termina logo
    if (m.type == 3) {
        print_chamada_sistema(STDOUT_FILENO,"[runner] enviada notificação de shutdown\n");
        print_chamada_sistema(STDOUT_FILENO,"[runner] à espera do controlador dar shutdown...\n");
        int fd_res = open(pipe_name, O_RDONLY); // bloqueia aqui até o controller dar shutdown mesmo
        close(fd_res);
        unlink(pipe_name);
        print_chamada_sistema(STDOUT_FILENO,"[runner] o shutdown foi concluído.\n");
        return 0;
    }

    //  Abre o pipe para ler a resposta do controlador
    int fd_res = open(pipe_name, O_RDONLY);

    if (m.type == 1) { // Caso seja Execução
        char buf[128];
        sprintf(buf, "[runner] comando %d submetido\n", m.pid_runner);
        print_chamada_sistema(STDOUT_FILENO, buf);
        char ok;
        read(fd_res, &ok, 1); // Bloqueia aqui até receber o '1' ou '0' do controller
        close(fd_res);
        unlink(pipe_name);

        if (ok == '0') {
            sprintf(buf, "[runner] comando %d recusado: controlador vai dar shutdown.\n", m.pid_runner);
            print_chamada_sistema(STDOUT_FILENO, buf);
            return 1;
        }
        sprintf(buf, "[runner] a executar comando %d...\n", m.pid_runner);
        print_chamada_sistema(STDOUT_FILENO, buf);


        // --- Lógica de Execução ---

        pid_t pid = fork();

        if (pid < 0) {
            print_chamada_sistema(STDERR_FILENO,"[!] Erro ao criar filho\n");
            exit(1);
        } 

        // Codigo filho
        if (pid == 0) {
            executar(m.command);

            // se chegar aqui e pq o execvp n deu
            print_chamada_sistema(STDERR_FILENO,"[!] Erro ao exectar o comando \n");
            _exit(1); 
        } 
        
        else {
            // Msg m_filho;
            // memset(&m_filho, 0, sizeof(Msg));
            // m_filho.type = 5;
            // m_filho.pid_runner = m.pid_runner;
            // m_filho.pid_filho  = pid;
            
            // int fd_serv = open("tmp/SERVIDOR", O_WRONLY);
            // if (fd_serv != -1) {
            //     write(fd_serv, &m_filho, sizeof(Msg));
            //     close(fd_serv);
            // }

            // Codigo do Pai
            int status;
            wait(&status); 

            sprintf(buf, "[runner] comando %d concluído\n", m.pid_runner);
            print_chamada_sistema(STDOUT_FILENO, buf);

            // Notifica o controller
            Msg m_terminou = {0};
            m_terminou.type = 4;
            m_terminou.pid_runner = m.pid_runner;

            int fd_serv = open("tmp/SERVIDOR", O_WRONLY);
            if (fd_serv != -1) {
                write(fd_serv, &m_terminou, sizeof(Msg));
                close(fd_serv);
            } else {    
                print_chamada_sistema(STDERR_FILENO,"[!] Erro a notificar servidor.\n");
            }
        }


    }

    else if (m.type == 2) { // Caso seja Consulta (-c)
        char buffer[4096]; 
        ssize_t bytes_read = read(fd_res, buffer, sizeof(buffer) - 1);
        
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0'; 
            print_chamada_sistema(STDOUT_FILENO,buffer);
        } else {
            print_chamada_sistema(STDERR_FILENO,"[!] Nenhum comando em execução ou em espera.\n");
        }
        
        close(fd_res);
    }

    unlink(pipe_name);
    return 0;

}