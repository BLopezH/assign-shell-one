#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <wait.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#define BSIZE 20

/***********************************************************************
 * This starter shell implements a simple shell that implements:
 * 
 * (1) An internal EXIT command that exits the shell.
 * (2) Executes a external program without any command line arguments
 * 
 ***********************************************************************/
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
    char *args[]={"",NULL};

    signal(SIGINT, handling_sig);

    while(1){
        printf("shell> ");
        fflush(stdout);

        if(fgets(buffer,BSIZE-1,stdin) == NULL){
            printf("\nExiting Shell \n");
            break;
        }

        buffer[(strlen(buffer)-1)]='\0';  //Remove NewLine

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
            if(args[1] == 0){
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
            execvp(args[0],args);
            exit(0);
        }else{
            //*** Parent Process **

            currChild = child;

            waitpid(child,&status,0);

            currChild = 0;
        }

    }
    return 0;
}