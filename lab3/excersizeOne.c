#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

//Create the routines used by our created threads
void* thread1();
void* thread2();

//Create the mutex
pthread_mutex_t mutex;

int main()
{
    //Define our threads
    pthread_t i1;
    pthread_t i2;

    //Initialize the mutex
    pthread_mutex_init(&mutex, NULL);

    //Create our threads with their respective routines
    pthread_create(&i1, NULL, thread1, NULL);
    pthread_create(&i2, NULL, thread2, NULL);

    //Tells the main thread to wait for the completion of our created threads
    pthread_join(i1, NULL);
    pthread_join(i2, NULL);

    printf("I am the main function\n");

    return 1;
}

//The first thread routine
void* thread1() {
    sleep(5);
    printf("I am thread 1\n");
}

//The second thread routine
void* thread2() {
    sleep(5);
    printf("I am thread 2\n");
}