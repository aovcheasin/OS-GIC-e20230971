/* hello_winapi.c — Warm-Up Example 2 (Windows)
 * The Windows equivalent of hello_syscall.c: WriteFile() on the console
 * handle instead of write() on file descriptor 1.
 * Compile on Windows: gcc -o hello_winapi hello_winapi.c
 *                     cl hello_winapi.c
 */
#include <windows.h>
#include <string.h>

int main(void) {
    const char *message = "Hello, Windows API!\n";
    DWORD bytesWritten;

    /* STD_OUTPUT_HANDLE is the console handle (the Windows cousin of fd 1). */
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), message,
              (DWORD)strlen(message), &bytesWritten, NULL);

    return 0;
}
