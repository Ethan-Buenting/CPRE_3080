#include <unistd.h>
#include <stdio.h>

int main(int argc, char** argv)
{
    printf("Process ID is: %d\n", getpid());
    printf("Parent process ID is: %d\n", getppid());
    sleep(120);
    printf("I am awake");
    return 0;
}