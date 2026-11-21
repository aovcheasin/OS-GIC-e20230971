/* file_reader_sys.c — VERSION B (POSIX system calls)
 * Class Activity 1, Task 1 Part B  — WRITTEN BY: AOV CHEASIN (e20230971)
 *
 * Rewrite of file_reader_lib.c using only system calls:
 *   open(O_RDONLY) -> fopen("output.txt","r")
 *   read() loop    -> fgets() loop
 *   write(1, ...)  -> printf()/puts()
 *   close()        -> fclose()
 *
 * Output is byte-for-byte identical to the library version.
 *
 * Compile: gcc -Wall -o file_reader_sys file_reader_sys.c
 * Run:     ./file_reader_sys
 */
#include <fcntl.h>
#include <unistd.h>
#include <string.h>   /* strlen() — never hard-code message lengths */

int main(void) {
    char    buffer[256];
    ssize_t bytesRead;

    /* 1. OPEN for reading only. No O_CREAT here — if output.txt is
     *    missing we must fail exactly like the library version does.     */
    int fd = open("output.txt", O_RDONLY);
    if (fd < 0) {
        const char *err = "Error opening file: output.txt not found\n";
        write(2, err, strlen(err));
        return 1;
    }

    /* 2. READ in a loop until the kernel says "0 bytes = end of file".
     *    read() may legally return fewer than sizeof(buffer) bytes — it
     *    returns whatever is available right now — so we must loop.       */
    while ((bytesRead = read(fd, buffer, sizeof(buffer))) > 0) {
        /* 3. WRITE exactly the bytes we got to the terminal.             */
        if (write(1, buffer, (size_t)bytesRead) != bytesRead) {
            const char *err = "Error: short write to stdout\n";
            write(2, err, strlen(err));
            close(fd);
            return 1;
        }
    }

    if (bytesRead < 0) {
        const char *err = "Error reading output.txt\n";
        write(2, err, strlen(err));
        close(fd);
        return 1;
    }

    /* 4. CLOSE the descriptor.                                          */
    close(fd);
    return 0;
}
