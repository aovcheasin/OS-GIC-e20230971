/* threads_observe.c — Threads that sleep, for OS-level observation
 * Class Activity 3, Task 2 (used by Task 4 Part A)
 *                                — AOV CHEASIN (e20230971)
 *
 * Each worker sleeps 60 s, giving plenty of time to inspect the process with
 * ps -L, ps -T, /proc/<pid>/task/ and htop.
 *
 * Note: pthread_self() is NOT the kernel TID. The TID that appears in ps -L
 * (LWP) and /proc/<pid>/task/ is gettid(). Both are printed below.
 *
 * Compile: gcc -Wall -Wextra -o threads_observe threads_observe.c -pthread
 * Run:     ./threads_observe &
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/syscall.h>   /* SYS_gettid */

#define NUM_THREADS 4

/* IMPORTANT: pthread_self() is a glibc-internal handle (a pointer), NOT the
 * kernel thread id. The kernel TID — the LWP column in `ps -L`, and the
 * directory name in /proc/<pid>/task/ — comes from gettid(). Print both so the
 * difference is visible. */
void *worker(void *arg) {
    int id = *(int *)arg;
    printf("Thread %d (gettid: %ld, pthread_self: %lu): sleeping 60 seconds...\n",
           id, syscall(SYS_gettid), (unsigned long)pthread_self());
    fflush(stdout);
    sleep(60);
    printf("Thread %d: done.\n", id);
    return NULL;
}

int main(void) {
    pthread_t threads[NUM_THREADS];
    int       ids[NUM_THREADS];

    printf("PID: %d — observe threads now!\n", getpid());
    printf("Main thread: gettid: %ld (this EQUALS the PID), pthread_self: %lu\n\n",
           syscall(SYS_gettid), (unsigned long)pthread_self());
    fflush(stdout);

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i + 1;
        if (pthread_create(&threads[i], NULL, worker, &ids[i]) != 0) {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    printf("All threads done.\n");
    return 0;
}
