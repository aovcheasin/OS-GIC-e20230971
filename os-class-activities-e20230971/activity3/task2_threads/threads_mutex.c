/* threads_mutex.c — POSIX Threads with a mutex (FIXED version)
 * Class Activity 3, Task 2   — AOV CHEASIN (e20230971)
 *
 * Same workload as threads.c, but the read-modify-write of shared_counter is
 * inside a critical section guarded by a mutex, so no updates are lost.
 *
 * Compile: gcc -Wall -Wextra -o threads_mutex threads_mutex.c -pthread
 * Run:     ./threads_mutex
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/syscall.h>   /* SYS_gettid */

#define NUM_THREADS 4
#define ITERATIONS  100000

int             shared_counter  = 0;
pthread_mutex_t counter_mutex   = PTHREAD_MUTEX_INITIALIZER;

void *worker(void *arg) {
    int id = *(int *)arg;
    printf("Thread %d (TID: %ld): starting work...\n", id, syscall(SYS_gettid));

    for (int i = 0; i < ITERATIONS; i++) {
        pthread_mutex_lock(&counter_mutex);
        shared_counter++;                     /* critical section */
        pthread_mutex_unlock(&counter_mutex);
    }

    printf("Thread %d (TID: %ld): done.\n", id, syscall(SYS_gettid));
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    int       thread_ids[NUM_THREADS];

    printf("Main thread (TID: %ld = the PID): creating %d threads (with mutex)...\n",
           syscall(SYS_gettid), NUM_THREADS);
    printf("PID: %d\n\n", getpid());

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        int rc = pthread_create(&threads[i], NULL, worker, &thread_ids[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create failed: %d\n", rc);
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\nAll threads completed.\n");
    printf("Expected counter value: %d\n", NUM_THREADS * ITERATIONS);
    printf("Actual counter value:   %d\n", shared_counter);

    if (shared_counter == NUM_THREADS * ITERATIONS) {
        printf("Counter is correct! Mutex prevented the race condition.\n");
    } else {
        printf("Counter is WRONG even with the mutex — something else is broken.\n");
    }

    pthread_mutex_destroy(&counter_mutex);
    return 0;
}
