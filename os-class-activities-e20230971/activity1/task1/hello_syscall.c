/* hello_syscall.c — Warm-Up Example 1
 * Prints a message with the write() system call instead of printf().
 * No stdio, no buffering: the bytes go straight to the kernel.
 *
 * Compile: gcc -o hello_syscall hello_syscall.c
 *
 * NOTE / BUG IN THE HANDOUT: the printed example uses write(1, message, 19),
 * but "Hello, System Call!\n" is 20 bytes — 19 characters plus the newline.
 * With a hard-coded 19 the newline is silently dropped and the prompt ends up
 * glued to the next line of output. sizeof(message) - 1 is the correct length
 * for a string literal (it excludes the terminating '\0'), and it is also
 * what strlen(message) would return.
 */
#include <unistd.h>

int main(void) {
    const char *message = "Hello, System Call!\n";
    write(1, message, sizeof("Hello, System Call!\n") - 1);  /* = 20 */
    return 0;
}
