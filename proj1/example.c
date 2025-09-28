#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_INPUT 1024

// Function to handle built-in commands
void handle_builtin(char **args) {
    if (strcmp(args[0], "exit") == 0) {
        exit(0);
    } else if (strcmp(args[0], "pid") == 0) {
        printf("Shell PID: %d\n", getpid());
    } else if (strcmp(args[0], "ppid") == 0) {
        printf("Parent PID: %d\n", getppid());
    } else if (strcmp(args[0], "cd") == 0) {
        char *dir = args[1];
        if (dir == NULL) {
            dir = getenv("HOME");  // Default to HOME if no argument
        }
        if (chdir(dir) != 0) {
            perror("cd");
        }
    } else if (strcmp(args[0], "pwd") == 0) {
        char cwd[MAX_INPUT];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s\n", cwd);
        } else {
            perror("pwd");
        }
    } else {
        printf("Unknown command: %s\n", args[0]);
    }
}

int main() {
    char input[MAX_INPUT];
    char *args[10];

    while (1) {
        printf("308sh> ");
        if (!fgets(input, sizeof(input), stdin)) break;  // Read input

        input[strcspn(input, "\n")] = 0; // Remove newline

        int i = 0;
        char *token = strtok(input, " ");
        while (token != NULL) {
            args[i++] = token;
            token = strtok(NULL, " ");
        }
        args[i] = NULL;  // Null-terminate args

        if (args[0] != NULL) {
            handle_builtin(args);  // Handle built-in commands
        }
    }

    return 0;
}
