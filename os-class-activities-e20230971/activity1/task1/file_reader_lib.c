/* file_reader_lib.c — VERSION A (library functions)
 * Class Activity 1, Task 1 Part B
 *
 * Reads output.txt with the C standard library: fopen("r") + fgets() loop.
 * fgets() returns one line at a time and handles the internal FILE buffer
 * (normally 4096 bytes) for you.
 *
 * Compile: gcc -o file_reader_lib file_reader_lib.c
 * Run:     ./file_reader_lib
 */
#include <stdio.h>

int main() {
    FILE *fp = fopen("output.txt", "r");
    if (fp == NULL) {
        perror("Error opening file");
        return 1;
    }

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        printf("%s", buffer);
    }

    fclose(fp);
    return 0;
}
