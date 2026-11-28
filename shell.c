#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <wait.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>

#define BSIZE 1024

/***********************************************************************
 * This starter shell implements a simple shell that implements:
 * 
 * (1) An internal EXIT command that exits the shell.
 * (2) Executes a external program without any command line arguments
 * 
 ***********************************************************************/

 // function prototypes
void executeRedirect(char *args[]);
void commandPipelines(char *args[]);

pid_t currChild = 0;

 void handling_sig(int sig){
    if(currChild > 0){
        kill(currChild, SIGINT);
    }

    printf("\nshell> ");
    fflush(stdout);
}

int main(int argc, char *argv[]){
    char buffer[BSIZE];
    pid_t child;
    int status;
    char *args[BSIZE];

    signal(SIGINT, handling_sig);

    while(1){
        printf("shell> ");
        fflush(stdout);

        if(fgets(buffer,BSIZE-1,stdin) == NULL){
            printf("\nExiting Shell \n");
            break;
        }

        buffer[strcspn(buffer, "\n")] = '\0';  //Remove NewLine

        int i = 0;
        char *token = strtok(buffer, " \t");

        while(token != NULL && i < BSIZE -1){
            args[i] = token;
            i++;
            token = strtok(NULL, " \t");
        }

        args[i] = NULL;

        if(args[0] == NULL){
            continue;
        }

        //** Internal Command **
        if(strcmp(args[0],"exit")==0){
            break;
        }else if(strcmp(args[0],"cd") == 0){
            if(args[1] == NULL){
                fprintf(stderr, "shell: expected argument\n");
            }else{
                if(chdir(args[1]) != 0){
                    perror("shell: cd");
                }
            }
            continue;
        }

        //** External Command **
        child = fork();
        if(child < 0){
            perror("Fork Failed\n");

        }

        if(child==0){
            //*** Child Process ***
            commandPipelines(args);
        }else{
            //*** Parent Process **

            currChild = child;

            waitpid(child,&status,0);

            currChild = 0;
        }

    }
    return 0;
}
// handles < or >
void executeRedirect(char *args[]){
    char *cleanArgs[BSIZE]; //filtered copy of args
    int j = 0;

    for(int i = 0; args[i] != NULL; i++){
        if(strcmp(args[i], "<") == 0){
            int fd = open(args[++i], O_RDONLY);
            if(fd < 0){
                perror("Open input");
                exit(1);
            }
            dup2(fd, STDIN_FILENO);
            close(fd);
        }else if(strcmp(args[i], ">") == 0){
            int fd = open(args[++i], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if(fd < 0){
                perror("Open output");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }else{
            cleanArgs[j++] = args[i];
        }
    }
    cleanArgs[j] = NULL;
    if(cleanArgs[0] == NULL){
        exit(0);
    }
    execvp(cleanArgs[0], cleanArgs);
    perror("Execvp Failed.");
    exit(1);
}

void commandPipelines(char *args[]){
    int pipe_index = -1;
    for(int i = 0; args[i] != NULL; i++){
        if(strcmp(args[i], "|") == 0){
            pipe_index = i;
            break;
        }
    }

    //no pipe left in args --> handles < or >
    if(pipe_index == -1){
        executeRedirect(args);
    }

    args[pipe_index] = NULL;
    char **rightArgs = &args[pipe_index + 1];

    int pipeFd[2];
    if(pipe(pipeFd) < 0){
        perror("Pipe Failed.");
        exit(1);
    }

    pid_t pid = fork();
    if(pid < 0){
        perror("Fork Failed");
        exit(1);
    }

    // writes to pipe
    if(pid == 0){
        close(pipeFd[0]);
        dup2(pipeFd[1], STDOUT_FILENO);
        close(pipeFd[1]);
        executeRedirect(args);
    }else{
        close(pipeFd[1]);
        dup2(pipeFd[0], STDIN_FILENO);
        close(pipeFd[0]);
        commandPipelines(rightArgs);
    }
}