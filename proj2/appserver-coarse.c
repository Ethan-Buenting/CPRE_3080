#include "appserver-coarse.h"
#include "Bank.h"

account *accounts;
FILE *outputFile;
pthread_mutex_t queueLock, requestLock, queueLock;
queue jobQueue;
int run = 1, numAccounts, global_request_id = 1;

int main(int argc, char *argv[]) {

    if (argc < 4) {
        printf("Not enough arguments\n");
        return 1;
    }

    //Initialize variables from arguments
    int numWorkers = atoi(argv[1]);
    numAccounts = atoi(argv[2]);
    char *outputFileName = malloc(sizeof(char *) * 128);
    strcpy(outputFileName, argv[3]);
    outputFile = fopen(outputFileName, "w+");
    if(outputFile == NULL) {
        printf("Error creating outputFile\n");
        return -1;
    }

    //Initialize accounts
    if(!initialize_accounts(numAccounts)) {
        printf("Error creating accounts\n");
        return -1;
    }
    accounts = malloc(sizeof(account) * numAccounts);
    account temp;
    pthread_mutex_init(&temp.lock, NULL);
    for(int i = 0; i < numAccounts; i++) {
        temp.acc_id = i + 1;
        accounts[i] = temp;
    }

    //Initialize workers
    pthread_t threads[numWorkers];
    for(int i = 0; i < numWorkers; i++) {
        pthread_create(&threads[i], 0, worker_routine, NULL);
    }

    char line[256];
    while (1) {
        printf("> ");
        fflush(stdout);
        if(!fgets(line, sizeof(line), stdin)) {
            break;
        }
        // Remove newline
        line[strcspn(line, "\n")] = 0;

        if (strncmp(line, "END", 3) == 0) {
            run = 0;
            break;
        } else if (strncmp(line, "TRANS", 5) == 0 || strncmp(line, "CHECK", 5) == 0) {
            request *job = parse_request_line(line);
            enqueue_request(job);
            printf("< ID %d\n", job->request_id);
        } else {
            printf("Invalid input\n");
        }
        
    }

    // --- Join threads ---
    for (int i = 0; i < numWorkers; i++) {
        pthread_join(threads[i], NULL);
    }

    // --- Cleanup ---
    for (int i = 0; i < numAccounts; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }
    pthread_mutex_destroy(&queueLock);
    fclose(outputFile);
    free(accounts);

    return 0;
}

void *worker_routine() {
    while(run || jobQueue.num_jobs > 0) {
        pthread_mutex_lock(&queueLock);
        if (jobQueue.head == NULL) {
            pthread_mutex_unlock(&queueLock);
            sched_yield();
            continue;
        }

        request *job = jobQueue.head;
        jobQueue.head = jobQueue.head->next;
        jobQueue.num_jobs--;

        if (jobQueue.head == NULL) {
            jobQueue.tail = NULL;
        }

        pthread_mutex_unlock(&queueLock);

        // Record start time
        gettimeofday(&job->starttime, NULL);

        if (strcmp(job->request, "CHECK") == 0) {
            int acc_id = job->check_acc_id;
            if (acc_id > 0 && acc_id <= numAccounts) {
                pthread_mutex_lock(&accounts[acc_id - 1].lock);
                int balance = accounts[acc_id - 1].balance;
                pthread_mutex_unlock(&accounts[acc_id - 1].lock);

                gettimeofday(&job->endtime, NULL);

                fprintf(outputFile, "%d BAL %d TIME %ld.%06ld %ld.%06ld\n",
                    job->request_id, balance,
                    job->starttime.tv_sec, job->starttime.tv_usec,
                    job->endtime.tv_sec, job->endtime.tv_usec);
            }
        } else if (strcmp(job->request, "TRANS") == 0) {
            // Step 1: Sort transactions by acc_id to prevent deadlock
            // (Simple Bubble Sort here — replace with qsort for better perf if needed)
            for (int i = 0; i < job->num_trans - 1; i++) {
                for (int j = i + 1; j < job->num_trans; j++) {
                    if (job->transactions[i].acc_id > job->transactions[j].acc_id) {
                        struct trans temp = job->transactions[i];
                        job->transactions[i] = job->transactions[j];
                        job->transactions[j] = temp;
                    }
                }
            }

            // Step 2: Lock all involved accounts
            for (int i = 0; i < job->num_trans; i++) {
                int acc_id = job->transactions[i].acc_id;
                pthread_mutex_lock(&accounts[acc_id - 1].lock);
            }

            // Step 3: Snapshot current balances
            int valid = 1;
            int snapshot[numAccounts];
            for (int i = 0; i < job->num_trans; i++) {
                int acc_id = job->transactions[i].acc_id;
                snapshot[acc_id - 1] = accounts[acc_id - 1].balance;
            }

            // Step 4: Simulate transaction
            for (int i = 0; i < job->num_trans; i++) {
                int acc_id = job->transactions[i].acc_id;
                int amount = job->transactions[i].amount;
                snapshot[acc_id - 1] += amount;
                if (snapshot[acc_id - 1] < 0) {
                    valid = 0;

                    // Record time and report ISF
                    gettimeofday(&job->endtime, NULL);
                    fprintf(outputFile, "%d ISF %d TIME %ld.%06ld %ld.%06ld\n",
                            job->request_id, acc_id,
                            job->starttime.tv_sec, job->starttime.tv_usec,
                            job->endtime.tv_sec, job->endtime.tv_usec);
                    break;
                }
            }

            // Step 5: Apply changes if valid
            if (valid) {
                for (int i = 0; i < job->num_trans; i++) {
                    int acc_id = job->transactions[i].acc_id;
                    int amount = job->transactions[i].amount;
                    accounts[acc_id - 1].balance += amount;
                }

                gettimeofday(&job->endtime, NULL);
                fprintf(outputFile, "%d OK TIME %ld.%06ld %ld.%06ld\n",
                        job->request_id,
                        job->starttime.tv_sec, job->starttime.tv_usec,
                        job->endtime.tv_sec, job->endtime.tv_usec);
            }

            // Step 6: Unlock all accounts
            for (int i = 0; i < job->num_trans; i++) {
                int acc_id = job->transactions[i].acc_id;
                pthread_mutex_unlock(&accounts[acc_id - 1].lock);
            }
        }
    }
    pthread_exit(NULL);
}

struct request *parse_request_line(char *line) {
    if (line == NULL || strlen(line) == 0) return NULL;

    request *job = malloc(sizeof(request));
    if (!job) return NULL;

    job->request = NULL;
    job->transactions = NULL;
    job->next = NULL;
    job->num_trans = 0;
    job->check_acc_id = 0;

    // Tokenize input line
    char *token = strtok(line, " ");
    if (!token) {
        free(job);
        return NULL;
    }

    // Set request type
    job->request = strdup(token);

    // Assign a unique request ID
    pthread_mutex_lock(&requestLock);
    job->request_id = global_request_id++;
    pthread_mutex_unlock(&requestLock);

    if (strcmp(token, "CHECK") == 0) {
        // Parse: CHECK <acc_id>
        token = strtok(NULL, " ");
        if (!token) {
            free(job->request);
            free(job);
            return NULL;
        }
        job->check_acc_id = atoi(token);
    }
    else if (strcmp(token, "TRANS") == 0) {
        // Parse: TRANS <acc1> <amt1> <acc2> <amt2> ...
        // Max 10 transactions
        trans *transactions = malloc(sizeof(trans) * 10);
        int count = 0;

        while ((token = strtok(NULL, " ")) != NULL && count < 10) {
            int acc_id = atoi(token);
            token = strtok(NULL, " ");
            if (!token) break;

            int amount = atoi(token);

            transactions[count].acc_id = acc_id;
            transactions[count].amount = amount;
            count++;
        }

        job->transactions = transactions;
        job->num_trans = count;
    }
    else {
        // Invalid request type
        free(job->request);
        free(job);
        return NULL;
    }

    return job;
}

void enqueue_request(request *job) {
    if (!job) return;

    job->next = NULL;  // safety: ensure job is not linked to anything else

    pthread_mutex_lock(&queueLock);

    if (jobQueue.tail == NULL) {
        // First job in the queue
        jobQueue.head = job;
        jobQueue.tail = job;
    } else {
        // Append to the tail
        jobQueue.tail->next = job;
        jobQueue.tail = job;
    }

    jobQueue.num_jobs++;

    pthread_mutex_unlock(&queueLock);
}