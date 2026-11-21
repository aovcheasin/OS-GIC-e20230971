/* forkchild_nowait.c — EXPERIMENT for Task 1, Question 2
 * Identical to forkchild.c but with the waitpid() call REMOVED, so we can
 * observe what the parent does (and does not) guarantee. Not part of the
 * submission requirements — kept as evidence for the answer.
 *
 * Compile: gcc -Wall -Wextra -o forkchild_nowait forkchild_nowait.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
    pid_t pid;
    printf("Parent (PID %d) — creating child...\n", getpid());

    pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }
    else if (pid == 0) {
        printf("Child (PID %d, PPID %d) — working for 5s...\n", getpid(), getppid());
        sleep(5);
        printf("Child (PID %d) — finished. Was the parent still here? PPID is now %d\n",
               getpid(), getppid());
        exit(0);
    }
    else {
        /* NO waitpid(): the parent prints and exits immediately,
         * leaving the child running with no one to collect its status. */
        printf("Parent (PID %d): NOT waiting, exiting now.\n", getpid());
    }
    return 0;
}
