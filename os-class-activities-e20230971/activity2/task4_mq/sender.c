/* sender.c — Sends a message through a POSIX message queue
 * Class Activity 2, Task 4   — AOV CHEASIN (e20230971)
 *
 * Compile: gcc -Wall -Wextra -o sender sender.c -lrt
 * Run:     ./sender
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "common.h"

int main(void) {
    mqd_t          mq;
    struct mq_attr attr;

    /* Queue attributes. These are honoured ONLY when the queue is created;
     * mq_open() on an existing queue silently keeps the old attributes. */
    attr.mq_flags   = 0;            /* blocking mode */
    attr.mq_maxmsg  = 10;           /* max messages queued  */
    attr.mq_msgsize = MAX_SIZE;     /* max bytes per message */
    attr.mq_curmsgs = 0;            /* ignored on create     */

    /* O_CREAT | O_WRONLY: create if missing, otherwise attach to it.
     * 0644 = rw-r--r-- on /dev/mqueue/<name>. */
    mq = mq_open(QUEUE_NAME, O_CREAT | O_WRONLY, 0644, &attr);
    if (mq == (mqd_t)-1) {
        perror("mq_open");
        exit(EXIT_FAILURE);
    }

    const char *message = "Hello from sender! This is message queue IPC.";

    /* strlen + 1 so the terminating '\0' travels with the message and the
     * receiver can print it as a C string. Priority 0. */
    if (mq_send(mq, message, strlen(message) + 1, 0) == -1) {
        perror("mq_send");
        exit(EXIT_FAILURE);
    }

    printf("Sender: message sent to queue '%s'\n", QUEUE_NAME);
    printf("Sender: message = \"%s\"\n", message);

    /* Close the descriptor but KEEP the queue — the receiver may not have
     * read it yet. mq_close() != mq_unlink(). */
    mq_close(mq);

    return 0;
}
