/* shm-producer.c — Writes to a POSIX shared memory object
 * Class Activity 2, Task 3   — AOV CHEASIN (e20230971)
 *
 * Unique name for this student, per the handout's instruction to change it:
 *   OS-e20230971-cheasin
 *
 * Compile: gcc -Wall -Wextra -o shm-producer shm-producer.c -lrt
 * Run:     ./shm-producer
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    const int   SIZE = 4096;                 /* region size in bytes */
    const char *name = "OS-e20230971-cheasin"; /* MUST match the consumer */

    const char *message_0 = "Hello, ";
    const char *message_1 = "this is shared memory IPC!";

    int   shm_fd;
    void *ptr;

    /* Create (or open if it already exists) the shared memory object.
     * This lands in /dev/shm/<name> as a tmpfs file. */
    shm_fd = shm_open(name, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open");
        exit(EXIT_FAILURE);
    }

    /* A fresh shm object has length 0 — mmap() of 4096 bytes of it would
     * raise SIGBUS on access. ftruncate() gives it real pages. */
    if (ftruncate(shm_fd, SIZE) == -1) {
        perror("ftruncate");
        exit(EXIT_FAILURE);
    }

    /* Map it into this process's address space, writable and shared. */
    ptr = mmap(0, SIZE, PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (ptr == MAP_FAILED) {
        perror("mmap");
        exit(EXIT_FAILURE);
    }

    /* Write the two halves back to back. */
    sprintf(ptr, "%s", message_0);
    ptr += strlen(message_0);
    sprintf(ptr, "%s", message_1);
    ptr += strlen(message_1);

    printf("Producer: wrote to shared memory '%s'\n", name);
    printf("Producer: message = \"%s%s\"\n", message_0, message_1);

    /* Deliberately NOT unmapped/unlinked: the object must outlive this
     * process so the consumer can still open it. The consumer unlinks. */
    return 0;
}
