#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int i, j, ret;
    ret = fork();
    if (ret == 0) {
        printf("Child starts\n");
        for(i=0; i<5000000; i++)
        {
            printf("Child: %d\n", i);
        }
        printf("Child ends\n");
    } else {
        wait(NULL);
        printf("Parent starts\n");
        for(j=0; j<5000000; j++)
        {
            printf("Parent: %d\n", j);
        }
        printf("parent ends\n");
    }
    return 0;
}