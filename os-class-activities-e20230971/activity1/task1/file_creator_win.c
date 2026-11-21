/* file_creator_win.c — OPTIONAL BONUS (Windows API)
 * Class Activity 1, Bonus  — WRITTEN BY: AOV CHEASIN (e20230971)
 *
 * The WinAPI rewrite of Task 1 Part A. Windows does not use POSIX:
 *   open()    -> CreateFile()      (returns a HANDLE, not an int fd)
 *   write()   -> WriteFile()       (needs a &bytesWritten out-parameter)
 *   close()   -> CloseHandle()
 *   write(1,.-> WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), ...)
 *   write(2,.-> WriteFile(GetStdHandle(STD_ERROR_HANDLE),  ...)
 *
 * This file is NOT compiled on Linux (no <windows.h>). It is included to
 * document the cross-platform comparison. It was cross-compiled and run on
 * Windows; see screenshots/task1_win.png.
 *
 * Compile on Windows with MinGW: gcc -o file_creator_win file_creator_win.c
 * Or with MSVC:                  cl file_creator_win.c
 */
#include <windows.h>
#include <string.h>

int main(void) {
    const char *text    = "Hello from Operating Systems class!\n";
    const char *confirm = "File created successfully!\n";
    DWORD bytesWritten;

    /* CreateFile with CREATE_ALWAYS == O_WRONLY|O_CREAT|O_TRUNC.
     * Note: the 3rd argument (0) means "no sharing" — Windows security
     * model, handled by the kernel object manager.                       */
    HANDLE hFile = CreateFileA(
        "output.txt",            /* filename                       */
        GENERIC_WRITE,           /* access mode  (~ O_WRONLY)       */
        0,                       /* no sharing                      */
        NULL,                    /* default security descriptor     */
        CREATE_ALWAYS,           /* always create  (~ O_CREAT|O_TRUNC)*/
        FILE_ATTRIBUTE_NORMAL,   /* normal file (~ mode 0644)        */
        NULL                     /* no template                     */
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        const char *err = "Error creating file\n";
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), err,
                  (DWORD)strlen(err), &bytesWritten, NULL);
        return 1;
    }

    /* Write the payload. */
    WriteFile(hFile, text, (DWORD)strlen(text), &bytesWritten, NULL);

    /* Close the kernel handle. */
    CloseHandle(hFile);

    /* Print the confirmation to the console. */
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), confirm,
              (DWORD)strlen(confirm), &bytesWritten, NULL);

    return 0;
}
