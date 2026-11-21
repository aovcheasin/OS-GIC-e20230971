/* dir_list_lib.c — VERSION A (library functions)
 * Class Activity 1, Task 2
 *
 * Lists every entry in the current directory with its size in bytes.
 * opendir()/readdir() already ARE system-call wrappers (getdents64), but the
 * OUTPUT here goes through printf(), i.e. stdio's buffered user-space path.
 * Task 2 asks us to keep the directory calls and replace only the output.
 *
 * Compile: gcc -o dir_list_lib dir_list_lib.c
 * Run:     ./dir_list_lib
 */
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>

int main(void) {
    DIR *dir = opendir(".");
    if (dir == NULL) {
        perror("Error opening directory");
        return 1;
    }

    struct dirent *entry;
    struct stat    fileStat;

    printf("%-30s %10s\n", "Filename", "Size (bytes)");
    printf("%-30s %10s\n", "------------------------------", "----------");

    while ((entry = readdir(dir)) != NULL) {
        if (stat(entry->d_name, &fileStat) == 0) {
            printf("%-30s %10ld\n", entry->d_name, (long)fileStat.st_size);
        }
    }

    closedir(dir);
    return 0;
}
