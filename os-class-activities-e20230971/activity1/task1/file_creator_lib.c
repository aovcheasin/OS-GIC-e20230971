/* file_creator_lib.c — VERSION A (library functions)
 * Class Activity 1, Task 1 Part A
 *
 * This is the "provided" reference version. It uses the C standard library
 * (fopen / fprintf / fclose / printf) — every one of those calls is a thin
 * user-space wrapper that eventually issues open()/write()/close().
 *
 * Compile: gcc -o file_creator_lib file_creator_lib.c
 * Run:     ./file_creator_lib && cat output.txt
 */
#include <stdio.h>

int main() {
    FILE *fp = fopen("output.txt", "w");
    if (fp == NULL) {
        perror("Error opening file");
        return 1;
    }

    fprintf(fp, "Hello from Operating Systems class!\n");
    fclose(fp);

    printf("File created successfully!\n");
    return 0;
}
