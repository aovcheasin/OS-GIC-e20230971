/* receiver.c — Receives a message from a POSIX message queue
 * Class Activity 2, Task 4   — AOV CHEASIN (e20230971)
 *
 * Compile: gcc -Wall -Wextra -o receiver receiver.c -lrt
 * Run:     ./receiver > result-mq-ipc.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mqueue.h>
#include <fcntl.h>
#include "common.h"

int main(void) {
    mqd_t          mq;
    struct mq_attr attr;
    char           buffer[MAX_SIZE + 1];

    /* Open the EXISTING queue. No O_CREAT: if the sender has not run,
     * this fails with ENOENT instead of creating an empty queue. */
    mq = mq_open(QUEUE_NAME, O_RDONLY);
    if (mq == (mqd_t)-1) {
        perror("mq_open");
        fprintf(stderr, "Hint: Did you run sender first?\n");
        exit(EXIT_FAILURE);
    }

    /* Read back the queue's real attributes so we pass a correctly sized
     * buffer — mq_receive() FAILS with EMSGSIZE if the buffer is smaller
     * than the queue's mq_msgsize, even if the message itself is smaller. */
    if (mq_getattr(mq, &attr) == -1) {
        perror("mq_getattr");
        exit(EXIT_FAILURE);
    }

    if (mq_receive(mq, buffer, (size_t)attr.mq_msgsize, NULL) == -1) {
        perror("mq_receive");
        exit(EXIT_FAILURE);
    }

    printf("Receiver: message received from queue '%s'\n", QUEUE_NAME);
    printf("Receiver: message = \"%s\"\n", buffer);

    mq_close(mq);

    /* Now that the message has been consumed, remove the queue itself. */
    if (mq_unlink(QUEUE_NAME) == -1) {
        perror("mq_unlink");
        exit(EXIT_FAILURE);
    }
    printf("Receiver: queue unlinked.\n");

    return 0;
}
