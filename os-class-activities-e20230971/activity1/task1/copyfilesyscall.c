/* copyfilesyscall.c — Warm-Up Example 3
 * Copies result.txt to copyresult.txt using only system calls.
 *   open  -> get descriptors (3 = source, 4 = destination)
 *   read  -> pull a chunk into the buffer
 *   write -> push exactly that many bytes out
 *   close -> release both descriptors
 * Compile: gcc -o copyfilesyscall copyfilesyscall.c
 */
#include <fcntl.h>
#include <unistd.h>

int main(void) {
    char    buffer[1024];
    ssize_t bytesRead;

    /* Open source file for reading. */
    int src = open("result.txt", O_RDONLY);
    if (src < 0) {
        const char *err = "Error: cannot open result.txt\n";
        write(2, err, 30);  /* fd 2 = stderr */
        return 1;
    }

    /* Create/open destination for writing; 0644 = rw-r--r--. */
    int dst = open("copyresult.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (dst < 0) {
        const char *err = "Error: cannot create copyresult.txt\n";
        write(2, err, 36);
        close(src);
        return 1;
    }

    /* Copy chunk by chunk until read() returns 0 (end of file). */
    while ((bytesRead = read(src, buffer, sizeof(buffer))) > 0) {
        if (write(dst, buffer, (size_t)bytesRead) != bytesRead) {
            const char *err = "Error: short write\n";
            write(2, err, 19);
            close(src);
            close(dst);
            return 1;
        }
    }

    close(src);
    close(dst);

    const char *msg = "File copied successfully!\n";
    write(1, msg, 25);  /* confirmation to the terminal */
    return 0;
}
