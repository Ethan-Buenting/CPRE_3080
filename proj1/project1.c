#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <sys/wait.h>
#include <signal.h>

int builtIn(char **commands);
void programCommand(char ** commands, int background);
// void backgroundExitCheck(int signal);

/*
    The main function of the Shell. Checks if the main call has a custom prompt, then parses the input into
    tokens to find the arguments. Then calls the builtIn function to check for built in commands, and
    if those don't match it attempts a program command. If all fails, returns that it couldn't return that
    command and loops until exit command. Background process are checked by a waitpid with a WNOHANG option
    which is non-blocking. There is a signal commented out that also return error codes for 
    terminated children, but they would output in front of prompt and ruin the format.
*/
int main(int argc, char** argv)
{
    char in[256];
    char *commands[10];
    char* prompt = NULL;
    int opt;
    
    //Checks for the -p flag for a custom prompt
    while((opt = getopt(argc, argv, "p:")) != -1)
    {
        switch (opt) {
            case 'p':
                prompt = optarg; //For me optarg was showing error in VS but compiled and ran fine in terminal with gcc
                break;
            default:
                exit(1);
        }
    }

    //Sets to default prompt if none was set
    if(prompt == NULL)
    {
        prompt = "308sh> ";
    }

    //This is the signal processor that checks for exit codes from background children
    //signal(SIGCHLD, backgroundExitCheck);

    //The primary loop for the shell
    while(1)
    {
        //Process termination check that doesn't ruin the format
        int status;
        pid_t pid;
        while((pid = waitpid(-1, &status, WNOHANG)) > 0) {
            if (WIFEXITED(status)) {
                fprintf(stderr, "[%d] exited, status: %d\n", pid, WEXITSTATUS(status));
            } else if (WIFSIGNALED(status)) {
                fprintf(stderr, "[%d] killed by signal: %d\n", pid, WTERMSIG(status));
            }
        }

        
        //Collects the input in terminal
        printf(prompt);
        if (!fgets(in, sizeof(in), stdin))
        {
            printf("Input read failed, try again\n");
            continue;
        }
        in[strcspn(in, "\n")] = 0; //Removes the /n
        int i = 0, background = 0;
        char *token = strtok(in, " "); //Parces command line into tokens for processing
        while (token != NULL)
        {
            if(strcmp(token, "&") == 0) { //If token is & marks it as a background process
                background = 1;
            } else {
                commands[i++] = token; //Saves command to an array
            }
            token = strtok(NULL, " ");
        }
        commands[i] = NULL;
        if (commands[0] != NULL) // Loop for executing commands
        {
            int builtInTrue = 0;
            builtInTrue = builtIn(commands); //Checks if command is a built in one
            if (builtInTrue != 1) {
                programCommand(commands, background); //If its not tries to run a program command
            }
        } else {
            printf("Command was empty"); // Message if command is empty
        }
    }
    return 0;
}

//Handle the built in commands, return 1 if was a built in, 0 otherwise
int builtIn(char **commands)
{
    if (strcmp(commands[0], "exit") == 0) {
        exit(0);
    } else if (strcmp(commands[0], "pid") == 0) {
        printf("Shell PID: %d\n", getpid());
        return 1;
    } else if (strcmp(commands[0], "ppid") == 0) {
        printf("Parent PID: %d\n", getppid());
        return 1;
    } else if (strcmp(commands[0], "cd") == 0) {
        char *dir = commands[1];
        if (dir == NULL) {
            dir = getenv("HOME");  // Default to HOME if no argument
        }
        if (chdir(dir) != 0) {
            perror("cd");
        }
        return 1;
    } else if (strcmp(commands[0], "pwd") == 0) {
        char cwd[256];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s\n", cwd);
        } else {
            perror("pwd");
        }
        return 1;
    }
    return 0;
}

// Creates child program and replaces it with program command. Waits for child to complete unless
// labeled as a backround process.
void programCommand(char **commands, int background)
{
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
    } else if (pid == 0) { //Child process
        sleep(1); //Sleep to ensure parent outputs pid before execution
        execvp(commands[0], commands);
        printf("Command could not be found\n");
        exit(1);
    } else {
        int status;
        printf("[%d]\n", pid);
        if(background == 0) {
            waitpid(pid, &status, 0);
            if(WIFEXITED(status)){
                fprintf(stderr, "[%d] exited, status: %d\n", pid, WEXITSTATUS(status));
            }
        }
        
    }
}

// Used by the signal handler to output exit signals from background children
// void backgroundExitCheck(int signal) {
//     (void)signal;
//     int status;
//     pid_t pid;

//     while((pid = waitpid(-1, &status, WNOHANG)) > 0) {
//         if (WIFEXITED(status)) {
//             fprintf(stderr, "[%d] exited, status: %d\n", pid, WEXITSTATUS(status));
//         } else if (WIFSIGNALED(status)) {
//             fprintf(stderr, "[%d] killed by signal: %d\n", pid, WTERMSIG(status));
//         }
//     }
// }