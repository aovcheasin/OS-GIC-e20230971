/* threads.c — POSIX Threads demonstration (RACE CONDITION version)
 * Class Activity 3, Task 2   — AOV CHEASIN (e20230971)
 *
 * Four threads each do 100000 increments of a shared int with NO locking.
 * The expected total is 400000; the observed total is usually lower because
 * shared_counter++ is not atomic (see README Question 1).
 *
 * Compile: gcc -Wall -Wextra -o threads threads.c -pthread
 * Run:     ./threads
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/syscall.h>   /* SYS_gettid */

#define NUM_THREADS 4
#define ITERATIONS  100000

/* Shared, unprotected state. */
int shared_counter = 0;

/* Thread function — each thread increments the counter. */
void *worker(void *arg) {
    int id = *(int *)arg;
    printf("Thread %d (TID: %ld): starting work...\n", id, syscall(SYS_gettid));

    /* The race: shared_counter++ compiles to load / add / store, and four
     * threads can interleave between those three steps. */
    for (int i = 0; i < ITERATIONS; i++) {
        shared_counter++;
    }

    printf("Thread %d (TID: %ld): done.\n", id, syscall(SYS_gettid));
    return NULL;   /* equivalent to pthread_exit(NULL) */
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    int       thread_ids[NUM_THREADS];

    printf("Main thread (TID: %ld = the PID): creating %d threads...\n",
           syscall(SYS_gettid), NUM_THREADS);
    printf("PID: %d — use this to observe threads with ps or htop\n\n", getpid());

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        int rc = pthread_create(&threads[i], NULL, worker, &thread_ids[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create failed: %d\n", rc);
            exit(EXIT_FAILURE);
        }
    }

    /* Join: block in the main thread until each worker has terminated. */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\nAll threads completed.\n");
    printf("Expected counter value: %d\n", NUM_THREADS * ITERATIONS);
    printf("Actual counter value:   %d\n", shared_counter);

    if (shared_counter != NUM_THREADS * ITERATIONS) {
        printf("Race condition detected! Counter is incorrect.\n");
        printf("Lost updates: %d\n", NUM_THREADS * ITERATIONS - shared_counter);
    } else {
        printf("No lost updates this run (the race is timing-dependent — try again).\n");
    }
    return 0;
}
