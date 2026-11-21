/* dir_list_sys.c — VERSION B (system calls for the output path)
 * Class Activity 1, Task 2  — WRITTEN BY: AOV CHEASIN (e20230971)
 *
 * Identical logic to dir_list_lib.c, but every character that reaches the
 * terminal goes through write(1, ...) instead of printf().
 *
 * Why snprintf() is still needed: write() copies BYTES. It knows nothing
 * about %-30s padding or about turning an integer into "1234". snprintf()
 * is a pure user-space formatter — it builds the final string in a buffer,
 * and only then do we hand those bytes to the kernel with write().
 *
 * Output is byte-for-byte identical to the library version (verified with
 * diff in command_used_task2.txt).
 *
 * Compile: gcc -Wall -o dir_list_sys dir_list_sys.c
 * Run:     ./dir_list_sys
 */
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>    /* only for snprintf() — formatting, not output */

int main(void) {
    char buffer[512];
    int  len;

    /* 1. Open the current directory. */
    DIR *dir = opendir(".");
    if (dir == NULL) {
        const char *err = "Error opening directory\n";
        write(2, err, 25);
        return 1;
    }

    struct dirent *entry;
    struct stat    fileStat;

    /* 2. Header lines, written straight to fd 1. */
    len = snprintf(buffer, sizeof(buffer), "%-30s %10s\n",
                   "Filename", "Size (bytes)");
    write(1, buffer, (size_t)len);

    len = snprintf(buffer, sizeof(buffer), "%-30s %10s\n",
                   "------------------------------", "----------");
    write(1, buffer, (size_t)len);

    /* 3. Walk the directory. readdir() is itself a getdents64() wrapper. */
    while ((entry = readdir(dir)) != NULL) {
        /* 4. stat() fills in the inode metadata we need (st_size).        */
        if (stat(entry->d_name, &fileStat) == 0) {
            /* 5. Format into memory, then push the bytes to the kernel.   */
            len = snprintf(buffer, sizeof(buffer), "%-30s %10ld\n",
                           entry->d_name, (long)fileStat.st_size);
            if (len > 0) {
                if ((size_t)len > sizeof(buffer)) {
                    len = (int)sizeof(buffer);   /* snprintf truncated */
                }
                write(1, buffer, (size_t)len);
            }
        }
    }

    /* 6. Release the directory stream. */
    closedir(dir);
    return 0;
}
