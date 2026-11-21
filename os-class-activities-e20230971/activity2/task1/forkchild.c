/* forkchild.c — Process creation on Linux with fork() + exec()
 * Class Activity 2, Task 1   — AOV CHEASIN (e20230971)
 *
 * Flow: fork() -> child sleeps 30s so the process tree can be observed ->
 *       child replaces itself with "ls -la" via execlp() -> parent reaps it
 *       with waitpid() and reports the exit status.
 *
 * Compile: gcc -Wall -Wextra -o forkchild forkchild.c
 * Run:     ./forkchild
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    pid_t pid;

    printf("Parent process (PID: %d) — creating child...\n", getpid());

    pid = fork();

    if (pid < 0) {
        /* fork failed */
        perror("fork");
        exit(EXIT_FAILURE);
    }
    else if (pid == 0) {
        /* ---------- CHILD PROCESS ---------- */
        printf("Child process (PID: %d, Parent PID: %d)\n", getpid(), getppid());
        printf("Child: sleeping 30s — observe the process tree now!\n");

        sleep(30);   /* window in which the parent/child tree is visible */

        printf("Child: now executing 'ls -la'...\n");

        /* Replace this process image with /bin/ls (found via PATH).
         * argv[0] is conventionally the program name, hence "ls" twice. */
        execlp("ls", "ls", "-la", (char *)NULL);

        /* Only reached if execlp() FAILED — it never returns on success. */
        perror("execlp");
        exit(EXIT_FAILURE);
    }
    else {
        /* ---------- PARENT PROCESS ---------- */
        int status;

        printf("Parent: waiting for child (PID: %d) to finish...\n", pid);

        /* Block until THAT child terminates; status receives the wait status. */
        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            exit(EXIT_FAILURE);
        }

        if (WIFEXITED(status)) {
            printf("Parent: child exited with status %d\n", WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("Parent: child was killed by signal %d\n", WTERMSIG(status));
        }
        printf("Parent: done.\n");
    }

    return 0;
}
