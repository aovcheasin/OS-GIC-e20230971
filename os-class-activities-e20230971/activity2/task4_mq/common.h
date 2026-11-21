/* common.h — Shared constants for the message queue pair
 * Class Activity 2, Task 4   — AOV CHEASIN (e20230971)
 */
#ifndef COMMON_H
#define COMMON_H

/* Unique queue name for this student.
 * POSIX queue names MUST begin with '/' and contain no other '/'.
 * The leading '/' does NOT mean a path — the queue lives in the kernel's
 * mqueue namespace and appears as /dev/mqueue/queue-e20230971-cheasin. */
#define QUEUE_NAME  "/queue-e20230971-cheasin"

#define MAX_SIZE    1024            /* max bytes per message */

#endif
