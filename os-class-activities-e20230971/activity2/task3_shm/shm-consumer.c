/* shm-consumer.c — Reads from a POSIX shared memory object
 * Class Activity 2, Task 3   — AOV CHEASIN (e20230971)
 *
 * Compile: gcc -Wall -Wextra -o shm-consumer shm-consumer.c -lrt
 * Run:     ./shm-consumer > result-shm-ipc.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    const int   SIZE = 4096;                 /* must match the producer */
    const char *name = "OS-e20230971-cheasin"; /* MUST match the producer */

    int   shm_fd;
    void *ptr;

    /* Open the EXISTING object read-only. No O_CREAT: if the producer has
     * not run, this must fail rather than silently create an empty region. */
    shm_fd = shm_open(name, O_RDONLY, 0666);
    if (shm_fd == -1) {
        perror("shm_open");
        fprintf(stderr, "Hint: Did you run shm-producer first?\n");
        exit(EXIT_FAILURE);
    }

    ptr = mmap(0, SIZE, PROT_READ, MAP_SHARED, shm_fd, 0);
    if (ptr == MAP_FAILED) {
        perror("mmap");
        exit(EXIT_FAILURE);
    }

    printf("Consumer: reading from shared memory '%s'\n", name);
    printf("Consumer: message = \"%s\"\n", (char *)ptr);

    /* Remove the name from the filesystem namespace. The mapping in our
     * address space survives until we exit. */
    if (shm_unlink(name) == -1) {
        perror("shm_unlink");
        exit(EXIT_FAILURE);
    }
    printf("Consumer: shared memory unlinked.\n");

    return 0;
}
