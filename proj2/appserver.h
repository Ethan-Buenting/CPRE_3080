#include <sys/time.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "Bank.h"

void *worker_routine();

struct request *parse_request_line(char line[256]);

void enqueue_request(struct request *job);

typedef struct trans
{               // structure for a transaction pair
    int acc_id; // account ID
    int amount; // amount to be added, could be positive or negative
}trans;

typedef struct request
{
    struct request *next;              // pointer to the next request in the list
    int request_id;                    // request ID assigned by the main thread
    int check_acc_id;                  // account ID for a CHECK request
    struct trans *transactions;        // array of transaction data
    int num_trans;                     // number of accounts in this transaction
    struct timeval starttime, endtime; // starttime and endtime for TIME
    char * request;
} request;

typedef struct queue
{
    request *head, *tail;       // head and tail of the list
    int num_jobs;               // number of jobs currently in queue
} queue;

typedef struct account
{
    pthread_mutex_t lock;
    int acc_id;
    int balance;
} account;