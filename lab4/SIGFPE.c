#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void handler();

int main() {
    signal(SIGFPE, handler);
    int x = 4;
    x = x/0;
    return 0;
}

void handler(int signo) {
    printf("Caught a SIGFPE\n");
    exit(signo);
}