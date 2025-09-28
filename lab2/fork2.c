#include <stdio.h>
#include <unistd.h>

int main()
{
    int ret;
    ret = fork();
    if(ret == 0) {      //I compare use 0 because child program had 0 for the ret value
        printf("The child process ID is %d\n", getpid());
        printf("The child's parent process ID is %d\n", getppid());
    } else {
        printf("The parent process ID is %d\n", getpid());
        printf("The parent's parent process ID is %d\n", getppid());
    }
    sleep(2);
    return 0;
}