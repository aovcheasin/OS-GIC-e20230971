/* file_creator_sys.c — VERSION B (POSIX system calls)
 * Class Activity 1, Task 1 Part A  — WRITTEN BY: AOV CHEASIN (e20230971)
 *
 * Rewrite of file_creator_lib.c using only system calls:
 *   open()  -> fopens' job (get a file descriptor)
 *   write() -> fprintfs + printfs job (push raw bytes to fd 3 and fd 1)
 *   close() -> fcloses job (return the descriptor to the kernel)
 *
 * Output is byte-for-byte identical to the library version:
 *   terminal : "File created successfully!\n"
 *   output.txt: "Hello from Operating Systems class!\n"
 *
 * Compile: gcc -Wall -o file_creator_sys file_creator_sys.c
 * Run:     ./file_creator_sys && cat output.txt
 */
#include <fcntl.h>    /* open(), O_WRONLY, O_CREAT, O_TRUNC */
#include <unistd.h>   /* write(), close()                 */
#include <string.h>   /* strlen()                         */

int main(void) {
    /* The exact payload the library version wrote.                        */
    const char *text    = "Hello from Operating Systems class!\n";
    const char *confirm = "File created successfully!\n";

    /* 1. OPEN/CREATE -----------------------------------------------------
     * O_WRONLY -> open write-only
     * O_CREAT  -> create the file if it does not exist yet
     * O_TRUNC  -> if it already exists, cut it back to length 0 (this is
     *             what mode "w" does in fopen — it discards old content)
     * 0644     -> permissions applied only when the file is created:
     *             rw- r-- r--  (owner read/write, group read, other read)
     * The kernel returns the next free descriptor, normally 3 here.        */
    int fd = open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        /* Same error path as perror("Error opening file") but via fd 2.   */
        const char *err = "Error opening file: cannot create output.txt\n";
        write(2, err, strlen(err));
        return 1;
    }

    /* 2. WRITE the payload ----------------------------------------------
     * write() has no formatting and no user-space buffer: the bytes go
     * straight into the kernel's page cache for this file.               */
    ssize_t n = write(fd, text, strlen(text));
    if (n != (ssize_t)strlen(text)) {
        const char *err = "Error: short write to output.txt\n";
        write(2, err, strlen(err));
        close(fd);
        return 1;
    }

    /* 3. CLOSE the file descriptor -------------------------------------- */
    close(fd);

    /* 4. CONFIRM on the terminal. fd 1 is STDOUT_FILENO. ----------------- */
    write(1, confirm, strlen(confirm));

    return 0;
}
