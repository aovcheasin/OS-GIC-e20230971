/* winprocess.c — Process creation on Windows with CreateProcess()
 * Class Activity 2, Task 2   — AOV CHEASIN (e20230971)
 *
 * Windows has no fork(): CreateProcess() creates the process AND loads the
 * program image in a single call. The parent gets a HANDLE and a PID back.
 *
 * Compile (MinGW):  gcc -o winprocess winprocess.c
 * Compile (MSVC):   cl winprocess.c
 * Run:              .\winprocess.exe
 */
#include <stdio.h>
#include <windows.h>

int main(void) {
    STARTUPINFOA        si;
    PROCESS_INFORMATION pi;

    /* Both structures MUST be zero-initialised; si.cb must hold its own size
     * or CreateProcess() rejects the call. */
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    printf("Parent process (PID: %lu) — creating child...\n", GetCurrentProcessId());

    /* Full path to the executable. If 32-bit mspaint is used on a 64-bit
     * Windows, the real path may be C:\Windows\SysWOW64\mspaint.exe — use
     * Task Manager > "Open file location" to confirm on your machine. */
    if (!CreateProcessA(
            "C:\\Windows\\System32\\mspaint.exe", /* lpApplicationName */
            NULL,           /* lpCommandLine (unused when app name is given) */
            NULL,           /* lpProcessAttributes   -> default security */
            NULL,           /* lpThreadAttributes    -> default security */
            FALSE,          /* bInheritHandles       -> child gets no handles */
            0,              /* dwCreationFlags       -> defaults */
            NULL,           /* lpEnvironment         -> inherit parent's */
            NULL,           /* lpCurrentDirectory    -> inherit parent's */
            &si,            /* lpStartupInfo         -> console/stdio setup */
            &pi             /* lpProcessInformation  -> handle + PID back out */
        ))
    {
        fprintf(stderr, "CreateProcess failed (error %lu).\n", GetLastError());
        return 1;
    }

    printf("Child process created!\n");
    printf("  Child PID:       %lu\n", pi.dwProcessId);
    printf("  Child Thread ID: %lu\n", pi.dwThreadId);
    printf("  Child HANDLE:    %p\n", (void *)pi.hProcess);

    printf("Parent: waiting for child (mspaint) to exit...\n");
    printf(">>> Open Task Manager now and take a screenshot! <<<\n");
    printf(">>> Then close mspaint to let this program finish. <<<\n");

    /* Blocks until the child process object is signalled (i.e. exits).
     * INFINITE = no timeout, like waitpid(pid, &st, 0). */
    WaitForSingleObject(pi.hProcess, INFINITE);

    /* Report the exit code, the Windows analogue of WEXITSTATUS(status). */
    {
        DWORD code = 0;
        if (GetExitCodeProcess(pi.hProcess, &code))
            printf("Parent: child exited with code %lu. Cleaning up.\n",
                   (unsigned long)code);
    }

    /* Every kernel handle is a reference-counted object; if we never close
     * it, the process object stays alive until OUR process dies (a leak). */
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    return 0;
}
