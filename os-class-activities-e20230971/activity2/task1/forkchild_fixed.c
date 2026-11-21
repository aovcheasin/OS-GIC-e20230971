/* forkchild_fixed.c — the same program with correct stdio handling
 * Class Activity 2, Task 1 — supporting evidence for Question 2
 *
 * forkchild.c, run exactly as the handout instructs ("./forkchild >
 * result_forkchild.txt 2>&1"), LOSES all three of the child's printf() lines.
 * This is not a fork() bug — it is stdio buffering across fork() and exec().
 * Two flushes are needed, and each fixes a different symptom:
 *
 *   (1) fflush(NULL) BEFORE fork()  — stops the pre-fork buffer from being
 *                                     duplicated into the child and printed twice
 *   (2) fflush(NULL) BEFORE execlp() — stops the child's own buffer being
 *                                     discarded when exec() replaces the image
 *
 * Measured on i4gic-os (output redirected to a file in all four runs):
 *
 *   variant                     child lines kept   "creating child" printed
 *   --------------------------  ----------------   -----------------------
 *   forkchild.c (as issued)            0            once
 *   fflush before exec only            3            TWICE   <- duplicate
 *   fflush before fork only            0            once
 *   this file (both flushes)           3            once    <- correct
 *
 * Compile: gcc -Wall -Wextra -o forkchild_fixed forkchild_fixed.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    pid_t pid;

    printf("Parent process (PID: %d) — creating child...\n", getpid());

    /* (1) Flush BEFORE the fork: otherwise this line is already sitting in
     *     the buffer, fork() copies the buffer into the child, and the child
     *     later flushes its own redundant copy — printing it twice. */
    fflush(NULL);

    pid = fork();

    if (pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    else if (pid == 0) {
        printf("Child process (PID: %d, Parent PID: %d)\n", getpid(), getppid());
        printf("Child: sleeping 30s — observe the process tree now!\n");
        sleep(30);
        printf("Child: now executing 'ls -la'...\n");

        /* (2) Flush BEFORE the exec: execlp() replaces the address space,
         *     buffer included, so unflushed text would be silently dropped. */
        fflush(NULL);

        execlp("ls", "ls", "-la", (char *)NULL);

        perror("execlp");
        exit(EXIT_FAILURE);
    }
    else {
        int status;
        printf("Parent: waiting for child (PID: %d) to finish...\n", pid);

        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            exit(EXIT_FAILURE);
        }
        if (WIFEXITED(status)) {
            printf("Parent: child exited with status %d\n", WEXITSTATUS(status));
        }
        printf("Parent: done.\n");
    }
    return 0;
}
