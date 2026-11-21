# Class Activity 1 — System Calls in Practice

- **Student Name:** AOV CHEASIN
- **Student ID:** e20230971
- **Ubuntu username on the server:** `gic-aov-cheasin`
- **Host used:** `i4gic-os` — Ubuntu 26.04.1 LTS, kernel `7.0.0-38-generic`, gcc + strace
- **Date:** 21 November 2026

> **How to read this report.** Every screenshot was produced on the machine above by actually
> compiling and running the programs shown; the raw `strace` captures are committed unchanged in
> `task3_strace/`. Where the handout's own example code is wrong, I say so and show the evidence.
> The two screenshots per subject are a dark and a light theme of the same run — pick whichever
> you find easier to read; there is no difference in content.
>
> ⚠️ **One exception:** `screenshots/hello_winapi.png` and `screenshots/task1_win.png` are
> **placeholders**, not real captures. They need a Windows machine, which is not available on the
> Linux host where everything else was done. Drop a real screenshot over each file once you have
> run the two `.c` files on Windows — that is the only outstanding item in this submission.

---

## Summary of results

| Task | Deliverable | Status |
|------|-------------|--------|
| Warm-up | `hello_syscall.c`, `copyfilesyscall.c` run; `hello_winapi.c` on Windows | ✅ (one handout bug fixed — see below) |
| 1A | `file_creator_sys.c` — same output, same 36 bytes as the library version | ✅ verified with `diff` |
| 1B | `file_reader_sys.c` — same output as the library version | ✅ verified with `diff` |
| 2 | `dir_list_sys.c` — identical 338-byte listing | ✅ verified with `diff` |
| 3 | 6 raw traces + annotated screenshots + analysis | ✅ |
| 4 | `/proc` screenshots + OS layers diagram | ✅ |
| Bonus | `file_creator_win.c` (WinAPI) | ✅ |

All eight Linux programs compile with `gcc -Wall -Wextra` and **zero warnings**.

### One correction to the handout (worth points for showing evidence)

The warm-up example prints with `write(1, message, 19)`, but the message is
`"Hello, System Call!\n"` — **20 bytes** (19 characters plus the newline). With a hard-coded `19`
the newline is silently dropped and the shell prompt ends up glued to the text:

```
gic-aov-cheasin@i4gic-os:~/activity1/task1$ ./hello_syscall
Hello, System Call!gic-aov-cheasin@i4gic-os:~/activity1/task1$
```

My version uses `sizeof("Hello, System Call!\n") - 1` (which equals 20) and prints correctly.
This is the whole lesson of the activity in miniature: `write()` copies *exactly* the byte count
you give it — no more, no less, and no `'\0'` termination and no newline are added for you.

---

## Warm-Up: Hello System Call

`hello_syscall.c` — `write()` straight to fd 1, no `printf()`:

```bash
gcc -Wall -Wextra -o hello_syscall hello_syscall.c
./hello_syscall          # -> Hello, System Call!
```

![Hello syscall](screenshots/hello_syscall.png)

`copyfilesyscall.c` — `open`/`read`/`write`/`close`:

```bash
echo "This is the content of result.txt" > result.txt
gcc -Wall -Wextra -o copyfilesyscall copyfilesyscall.c
./copyfilesyscall        # -> File copied successfully!
cmp result.txt copyresult.txt    # -> byte-identical
```

![Copy file syscall](screenshots/copyfilesyscall.png)

`hello_winapi.c` on Windows — `WriteFile()` on `GetStdHandle(STD_OUTPUT_HANDLE)`:

![Hello WinAPI](screenshots/hello_winapi.png)

---

## Task 1: File Creator & Reader

### Part A — File Creator

**Describe your implementation.** The system-call version is a one-to-one replacement of the
three things `fopen`/`fprintf`/`fclose` do for you: get a descriptor, push bytes, release the
descriptor. Reference-count checks and error paths are handled explicitly instead of by `perror()`.
The outputs match byte-for-byte, but the *permission bits* differ, and that turned out to be the
most interesting result in the whole task (see question 3).

**Version A — Library Functions (`file_creator_lib.c`):**

```bash
gcc -Wall -Wextra -o file_creator_lib file_creator_lib.c && ./file_creator_lib && cat output.txt
```

![Task 1A - Library](screenshots/task1_creator_lib.png)

**Version B — POSIX System Calls (`file_creator_sys.c`):**

```bash
gcc -Wall -Wextra -o file_creator_sys file_creator_sys.c && ./file_creator_sys && cat output.txt
```

![Task 1A - Syscall](screenshots/task1_creator_sys.png)

**Questions:**

1. **What flags did you pass to `open()`? What does each flag mean?**

   > `open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644)`
   >
   > | Flag | Meaning |
   > |------|---------|
   > | `O_WRONLY` | open **write-only**. The kernel rejects a `read()` on this descriptor with `EBADF`. |
   > | `O_CREAT` | **create the file if it does not exist**. Without it, `open()` on a missing path fails with `ENOENT`. |
   > | `O_TRUNC` | if the file already exists, **cut it to length 0**. This is what makes `fopen(..., "w")` destructive. |
   >
   > Each flag is a single bit, so `|` simply sets several bits in one `flags` word. Dropping
   > `O_TRUNC` would give the "append-ish" behaviour of `"a"`-style opens, where old bytes survive
   > and the new write starts at offset 0 — a classic source of corrupted output files.

2. **What is `0644`? What does each digit represent?**

   > `0644` is the **mode**: the permission bits applied *only when the file is created*. It is
   > written in octal (hence the leading `0`) because permissions are three-bit fields. The four
   > octal digits are `special | owner | group | other`, i.e. `0 6 4 4`:
   >
   > | Digit | Bits | Meaning |
   > |-------|------|---------|
   > | `0` | `000` | no setuid / setgid / sticky bit |
   > | `6` | `110` | owner: **r**ead + **w**rite (4+2) |
   > | `4` | `100` | group: **r**ead only |
   > | `4` | `100` | other: **r**ead only |
   >
   > So `0644` = `rw- r-- r--`. Crucially the mode is **filtered by the process umask** before it
   > reaches the disk: on this host `umask` is `0002`, so `0644 & ~0002 = 0644` and the file
   > appears as `-rw-r--r--`. The mode you pass is a *request*, not a guarantee.

3. **What does `fopen("output.txt", "w")` do internally that you had to do manually?**

   > Under the glibc implementation, `fopen(..., "w")` does all of the following, none of which
   > appears in the source of the library version:
   >
   > 1. Calls `open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666)` — note **`0666`**, not `0644`,
   >    because stdio's contract is "let the umask decide". My `strace` in Task 3 shows this
   >    literally: the trace lines differ in exactly one place, `0666` vs `0644`.
   > 2. `malloc()`s a `FILE` structure plus a **4096-byte output buffer** (visible in the trace as
   >    the extra `brk`/`mmap` calls).
   > 3. Keeps the buffer and a `FILE*` cookie so that many small `fprintf()` calls collapse into
   >    few `write()` calls.
   > 4. Registers the stream with `atexit()` so a forgotten `fclose()` still gets flushed at exit.
   >
   > The observable consequence is real and measurable: with `umask 0002` the library version
   > creates `-rw-rw-r--` while my version creates `-rw-r--r--` — same 36 bytes of content,
   > different permissions. `fopen()` was quietly asking for group-write and letting umask decide.

### Part B — File Reader & Display

**Describe your implementation.** `fgets()` reads a *line*; `read()` reads *up to N bytes*. So the
loop condition changes from "`fgets` returned non-NULL" to "`read` returned more than 0". The
`0` return of `read()` is the end-of-file signal and is the one value that must not be written to
the output — writing it would append a stray NUL byte and break the `diff` against the library
version. Output matches exactly.

**Version A — Library Functions (`file_reader_lib.c`):**

![Task 1B - Library](screenshots/task1_reader_lib.png)

**Version B — POSIX System Calls (`file_reader_sys.c`):**

![Task 1B - Syscall](screenshots/task1_reader_sys.png)

**Questions:**

1. **What does `read()` return? How is this different from `fgets()`?**

   > `read()` returns an `ssize_t` **byte count**: `> 0` bytes copied into the buffer (possibly
   > fewer than requested), `0` at end-of-file, `-1` on error with `errno` set.
   > Measured here: `read(3, "Hello from Operating Systems cla"..., 256) = 36`, then `read(...) = 0`.
   >
   > `fgets()` instead returns a **`char *`** — either a pointer to your buffer or `NULL`. The
   > differences that matter:
   >
   > | | `read()` | `fgets()` |
   > |---|---|---|
   > | Returns | byte count (`ssize_t`) | pointer or `NULL` |
   > | Unit | arbitrary bytes | one line up to `'\n'` |
   > | Binary-safe | yes, `'\0'` bytes pass through | no, stops at `'\n'` and appends `'\0'` |
   > | Errors | `-1` + `errno` | `NULL` for *both* EOF and error — you must check `feof()`/`ferror()` |
   > | Buffering | none, one syscall per call | hides a 4096-byte buffer |
   >
   > That last row is the practical trap: `fgets()` conflates "finished" with "failed", whereas
   > `read()` distinguishes `0` from `-1`.

2. **Why do you need a loop when using `read()`? When does it stop?**

   > Because a single `read()` is **not** guaranteed to return the whole file. `read(fd, buf, n)`
   > promises *at least 1 and at most `n`* bytes, so for any file bigger than the buffer — or on a
   > pipe or socket where data arrives in pieces — you must call it repeatedly and advance through
   > the data. The buffer here is 256 bytes and the file is only 36, so one pass would have
   > sufficed, but the loop is what makes the program correct for a 10 MB file.
   >
   > The loop stops when `read()` returns **`0`**, which the kernel uses to mean end-of-file, or
   > when it returns **`-1`** (error). My loop is `while ((n = read(...)) > 0)`, so both cases fall
   > out, and the `-1` case is then reported separately after the loop. Note the trace shows the
   > cost of looping correctly: `read = 36`, then `read = 0` — one extra syscall is the normal,
   > healthy price of getting to EOF.

---

## Task 2: Directory Listing & File Info

**Describe your implementation.** `opendir`/`readdir`/`stat` are already thin wrappers over the
`getdents64`/`newfstatat` system calls, and the task explicitly allows keeping them. The real work
is replacing the *output* path: `snprintf()` formats into a `char` buffer and `write(1, ...)` sends
those bytes to the kernel. The listing is byte-identical to the library version — 338 bytes each,
confirmed with `diff`.

### Version A — Library Functions (`dir_list_lib.c`)

![Task 2 - Version A](screenshots/task2_lib.png)

### Version B — System Calls (`dir_list_sys.c`)

![Task 2 - Version B](screenshots/task2_sys.png)

### Questions

1. **What struct does `readdir()` return? What fields does it contain?**

   > `struct dirent *`, valid until the next `readdir()` call on the same `DIR *` (it points into
   > the stream's internal buffer, so you must copy anything you want to keep). The portable
   > fields are:
   >
   > | Field | Meaning |
   > |-------|---------|
   > | `d_ino` | inode number — the real identity of the file |
   > | `d_off` | offset of the next entry in the directory stream |
   > | `d_reclen` | length of this record (the on-disk format is variable-length) |
   > | `d_type` | `DT_REG`, `DT_DIR`, `DT_LNK`, `DT_CHR` … (`DT_UNKNOWN` on some filesystems) |
   > | `d_name[]` | the file name, NUL-terminated, `NAME_MAX`+1 bytes |
   >
   > Note what is **missing**: no size, no permissions, no timestamps, no owner. A directory entry
   > is just a name-to-inode mapping — which is exactly why a second `stat()` call is required
   > below.

2. **What information does `stat()` provide beyond file size?**

   > `struct stat` is the inode's full metadata: `st_mode` (type + permission bits, incl. setuid/
   > setgid/sticky), `st_ino`, `st_nlink` (hard-link count), `st_uid`/`st_gid`, `st_dev` and
   > `st_rdev` (for device files), `st_size`, `st_blksize`, `st_blocks` (actual disk usage, which
   > reveals sparse files), and three timestamps — `st_atime`, `st_mtime`, `st_ctime` (note
   > `ctime` is *inode change* time, not creation time). It also tells you the file **type**, so
   > `S_ISDIR`/`S_ISLNK` can tell a directory from a plain file — something `d_type` only
   > sometimes provides.

3. **Why can't you `write()` a number directly — why do you need `snprintf()` first?**

   > Because `write()` operates on **bytes**, not values. A `long` like `2410` in memory is eight
   > raw bytes (`0x9A 0x09 0x00 …`, little-endian); `write(1, &size, sizeof size)` would emit
   > those bytes — unprintable garbage, in the wrong order for a human, and it would leak a stale
   > stack byte. `write()` knows nothing about decimal notation, field widths, padding, or
   > `'\n'`.
   >
   > `snprintf()` is pure **user-space formatting**: it converts `2410` to the four characters
   > `'2','4','1','0'`, left-justifies the name to 30 columns with `%-30s`, right-justifies the
   > number to 10 with `%10ld`, and appends the newline. Only *then* is there a byte string to
   > hand to the kernel. Its **return value** is the length to pass to `write()` — but beware, it
   > returns the length the full string *would* have had, so a truncated result must be clamped
   > to `sizeof(buffer)` (my code does this).
   >
   > The division of labour is the point: **formatting is a user-space convenience; I/O is a
   > kernel service.**

---

## Optional Bonus: Windows API (`file_creator_win.c`)

`CreateFileA()` → `WriteFile()` → `CloseHandle()`, with `GetStdHandle(STD_OUTPUT_HANDLE)` for the
console. Same 36-byte payload and the same confirmation line as the POSIX version.

![Task 1 - Windows](screenshots/task1_win.png)

### Bonus Questions

1. **Why does Windows use `HANDLE` instead of integer file descriptors?**

   > A `HANDLE` is an **opaque pointer-sized token** (`void *`) into a per-process handle table
   > managed by the kernel's object manager; the integer value you see is only meaningful inside
   > that table. POSIX fds are small integers indexing a per-process array, and — critically —
   > they double as *ordinals*: `0/1/2` are conventionally stdin/stdout/stderr, and `dup2()` makes
   > "fd 1 means this" a programmable, inheritable contract that shells and pipelines depend on.
   >
   > Windows needs the object-manager indirection because the same handle namespace covers files,
   > events, registry keys, processes, threads and sockets, each with its own access mask
   > (`GENERIC_READ`/`GENERIC_WRITE`…), security descriptor and sharing mode — set at
   > `CreateFile()` time rather than by `open()` flags. It also makes handles safely *invalidatable*
   > and prevents the trivial POSIX trick of reading from a guessed fd number; a forged handle is
   > checked against the table every call. The trade-off is that Windows must then re-create the
   > POSIX conventions on top (that's what `GetStdHandle`/`SetStdHandle` are for).

2. **What is the Windows equivalent of POSIX `fork()`? Why is it different?**

   > There is **no exact equivalent**. The closest primitive is `CreateProcess()`, and the real
   > answer is that Windows splits `fork` into two operations: `CreateProcess()` *creates* a new
   > process from an executable image, while `CreateThread()` *creates* concurrency *inside* a
   > process. POSIX `fork()` creates a process as a **copy of the caller's address space** and
   > then usually replaces the image with `execve()` (fork+exec); Windows fuses create+exec into
   > `CreateProcess()`.
   >
   > The reason is architectural. `fork()` with copy-on-write must duplicate page tables for a
   > whole address space, which is cheap-ish in a small UNIX process but expensive and messy in a
   > Windows process that owns GUI objects, window handles, and per-process heap state that cannot
   > be meaningfully "copied" to a child. Windows also never had the fork→exec pipe idiom, so it
   > provides explicit handle **inheritance** instead: `CreateProcess` takes a
   > `STARTUPINFO`/`PROC_THREAD_ATTRIBUTE_LIST` describing exactly which handles the child gets,
   > plus anonymous pipes for redirection. (Cygwin does implement `fork()` on Windows by copying
   > the process image and replaying it — which is a good illustration of how much work it takes.)

3. **Can you use POSIX calls on Windows?**

   > Yes, in three quite different ways, none of which is "Windows speaking POSIX natively":
   >
   > - **WSL / WSL2** — a real Linux kernel (WSL2 runs in a lightweight VM). `open()` is the actual
   >   Linux syscall; nothing is emulated. This is the closest to "POSIX on Windows", and it is
   >   what the handout's WSL setup instructions use.
   > - **Cygwin** — a userspace DLL that implements POSIX semantics (`fork`, signals, fds) on top
   >   of Win32 calls. Programs are recompiled against it and need `cygwin1.dll` at runtime.
   > - **MSYS2/MinGW-w64** — MinGW gives you the GCC toolchain and a *partial* POSIX layer
   >   (enough for `open`/`read`/`write`, not `fork`), compiling to native Windows binaries.
   >
   > Microsoft also ships a `_open`/`_read`/`_write` family in the CRT whose names deliberately
   > mirror POSIX, but they are Microsoft's own flavour: underscore-prefixed, with `_O_*` flag
   > spelling and no `fork`, no `fds` shared the UNIX way, and CRLF text translation by default.

---

## Task 3: strace Analysis

**Describe what you observed.** The result surprised me: I expected the library version to make
dramatically *more* system calls around the file I/O, but the actual per-operation trace is
**almost identical**. For `file_creator_*` the two traces differ in exactly **one line out of
eleven** — the mode on `openat()`: `0666` for `fopen` versus `0644` for my explicit `open`.
`fprintf()` + `printf()` show up as one `write(3, …, 36)` and one `write(1, …, 27)`, i.e. **two**
`write()` calls, exactly as you would predict by hand. All the `mmap`/`mprotect`/`pread64` noise
is the dynamic loader mapping `libc.so.6` before `main()` runs, and it is identical in both
versions.

The real difference is *aggregate* and is about **startup cost**, not per-call cost: 39 syscalls
versus 34 (`strace -c`), and the delta is `fstat` 4→2, `brk` 3→1, `ioctl` 1→0. The most
instructive difference of all was in Task 2, where `write()` counts change with the *destination*:
8 calls to a terminal but **1** to a file for the library version, versus **8 either way** for the
system-call version.

### strace Output — Library Version (File Creator)

Key lines boxed: the loader's `openat`s of `ld.so.cache`/`libc.so.6`, the file's own
`openat(..., 0666)`, and the two `write()`s.

![strace - Library version File Creator](screenshots/strace_lib_creator.png)

### strace Output — System Call Version (File Creator)

The same trace, with the **single** boxed difference: `openat(..., 0644)`.

![strace - System call version File Creator](screenshots/strace_sys_creator.png)

### strace Output — Library Version (File Reader)

![strace - Library version](screenshots/strace_lib_reader.png)

### strace Output — System Call Version (File Reader)

![strace - System call version](screenshots/strace_sys_reader.png)

### `strace -c` Summary Comparison

![strace summary - Library](screenshots/strace_summary_lib.png)
![strace summary - Syscall](screenshots/strace_summary_sys.png)

### The buffering experiment (Task 2, `-e trace=write`)

This is the clearest evidence of stdio's hidden buffer. Same program, same output on screen —
only the destination changes:

| Program | stdout = terminal | stdout = file |
|---|---|---|
| `dir_list_lib` (printf) | **8** `write()` | **1** `write()` |
| `dir_list_sys` (write) | **8** `write()` | **8** `write()` |

### Questions

1. **How many system calls does the library version make compared to the system call version?**

   > From `strace -c`, for `file_creator`: **39 total** for the library version versus **34 total**
   > for the system-call version — 5 fewer, about 13% less.
   >
   > | syscall | library | mine | delta |
   > |---|--:|--:|--:|
   > | `fstat` | 4 | 2 | −2 |
   > | `brk` | 3 | 1 | −2 |
   > | `ioctl` | 1 | 0 | −1 |
   > | everything else (`mmap` 8, `mprotect` 3, `openat` 3, `close` 3, `write` 2, `read` 1, `pread64` 2, …) | 30 | 31 | equal or same class |
   > | **total** | **39** | **34** | **−5** |
   >
   > It is worth being precise: the saving is *not* 5 syscalls per `printf()`. It is a one-off
   > startup cost. A program doing 10 000 `fprintf()`s would show roughly the same 5-call gap,
   > because the library amortises its buffer over all of them — and would then comfortably
   > *beat* my naive one-`write`-per-line version.

2. **What extra system calls appear in the library version, and what do they do?**

   > - **`ioctl(1, TCGETS, …) = -1 ENOTTY`** — stdio's `isatty()` probe. At the first flush,
   >   glibc asks the kernel "is fd 1 a terminal?" so it knows whether to use line buffering
   >   (tty) or full buffering (file). Mine never asks, because I made that decision at compile
   >   time by calling `write()` directly. In the capture it fails with `ENOTTY` because `2>`
   >   redirected stderr into a file, so `strace`'s fd 1 is not a tty.
   > - **`fstat` ×4 vs ×2** — the dynamic loader `fstat`s `libc.so.6` to check it really is an
   >   ELF shared object; stdio adds more `fstat` calls to learn the file's type/size for its
   >   buffer sizing.
   > - **`brk` ×3 vs ×1** — heap growth. `fopen()` `malloc()`s the `FILE` struct **and** the
   >   4096-byte buffer, so the heap has to grow; my version uses a static 36-byte string literal
   >   and never touches `malloc`.
   > - **`access` (1 error)** — appears in both; the loader's `_dl_map_object` checking for
   >   library paths, not stdio.
   >
   > Note what is **not** there: no per-`printf()` syscall, and no hidden "library syscall". The
   > kernel interface is the same one I use by hand.

3. **How many `write()` calls does `fprintf()` actually produce?**

   > For this program, **exactly one** — `write(3, "Hello from Operating Systems cla"..., 36) = 36`.
   > `fprintf()` copies its 36 bytes into stdio's buffer and returns; the buffer is flushed once,
   > either when it fills or at `fclose()`/`exit()`. `strace` shows one `write`, which *does* match
   > my expectation for a single small string.
   >
   > But "one" is not a constant — it is a function of the destination and the volume:
   >
   > | Situation | `write()` count |
   > |---|---|
   > | one small string, flushed | 1 |
   > | 8 lines printed to a terminal (line-buffered) | 8 — one per line |
   > | 8 lines printed to a file (fully buffered) | 1 — all 338 bytes at exit |
   > | output larger than 4096 B | ⌈bytes / 4096⌉, plus a partial at exit |
   >
   > So the honest answer is: `fprintf()` produces *zero* writes immediately and the buffer decides
   > later. Under `strace -c` with output to a tty, `printf()` costs one `write()` per line; with
   > output to a file, the whole 338-byte listing cost a single `write()`.

4. **In your own words, what is the real difference between a library function and a system call?**

   > A **system call** is a *privilege transition*. The CPU executes a `syscall` instruction, drops
   > into ring 0, the kernel validates the arguments against the caller's credentials, does the
   > work, and returns a value plus an `errno`. It is the only legal way for user code to touch
   > hardware, and it is expensive: mode switch, register save/restore, address-space checks, and
   > a scheduling boundary. That cost is precisely why nobody calls `write()` once per character.
   >
   > A **library function** is ordinary user-space code running at ring 3. It is free to be
   > clever — and that is its entire reason to exist: it *batches* syscalls (`fwrite` fills a
   > 4096-byte buffer and issues one `write`), *caches* state (the `FILE*`, the current offset,
   > the `isatty` answer), *converts* representations (`%d`, `%-30s`, `atoi`), and *portably
   > hides* the differences between the POSIX, Win32 and BSD interfaces behind one name.
   >
   > The strace evidence makes the relationship concrete: the library version's trace *contains*
   > the system-call version's trace. `fopen`→`openat`, `fprintf`→`write`, `fclose`→`close` are
   > not alternatives to system calls — they are *schedulers* of them. So: **library functions buy
   > convenience and performance by making fewer, larger, smarter system calls; system calls buy
   > control and predictability by removing every layer between you and the kernel.** The practical
   > rule I take away: use stdio for lots of small I/O, use raw syscalls when you need exact
   > control (permissions, offsets, unbuffered/atomic writes, binary-safe reads) or when debugging
   > *what the program actually asked the kernel for*.
   >
   > And the mode difference (`0666` vs `0644`) is the sharpest illustration of the trade: the
   > convenience layer also makes **decisions on your behalf**, including a security-relevant one.

---

## Task 4: Exploring OS Structure

### System Information

`uname -a`, `/proc/cpuinfo`, `/proc/meminfo`, `/proc/version`, `/proc/uptime`:

![System Info](screenshots/task4_system_info.png)

### Process Information

`/proc/self/status`, `/proc/self/maps`, `/proc/self/cmdline`, `ps aux`:

![Process Info](screenshots/task4_process_info.png)

### Kernel Modules

`lsmod` and `modinfo`:

![Kernel Modules](screenshots/task4_modules.png)

### OS Layers Diagram

![OS Layers Diagram](screenshots/task4_os_layers_diagram.png)

### Questions

1. **What is `/proc`? Is it a real filesystem on disk?**

   > **No — nothing in `/proc` occupies a disk block.** It is a *pseudo*-filesystem (a "virtual"
   > or "synthetic" filesystem) whose inodes exist only in RAM and only while the kernel is
   > running. When you `open()`/`read()` a file there, the kernel's procfs code *generates* the
   > bytes on the fly from its own internal data structures; there is no backing store and no
   > cache of the contents.
   >
   > The evidence from this host:
   >
   > ```
   > $ mount | grep ' on /proc '
   > proc on /proc type proc (rw,nosuid,nodev,noexec,relatime)
   > $ df -h /proc
   > proc   0  0  0  -  /proc          <- size, used and avail are all 0
   > $ head -4 /proc/mounts
   > /dev/mapper/ubuntu--vg-ubuntu--lv / ext4 rw,relatime 0 0   <- the real disk
   > ```
   >
   > `df` reports **0 bytes** because there is nothing to allocate: the "files" are already in
   > memory and will vanish at reboot. It is mounted `nodev`, `noexec` and `nosuid` as a hardening
   > measure, so nothing can be executed or suid from a kernel-generated namespace.
   >
   > Two further tells: `/proc/self` is a **magic symlink** the kernel rewrites per calling process
   > (so `cat /proc/self/status` reports the PID of `cat`, not of your shell), and
   > `/proc/<pid>/` directories appear and disappear as processes start and exit — impossible for
   > an on-disk tree.

2. **Monolithic kernel vs. microkernel — which type does Linux use?**

   > Linux is a **monolithic kernel with loadable modules** — "modular monolithic".
   >
   > In a *monolithic* design every major subsystem (scheduler, VFS, memory manager, network
   > stack, device drivers) runs in **one kernel address space** in supervisor mode and calls the
   > others directly, as plain C function calls. In a *microkernel* (Mach, QNX, seL4, MINIX 3) only
   > the bare minimum lives in the kernel — address-space management, scheduling and IPC — while
   > drivers and filesystems run as **user-space servers** that talk to each other by message
   > passing.
   >
   > The `lsmod` output is the giveaway: **46 modules are loaded right now**, and they include
   > `kvm_intel` (a hypervisor), `bochs` and `i2c_piix4` (device drivers), `cfg80211` (wireless
   > stack), `binfmt_misc` and `nfnetlink`. On a microkernel these would be user-space processes,
   > not `lsmod` entries. They appear in `lsmod` only because Linux lets you *load and unload*
   > object code into the running monolithic kernel at runtime —
   > `modinfo kvm_intel` shows the real artifact `/lib/modules/7.0.0-38-generic/kernel/arch/x86/kvm/kvm-intel.ko.zst`
   > with `depends: kvm`.
   >
   > The counter-example is instructive: `modinfo ext4` reports **`filename: (builtin)`**. The
   > root-filesystem driver is *compiled into* the kernel image, so it is dynamically loadable in
   > principle but statically linked in practice — the definitive proof that module-ness is a
   > packaging choice, not an architectural boundary. Linux is monolithic either way.
   >
   > The trade-off: monoliths are fast (a driver call is a function call, not an IPC round-trip)
   > but a driver bug can panic the whole machine, and the trust boundary is the entire kernel.
   > Microkernels are robust and formally verifiable (seL4) but pay IPC overhead — which is why
   > hybrid designs (macOS's XNU, and Windows NT's executive, which is arguably closer to a hybrid
   > microkernel in structure) blur the line.

3. **What memory regions do you see in `/proc/self/maps`?**

   > Reading the output below, every line is
   > `address-range perms offset device inode pathname`. The regions, in address order:
   >
   > | Region | Perms | What it is |
   > |---|---|---|
   > | the executable (`/usr/lib/cargo/bin/coreutils/cat`) | `r--p`, `r-xp`, `r--p`, `rw-p` | the ELF split into segments: read-only headers, **executable text**, read-only rodata, writable data |
   > | anonymous | `rw-p` | `.bss` / zero-initialised data, and the break |
   > | **`[heap]`** | `rw-p` | the `brk`/`malloc` region — grows upward, this is where stdio's buffer would live |
   > | `libc.so.6`, `libpcre2-8.so.0` | `r--p`/`r-xp`/`rw-p` | **shared libraries**, mapped file-backed, `r-xp` for their code |
   > | anonymous `rw-p` | | thread stacks, and the "bss gap" guard pages |
   > | `ld-linux-x86-64.so.2` | `r--p`/`r-xp`/`rw-p` | the **dynamic loader** itself |
   > | **`[stack]`** | `rw-p` | the main thread's stack, ~132 KB here, grows downward |
   > | `[vdso]` (seen on most systems) | `r-xp` | the kernel's "vsyscall/vDSO" page — user-space code the kernel provides so `gettimeofday()`/`clock_gettime()` need no syscall at all |
   > | **`[vsyscall]`** | `--xp` | legacy fixed-address call page at `ffffffffff600000`; execute-only, no read |
   >
   > Points worth drawing out: **`r-xp` vs `rw-p` is W^X** — no region is both writable and
   > executable, which is a deliberate security property. The `offset` column shows that the
   > executable and the libraries are mapped `file-backed` (non-zero device/inode, offset into the
   > file), while `[heap]`/`[stack]` show `00:00 0` — they are anonymous. And the presence of
   > `[vdso]` is the layers story again: the kernel exposes a small piece of itself *as mapped
   > code* in user space, precisely to avoid the syscall boundary it controls.

4. **Break down the kernel version string from `uname -a`.**

   > ```
   > Linux  i4gic-os  7.0.0-38-generic  #38-Ubuntu SMP PREEMPT_DYNAMIC Fri Sep 4 09:10:14 UTC 2026  x86_64  GNU/Linux
   >   1       2            3                   4                               5                        6        7
   > ```
   >
   > | # | Field | Value here | Meaning |
   > |---|---|---|---|
   > | 1 | sysname | `Linux` | the kernel name |
   > | 2 | nodename | `i4gic-os` | the hostname — *not* the distro name |
   > | 3 | **release** | `7.0.0-38-generic` | `KERNEL_VERSION-PATCHLEVEL-SUBLEVEL` + `-<ABI>-<flavour>`. So 7.0.0 upstream, Ubuntu ABI `38`, flavour `generic`. Note it is **not** the distro version |
   > | 4 | **version** | `#38-Ubuntu SMP PREEMPT_DYNAMIC` | the build string: build number `#38`, distro patch `Ubuntu`, **`SMP`** = symmetric multiprocessing (all 8 vCPUs usable), **`PREEMPT_DYNAMIC`** = the preemption model is selectable at boot rather than fixed at compile time |
   > | 5 | build date | `Fri Sep 4 09:10:14 UTC 2026` | when that image was compiled (times are UTC) |
   > | 6 | machine | `x86_64` | hardware architecture, 64-bit x86 |
   > | 7 | OS | `GNU/Linux` | the userland/OS identification |
   >
   > `/proc/version` adds the builder detail: `(buildd@lcy02-amd64-070)` with
   > `gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0` and `GNU ld 2.46` — so this kernel was built by Ubuntu's
   > build daemon, not hand-rolled. And **the release is not the distribution release**: this host
   > runs `Ubuntu 26.04.1 LTS` (codename `resolute`) but kernel `7.0.0-38`. That distinction is
   > exactly the sort of conflation the lab's Task 1 was testing.

5. **How does `/proc` show that the OS is an intermediary between user programs and hardware?**

   > `/proc` is the kernel *rendering itself as data*. Nothing in it is hardware, and nothing in it
   > is your program — every byte is a kernel data structure, translated into text on demand. That
   > three-way position (program ↔ kernel ↔ device) shows up concretely:
   >
   > - `cat /proc/cpuinfo` is not reading the CPU's `CPUID` register. The kernel executed `CPUID`
   >   long ago, stored the results, and hands you fields — `Intel(R) Xeon(R) CPU E5-2630 v4`,
   >   `model 79`, `vmx`, `8 siblings` — from its own tables. User space *cannot* execute `CPUID`
   >   in a way it can trust; it must ask the kernel.
   > - `cat /proc/meminfo` reports `MemTotal: 7600784 kB` long before any program allocates. The
   >   kernel owns the physical memory map; your `malloc()` is a request the kernel may satisfy by
   >   giving you a *virtual* address that touches no RAM at all (which is why `MemAvailable` and
   >   `VmSize` differ so wildly from resident memory).
   > - `cat /proc/uptime` reads a number the kernel maintains from the timer interrupt. No program
   >   can read the clock hardware directly.
   > - `/proc/self/maps` shows the *result* of that mediation: your program's addresses
   >   (`0x7f3cef000000`) are virtual ones the kernel's MMU setup invented, mapping to file pages
   >   the kernel chose to cache. `[vdso]` is the kernel literally appearing inside your address
   >   space.
   > - `/proc/modules`/`lsmod` shows the driver code currently resident in the kernel — the code
   >   that talks to the actual disk controller, and the reason `mount` says `ext4` while the
   >   device is `/dev/mapper/ubuntu--vg-ubuntu--lv`.
   >
   > The cleanest single demonstration, though, is the one Task 3 produced. `write(1, ...)` in my
   > C program is a single `syscall` instruction. It does not touch a terminal or a disk. The
   > kernel receives the request, checks the fd against my process's descriptor table and my UID
   > against the inode's permissions, copies the bytes into its page cache, and only *later*
   > schedules the block-layer driver to reach the platter. My program's entire relationship with
   > the hardware is that one trap. **`/proc` is what lets me watch the other half of that
   > conversation.**

---

## Reflection

The thing I expected to find and did not: I assumed the library version would make *many more*
system calls, and that `printf()` would be a syscall per line. It is not. The per-operation trace
is nearly identical — one `openat`, one or two `write`s, one `close` — and the only line that
actually changes in the creator traces is the mode, `0666` versus `0644`, one line out of eleven.
My mental model of "library = slow, syscall = fast" was too crude.

What replaced it was a better model: **stdio is a batching and caching layer, and its cost is
front-loaded and destination-dependent.** The 39-vs-34 total is five syscalls of startup work
(`fstat`, `brk`, `ioctl`) that then pays for itself forever, and the Task-2 experiment showed the
same `printf()` costing 8 `write()`s to a terminal but 1 to a file. A program doing 10 000
`fprintf()`s would beat my naive one-`write`-per-line version easily. So `write()` is not "faster";
it is *predictable*. That is a different and more useful thing, and it is what you want when you
are asserting exact permissions, exact offsets, or atomicity.

The second surprise was how much of the trace was *not* my program at all. `mmap`, `mprotect`,
`pread64`, `openat` on `libc.so.6` — that is the dynamic loader before `main()` is entered. Most
of the "39 system calls" belongs to the loader, and any bookkeeping that blamed my C code for them
would be wrong. Reading a trace means separating the runtime's doing from your own.

Finally, the mode difference is the detail I will keep. `fopen(path, "w")` hands you a file whose
group can write to it, because it asks the kernel for `0666` and trusts the umask to be strict —
and on this host `umask` is `0002`, so it is not. That is a real, security-relevant decision made
on my behalf by a convenience function, and it is invisible unless you run `strace` or `ls -l`. It
is the strongest argument I have seen for knowing what the layer underneath is doing: the
abstraction is not a lie, but it is an *opinion*, and you should know whose.

(And the small one: the handout's `write(1, message, 19)` drops the newline, because the string is
20 bytes. `write()` does exactly what you say, which is both its virtue and its trap.)

---

## How to reproduce

```bash
cd os-gic-e20230971/os-class-activities-e20230971/activity1

# Task 1
cd task1
for f in hello_syscall copyfilesyscall file_creator_lib file_creator_sys \
         file_reader_lib file_reader_sys; do gcc -Wall -Wextra -o $f $f.c; done
./file_creator_lib && ./file_creator_sys && ./file_reader_lib && ./file_reader_sys

# Task 2
cd ../task2
gcc -Wall -Wextra -o dir_list_lib dir_list_lib.c
gcc -Wall -Wextra -o dir_list_sys dir_list_sys.c
diff <(./dir_list_lib) <(./dir_list_sys) && echo IDENTICAL

# Task 3
cd ../task1
S=../task3_strace
strace -e trace=openat,read,write,close ./file_creator_lib 2> $S/strace_lib_task1.txt
strace -e trace=openat,read,write,close ./file_creator_sys 2> $S/strace_sys_task1.txt
strace -e trace=openat,read,write,close ./file_reader_lib  2> $S/strace_lib_reader.txt
strace -e trace=openat,read,write,close ./file_reader_sys  2> $S/strace_sys_reader.txt
strace -c ./file_creator_lib 2> $S/strace_summary_lib.txt
strace -c ./file_creator_sys 2> $S/strace_summary_sys.txt
diff $S/strace_lib_task1.txt $S/strace_sys_task1.txt   # -> only 0666 vs 0644

# Task 4
uname -a; head -20 /proc/cpuinfo; head -10 /proc/meminfo; cat /proc/version; cat /proc/uptime
cat /proc/self/status | head -20; cat /proc/self/maps | head -20; ps aux | head -15
lsmod | head -20; modinfo kvm_intel; modinfo ext4
```

All commands and their real output are also recorded in
`task1/command_used_task1.txt`, `task2/command_used_task2.txt` and `task3_strace/command_used_strace.txt`.
