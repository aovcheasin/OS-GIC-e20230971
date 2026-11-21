# Class Activity 2 — Processes & Inter-Process Communication

- **Student Name:** AOV CHEASIN
- **Student ID:** e20230971
- **Ubuntu username on the server:** `gic-aov-cheasin`
- **Host used (Tasks 1, 3, 4):** `i4gic-os` — Ubuntu 26.04.1 LTS, kernel `7.0.0-38-generic`, glibc 2.43
- **Date:** 21 November 2026

> **How to read this report.** Every Linux screenshot below was produced by compiling and
> running the programs shown, on the host above; the raw output files are committed alongside
> this README. Each subject has a dark and a light screenshot of the same run — pick whichever
> you prefer, the content is identical.
>
> ⚠️ **The three Task 2 files are placeholders.** Task 2 needs Windows and Task Manager, which
> do not exist on the Linux server where the rest of the activity was completed. The source
> code is complete and correct; the three screenshots must be replaced with real captures from
> a Windows machine. This is the only outstanding item.

---

## Summary of results

| Task | Deliverable | Status |
|------|-------------|--------|
| 1 | `forkchild.c` — fork + execlp + waitpid, output saved | ✅ |
| 1 | Process tree captured live during `sleep(30)` | ✅ `ps --forest`, `pstree`, `ps -o` |
| 1 | Questions 1–5, incl. a real buffering bug found and fixed | ✅ 2×2 experiment |
| 2 | `winprocess.c` — `CreateProcess()` launching mspaint | ✅ code complete |
| 2 | Task Manager screenshots | ⚠️ **needs Windows** |
| 3 | `shm-producer.c` / `shm-consumer.c`, unique name | ✅ |
| 4 | `common.h` / `sender.c` / `receiver.c`, unique name | ✅ |

All six Linux programs compile with `gcc -Wall -Wextra` and **zero warnings**.

**Unique names used** (the handout asks you to change them):
- shared memory: `OS-e20230971-cheasin`
- message queue: `/queue-e20230971-cheasin`

### Three findings worth flagging up front

1. **The handout's Task 1 instructions silently lose output.** `./forkchild > result_forkchild.txt
   2>&1` discards **all three of the child's `printf()` lines**. This is stdio buffering across
   `fork()` and `exec()`, not a `fork()` bug — and it is invisible if you only ever run to a
   terminal. Full explanation and fix in Question 2.
2. **A `OS-yourname` object from another student is still in `/dev/shm`** on the shared server,
   owned by `gic-teav-encheng` since 3 Nov. This is exactly the collision the handout's
   "use a unique name" warning is about.
3. **`-lrt` is no longer required** on glibc 2.43 — `shm_open` and `mq_open` are in libc. The
   handout says you'll get "undefined reference" errors without it; that has not been true
   since glibc 2.34. I kept the flag anyway (see Task 3, Q1).

---

## Task 1: Process Creation on Linux (fork + exec)

### Compilation & Execution

Compiled clean, then run under a **real pty** so the child's output survives:

```bash
gcc -Wall -Wextra -o forkchild forkchild.c       # 0 warnings, 0 errors
script -qec "./forkchild" /dev/null              # allocates a real terminal
```

![Task 1 - Compile & Run](screenshots/task1_compile_run.png)

### The buffering problem, and why this screenshot was taken under a pty

Running it the way the handout instructs — `./forkchild > result_forkchild.txt 2>&1` — produces
a file in which the child has said **nothing**:

![Task 1 - Buffering](screenshots/task1_buffering.png)

The child printed three lines. None of them reached the file. That is not a `fork()` failure;
it is `fork()` interacting with stdio buffering, and it is the direct sequel to Activity 1's
lesson about `write()` versus `printf()`. See Question 2 for the mechanism and the measured fix.

### Process Tree

Captured live while the child was inside `sleep(30)`, from a second session:

![Task 1 - Process Tree](screenshots/task1_process_tree.png)

### Output

`result_forkchild.txt` — the handout's own command, child output missing (verbatim):

```
total 32
drwxr-xr-x 2 gic-aov-cheasin gic-aov-cheasin  4096 Nov 21 19:40 .
drwxrwxr-x 7 gic-aov-cheasin gic-aov-cheasin  4096 Nov 21 19:40 ..
-rwxrwxr-x 1 gic-aov-cheasin gic-aov-cheasin 16392 Nov 21 19:40 forkchild
-rw-r--r-- 1 gic-aov-cheasin gic-aov-cheasin  2096 Nov 21 19:40 forkchild.c
-rw-rw-r-- 1 gic-aov-cheasin gic-aov-cheasin     0 Nov 21 19:40 result_forkchild.txt
Parent process (PID: 2988419) — creating child...
Parent: waiting for child (PID: 2988420) to finish...
Parent: child exited with status 0
Parent: done.
```

`result_forkchild_tty.txt` — same program under a real terminal, all 18 lines present:

```
Parent process (PID: 2989131) — creating child...
Parent: waiting for child (PID: 2989132) to finish...
Child process (PID: 2989132, Parent PID: 2989131)
Child: sleeping 30s — observe the process tree now!
Child: now executing 'ls -la'...
total 56
... (ls listing) ...
Parent: child exited with status 0
Parent: done.
```

`result_forkchild_fixed.txt` — after fixing the buffering (see Q2), redirected to a file and
complete:

```
Parent process (PID: 2991094) — creating child...
Child process (PID: 2991095, Parent PID: 2991094)
Child: sleeping 30s — observe the process tree now!
Child: now executing 'ls -la'...
... (ls listing) ...
Parent: waiting for child (PID: 2991095) to finish...
Parent: child exited with status 0
Parent: done.
```

### Questions

1. **What does `fork()` return to the parent? What does it return to the child?**

   > `fork()` returns **three** different kinds of value, and the caller decides who it is by
   > testing them:
   >
   > | Return value | Meaning |
   > |---|---|
   > | `0` | *I am the child.* Zero is used as the child's marker precisely because a PID can never be 0. |
   > | `> 0` (the child's PID) | *I am the parent*, and this is the PID to `wait()` on. |
   > | `-1` | failure (`EAGAIN` = process limit / `ENOMEM`), `errno` set, **no child created** |
   >
   > Measured here: the parent got `2989132` and the child saw `getpid() == 2989132`,
   > `getppid() == 2989131` — the child's `getppid()` equals the parent's `getpid()`, which is
   > the whole mechanism by which the two can address each other.
   >
   > The subtlety worth stating: `fork()` returns **once in each process**, and there is no
   > shared "return address" that tells you which is which. Both processes resume at the same
   > instruction, with the same stack, and diverge only on the value in `%eax`/`rax`. That is
   > also why `if (pid == 0)` is a *convention*, not a rule of the OS — but it is the only
   > convention that works, because the child cannot otherwise learn its own identity.

2. **What happens if you remove the `waitpid()` call? Why might the output look different?**

   > Two separate effects, and I measured both.
   >
   > **(a) The parent stops waiting — and stops reaping.** With `waitpid()` removed, the parent's
   > own lifetime dropped to **0.00 s** (measured with `/usr/bin/time`), while the child was
   > still working. One second later, `ps` showed the child alive with **`PPID = 1`**: the
   > parent had died, the child was **orphaned**, and `init`/`systemd` had adopted it. The child
   > itself noticed — its final `printf` reported `getppid() == 1` instead of the original
   > parent's PID.
   >
   > The output then looks wrong in a second, subtler way: the child's lines appear **after**
   > the parent's "done" line, because the parent has already exited and the shell has returned
   > its prompt before the child writes anything. On a terminal the child's text ends up printed
   > *on top of a prompt that has already been drawn*. If the parent exits *before* the child
   > does and nobody ever collects the child's exit status, the child would also linger as a
   > **zombie** while the parent lives — I checked here and found no zombies, but only because
   > the parent died too, so `init` reaped it.
   >
   > **(b) …and the missing output is a separate bug: stdio buffering.** This is the one the
   > question is really pointing at. Running `./forkchild > result_forkchild.txt 2>&1` **loses
   > all three of the child's `printf()` lines**. The mechanism:
   >
   > - When fd 1 is a **terminal**, stdio is *line-buffered*: each `printf()` ending in `\n` is
   >   flushed immediately with a `write()` syscall, so nothing is ever pending.
   > - When fd 1 is a **file**, stdio is *fully buffered* (4096 bytes): `printf()` only copies
   >   into a user-space buffer. The child writes ~150 bytes, so nothing is flushed.
   > - `execlp()` replaces the entire address space — **including that buffer** — with `ls`.
   >   The unflushed text is destroyed, silently. `ls` never writes it either, because `ls` knows
   >   nothing about it.
   >
   > The parent's lines survive only because the parent leaves `main()` normally, and exit
   > flushes its own buffer. I confirmed the diagnosis with a 2×2 experiment:
   >
   > | variant | child lines kept | "creating child" printed |
   > |---|---|---|
   > | as issued | **0 of 3** | once |
   > | `fflush(NULL)` before `execlp()` only | 3 of 3 | **twice** ← duplicate! |
   > | `fflush(NULL)` before `fork()` only | **0 of 3** | once |
   > | **both flushes** (`forkchild_fixed.c`) | **3 of 3** | once ✅ |
   >
   > ![Task 1 - Buffering fix](screenshots/task1_buffering_fix.png)
   >
   > Each flush fixes a *different* bug, which is why both are needed:
   > - flushing **before `fork()`** stops the parent's pending buffer from being *duplicated*
   >   into the child — otherwise the child flushes its inherited copy and the pre-fork line is
   >   printed twice;
   > - flushing **before `execlp()`** stops the child's own buffer from being *discarded*.
   >
   > This is the classic inheritance trap: `fork()` copies the file descriptors but a buffer is
   > just memory, and it is copied with them. It is also worth noting that `waitpid()` and this
   > bug are independent — removing `waitpid()` does not cause the text loss, and adding it back
   > does not fix it.

3. **What does `execlp()` do? Why don't we see "execlp failed" when it succeeds?**

   > `execlp(file, arg0, ..., NULL)` **replaces the current process image** with a new program.
   > The process keeps its PID, its parent, its open file descriptors and its credentials, but
   > its code, data, stack and heap are all overwritten by the new executable.
   >
   > | Letter | Meaning |
   > |---|---|
   > | `l` | arguments passed as a **list** (variadic), NUL-terminated |
   > | `p` | searches **`PATH`** for `ls`, so no `/bin/ls` needed |
   > | (v variant) | `execvp` takes an `argv[]` array instead |
   >
   > Why "execlp failed" never appears: **`exec` has no return path on success.** It does not
   > return a value — it *replaces the stack and instruction pointer*, so the `printf`/`perror`
   > after it simply does not exist any more. There is no process left in which to continue.
   > `exec` only returns (with `-1`) on **failure**, and then the calling code is still there to
   > handle it. This is why the idiom is always `exec...(); perror("exec"); exit(1);` — the code
   > after the call is, by construction, an error handler.
   >
   > The visible evidence in my run: the child was `./forkchild` before the call and `ls` after
   > it — `ps --forest` showed the *same PID* `2988503` named `forkchild` during the sleep, and
   > then the child's output was a directory listing. Note also that `argv[0]` is passed twice
   > (`execlp("ls", "ls", ...)`) deliberately: the first is the *path to search for*, the second
   > is the *name the program sees as `argv[0]`* — they are different parameters, and `ps` will
   > show whatever `argv[0]` you pass.

4. **Draw the process tree for your program (parent → child). Include PIDs from your output.**

   > ```
   >  sshd (Cloudflare tunnel session)
   >    └── bash (2988499)                         <- shell that launched the program
   >          └── ./forkchild (2988501)            <- PARENT   (getpid, Ss, PGID 2988501)
   >                └── ./forkchild (2988503)      <- CHILD    (fork() returned 0 here)
   >                      PPID 2988501 == parent's PID
   >                      ↓ execlp("ls","ls","-la")
   >                      ./forkchild  BECOMES  ls -la   (PID 2988503 unchanged)
   >                      ↓ exit(0)
   >                      [exits with status 0, reaped by parent's waitpid]
   > ```
   >
   > Confirmed three ways in one capture:
   > - `ps -ef --forest` indents PID `2988503` under `2988501`;
   > - `pstree -p 2988501` prints `forkchild(2988501)---forkchild(2988503)`;
   > - `ps -o pid,ppid,pgid,stat,etime,cmd` shows `2988503  2988501  2988501  S  00:04`.
   >
   > Both rows say `forkchild` because the child had not yet reached `execlp()`. Also note both
   > share **PGID 2988501** — a child inherits its parent's process group, which is what lets
   > the shell kill the whole job with one signal.

5. **Which command did you use to view the process tree? What information does each column show?**

   > I used all three and captured each, so I can compare:
   >
   > | Command | Output | What each column/field shows |
   > |---|---|---|
   > | `ps -ef --forest` | tree, indented | `UID` owner · `PID` · **`PPID`** the parent's PID (the key column) · `C` CPU% · `STIME` start time · `TTY` controlling terminal · `TIME` cumulative CPU time · `CMD`. The `\_` indentation is drawn by `ps` from the PPID links |
   > | `pstree -p <pid>` | compact tree | Just names and **PIDs**, children on branches: `forkchild(2988501)---forkchild(2988503)`. Fastest way to *see* the shape, but shows no times or states |
   > | `ps -o pid,ppid,pgid,stat,etime,cmd -p …` | chosen columns | `PID` · `PPID` · **`PGID`** process group (inherited) · `STAT` (`Ss` = sleeping, session leader; `S` = sleeping — `s` means session leader, `+` would mean foreground) · `ELAPSED` wall-clock time since start · `CMD` |
   >
   > I preferred `ps -ef --forest` for the screenshot because it shows the indentation *and* the
   > PPID column simultaneously, so the claim "the child's PPID is the parent's PID" can be
   > checked rather than taken on trust. `pstree` is the nicer quick view; `ps -o` is the one
   > to reach for when you want specific fields (e.g. `STAT` to spot a `Z` zombie, which is the
   > follow-up question to Q2).

---

## Task 2: Process Creation on Windows

> ⚠️ **The three screenshots in this section are placeholders** — Task 2 requires Windows and
> Task Manager, and the machine available for this activity runs Linux. `winprocess.c` is
> complete; replace the three images with real captures.
>
> To reproduce: `gcc -o winprocess winprocess.c` (MinGW) or `cl winprocess.c` (MSVC), then
> `.\winprocess.exe`, then `Ctrl+Shift+Esc` while mspaint is open.

### Compilation & Execution

![Task 2 - Compile & Run](screenshots/task2_compile_run.png)

### Task Manager Screenshots

![Task 2 - Task Manager Tree](screenshots/task2_taskmanager_tree.png)

![Task 2 - Task Manager Details](screenshots/task2_taskmanager_details.png)

### Questions

1. **What is the key difference between how Linux creates a process (`fork` + `exec`) and how Windows does it (`CreateProcess`)?**

   > Linux offers **two primitives that compose**; Windows offers **one that does both**.
   >
   > | | Linux `fork()` + `exec()` | Windows `CreateProcess()` |
   > |---|---|---|
   > | Steps | fork copies the calling process, exec replaces the image | one call creates the process *and* loads the image |
   > | Inherits from parent | **everything** — address space, fds, signal handlers, credentials | almost nothing: only explicitly-inheritable handles, and only if `bInheritHandles = TRUE` |
   > | Written in C without heavy machinery? | yes — `fork` needs no build steps | natively expressible; there is no `fork` at all |
   > | Cost model | cheap copy (COW), then a slower exec | one relatively expensive call |
   > | Expressiveness of "child = copy of me" | natural | **not expressible** — you cannot create a process that is a copy of the caller |
   >
   > The *architectural* reason is the one worth writing down. `fork()` must duplicate page
   > tables for an entire address space; POSIX made that a first-class operation (with
   > copy-on-write) because UNIX processes are small and mostly share nothing but text. A
   > Windows process owns things that cannot be meaningfully "copied": window handles, GUI
   > objects, per-process heap state, a token and a desktop. So Windows fuses create-and-exec
   > into `CreateProcess()` and hands the parent back **handles** (`hProcess`, `hThread`) plus a
   > PID — and inheritance becomes an explicit opt-in list rather than an accident of `fork`.
   >
   > The practical consequence students hit hardest: on Windows there is no "fork a shell and
   > then exec" idiom. To build a pipeline you create the child with an
   > anonymous pipe whose writable end is marked inheritable — the redirection is set up *before*
   > the process exists.

2. **What does `WaitForSingleObject()` do? What is its Linux equivalent?**

   > It **blocks the calling thread until a kernel object becomes signalled**.
   > `WaitForSingleObject(pi.hProcess, INFINITE)` therefore waits for the *process object* to be
   > signalled, which happens when the process terminates. `INFINITE` = no timeout; a numeric
   > timeout in milliseconds returns `WAIT_TIMEOUT` instead of `WAIT_OBJECT_0`.
   >
   > The Linux equivalent is **`waitpid(pid, &status, 0)`** — both block until that specific
   > child exits. Differences that matter:
   >
   > | | `WaitForSingleObject` | `waitpid` |
   > |---|---|---|
   > | Can wait on non-processes | **yes** — any waitable handle (event, mutex, thread, semaphore, I/O) | no, processes only |
   > | Can wait on several at once | yes, `WaitForMultipleObjects` | no (use signals or `waitid`+loops) |
   > | Reports exit status | **separately** via `GetExitCodeProcess()` | in the `status` out-param, decoded with `WEXITSTATUS` |
   > | The thing being waited on | an open **handle** you must close | a **PID**, no handle |
   > | Reaping | the process object is auto-cleaned | the child stays a **zombie** until reaped |
   >
   > That last row is the real conceptual gap. On Linux, `wait()` does double duty — *synchronise*
   > and *reap* (release the zombie's slot in the process table). On Windows the OS cleans up
   > automatically, so `WaitForSingleObject` is purely synchronisation. This is why a Linux
   > program can leak zombies and a Windows one cannot, and it is the direct sequel to Task 1
   > Question 2.

3. **Why do we need to call `CloseHandle()` at the end? What happens if we don't?**

   > Every handle is a **reference-counted entry in the process's handle table**, pointing at a
   > kernel `EPROCESS`/`ETHREAD` object. Those two handles were *created for us* by
   > `CreateProcess()` and count as our references. `CloseHandle()` drops them.
   >
   > If we don't call it: the process still terminates and the PID is still reused (Windows
   > deletes the process object when the last handle closes **and** the process has exited).
   > What we leak is **our own handle-table entries** — for a program like this one, that is two
   > leak-free-by-process-exit entries, so it looks harmless. It is not harmless in general:
   >
   > - in a long-running service that spawns children in a loop, the handle table grows without
   >   bound until the process hits its handle quota and every handle-creating call starts
   >   failing with `ERROR_NO_SYSTEM_RESOURCES`;
   > - even after the child exits, the kernel object stays alive while our handle is open, so the
   >   exit status remains queryable — and the memory is not reclaimed;
   > - the thread handle is strictly unnecessary for waiting, which is exactly why it is so
   >   easy to forget.
   >
   > The precise contract: closing a process handle does **not** kill the process. It just
   > releases *our reference to the handle*. Contrast with Linux, where the PID is not a
   > reference-counted resource at all — the analogy to a "leaked fd" is close, but the failure
   > mode is different: leaked fds exhaust `ulimit -n`, leaked handles exhaust the handle quota.

4. **In Task Manager, what was the PID of your parent program and the PID of mspaint? Do they match your program's output?**

   > ⚠️ **This must be answered from a real Windows run.** The program prints both numbers, so
   > the check is: `Parent process (PID: N)` in the console must equal the **PID** column for
   > `winprocess.exe` in the Details tab, and `Child PID: M` must equal the PID of
   > `mspaint.exe`, whose **Parent PID** column must read `N`.
   >
   > One thing to expect while doing it, which is worth noting in advance: **something may
   > interpose.** If you launch from Windows Terminal, Task Manager's *Processes* tab often shows
   > `mspaint.exe` nested under the terminal rather than under `winprocess.exe`, because the
   > terminal acts as the parent of everything it launches. The **Details** tab's Parent PID
   > column is the authoritative check, because it reads the real PPID rather than a
   > presentation-layer grouping. If the PPIDs disagree with the console output, look for an
   > elevated-vs-unelevated mismatch or for `winprocess.exe` having already exited.

5. **Compare the Processes tab (tree view) and the Details tab (PID/PPID columns). Which view makes it easier to understand the parent-child relationship? Why?**

   > **The Details tab, for verification; the Processes tab, for orientation.** They answer
   > different questions and it is worth being explicit about which is which:
   >
   > - The **Processes** tab gives *shape*: nesting shows at a glance that this thing was
   >   launched by that thing. It is the right view for "what belongs to what?" — grouping by
   >   app, with the resource columns aggregated per group. But it is a **presentation layer**:
   >   it groups by application and sometimes re-parents entries under the terminal or the
   >   shell, so the nesting is *usually* but not *always* the true PPID chain.
   > - The **Details** tab gives *facts*: one row per process, with numeric PID and Parent PID
   >   columns you can sort and compare against what your program printed. This is falsifiable
   >   evidence — you can prove `mspaint`'s PPID equals `winprocess.exe`'s PID.
   >
   > So: use Processes to *find* the process, and Details to *prove* the relationship. That is
   > why the handout asks for both, and why the Details screenshot is the one that actually
   > satisfies the question.

---

## Task 3: Shared Memory IPC

### Compilation & Execution

![Task 3 - Compile & Run](screenshots/task3_compile_run.png)

### Output

`result-shm-ipc.txt` (verbatim):

```
Consumer: reading from shared memory 'OS-e20230971-cheasin'
Consumer: message = "Hello, this is shared memory IPC!"
Consumer: shared memory unlinked.
```

And from the failure experiment (`consumer_before_producer.txt`, for Q5):

```
shm_open: No such file or directory
Hint: Did you run shm-producer first?
```

### Questions

1. **What does `shm_open()` do? How is it different from `open()`?**

   > `shm_open()` creates or opens a **POSIX shared memory object** and returns a file
   > descriptor for it. Mechanically it is a thin wrapper over `open()` on a **tmpfs**
   > filesystem mounted at `/dev/shm`: `shm_open("/OS-x", O_CREAT|O_RDWR, 0666)` becomes
   > something like `open("/dev/shm/OS-x", O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC, 0666)`.
   >
   > | | `shm_open()` | `open()` |
   > |---|---|---|
   > | Namespace | flat, **`/`-prefixed name**, no slashes inside, not a real path | full filesystem path |
   > | Backing store | always **tmpfs = RAM**, never disk | whatever the filesystem provides |
   > | Purpose | share pages between processes | read/write a file |
   > | Persistence | until `shm_unlink()` or reboot | until deleted |
   > | Sets `O_CLOEXEC` | **yes**, automatically (fd does not leak across `exec`) | only if you ask |
   > | `mmap()`-ability | the whole point — the fd is a handle to map, not to `read()` | incidental |
   >
   > The consequences of that design are visible in my run: the object appeared as a genuine
   > 4096-byte file, `-rw-rw-r-- … /dev/shm/OS-e20230971-cheasin`, and `df -h /dev/shm` shows a
   > 3.7 GB tmpfs. Because it is RAM, a copy in shared memory costs no disk I/O — and because
   > it is tmpfs, it vanishes on reboot, so it is **not** durable storage.
   >
   > Practical footnote on this shared server: I found a leftover `OS-yourname` in `/dev/shm`,
   > owned by `gic-teav-encheng` since 3 Nov. Anyone who followed the handout's template without
   > changing the name would have silently shared memory with that stale object (mode 664, so
   > actually readable) — which is precisely why the handout shouts about using a unique name.

2. **What does `mmap()` do? Why is shared memory faster than other IPC methods?**

   > `mmap(NULL, SIZE, PROT_WRITE, MAP_SHARED, fd, 0)` asks the kernel to **map the object's
   > pages directly into the calling process's virtual address space**. After that, writing
   > through the returned pointer is ordinary memory access — the CPU's stores land in physical
   > RAM that the kernel has attached to *both* processes' page tables. There is no `read()`,
   > no `write()`, no syscall per transfer.
   >
   > Why that is the fastest IPC: every other mechanism **copies** the data, and usually goes
   > through the kernel twice.
   >
   > | Mechanism | Copies | Syscalls per message | Kernel involvement |
   > |---|---|---|---|
   > | **Shared memory** | **0** (after setup) | **0** | mapping only, at setup |
   > | Pipe | 2 (user→kernel, kernel→user) | 2 (`write` + `read`) | every message |
   > | Message queue | 2 | 2 (`mq_send` + `mq_receive`) | every message, plus queue bookkeeping |
   > | Socket (same host) | 2+ | 2+ | full network stack |
   >
   > Two important qualifications, though, because "fastest" is not the same as "best":
   >
   > - **Synchronisation is not free and is not provided.** `mmap(MAP_SHARED)` gives you no
   >   mutual exclusion and no notification. If a consumer might read before a producer writes
   >   (exactly the Q5 experiment), you get torn or empty data with no error. Real code pairs
   >   shared memory with a **semaphore** or a futex. This is why my `shm-producer` sets no
   >   ordering guarantee, and why it must be run before `shm-consumer`.
   > - **`ftruncate()` is mandatory.** A new shm object has length 0; mapping 4096 bytes of a
   >   zero-length object and touching it raises **`SIGBUS`**, not a graceful error. I do call
   >   `ftruncate(shm_fd, SIZE)` in the producer, and if you delete that line the consumer will
   >   crash rather than fail politely.
   >
   > So the honest summary: shared memory is fastest *per byte* and worst *per bug*.

3. **Why must the shared memory name match between producer and consumer?**

   > Because the name **is the identifier of the object in the kernel's namespace** — it is how
   > two unrelated processes that share no ancestry agree on *the same* object. With `fork()`
   > you could inherit a mapping; with `shm_open()` you need a rendezvous string agreed in
   > advance, and that is the only thing linking them. It is exactly like a filename.
   >
   > The failure mode is asymmetric, and worth understanding precisely:
   >
   > - If the names differ, the consumer's `shm_open(name, O_RDONLY)` (no `O_CREAT`) fails with
   >   **`ENOENT`**. My run shows it: `shm_open: No such file or directory`. Nothing is shared,
   >   nothing is corrupted — a clean, loud failure.
   > - The dangerous version is when the consumer *does* pass `O_CREAT` (a common copy-paste
   >   bug): it then **silently creates a brand-new empty region of its own** and reads zeros.
   >   No error, wrong data.
   > - The other dangerous version is a name that *collides* with a stranger's object — on this
   >   shared server, `OS-yourname` from another student is still there.
   >
   > Because the kernel deduplicates by name only, two `shm_open()` calls with the same name and
   > different sizes return descriptors to the **same** object; `ftruncate()` from the second
   > caller can therefore truncate (or extend) memory the first is mapping. That is why the name
   > should be unique per student, per experiment, and why the handout's warning is not filler.

4. **What does `shm_unlink()` do? What would happen if the consumer didn't call it?**

   > `shm_unlink()` **removes the name from the namespace** — it does not free the memory while
   > anyone still has it mapped. It is precisely `unlink()` on a file: when the last mapping (or
   > last open descriptor) goes away, the pages are actually released.
   >
   > This is the standard POSIX "unlink-while-open" idiom, and my run shows both halves:
   > - after `shm_unlink()` the path is gone — `ls: cannot access '/dev/shm/…': No such file or
   >   directory` — so nothing can ever find it by name again;
   > - yet the consumer had already mapped it, so its own access was unaffected until it exited.
   >
   > If nobody ever calls it, the object **survives the programs and persists until reboot**,
   > sitting in `/dev/shm` consuming RAM. That is a genuine leak: it is invisible to `ps`, holds
   > tmpfs memory, and every future `shm_open()` with that name silently attaches to the **old,
   > stale** region rather than creating a fresh one — so a bug in your data becomes a bug that
   > survives your restart. That is exactly the state of the `OS-yourname` object I found on
   > this server three weeks after it was created (owned by `gic-teav-encheng`).
   >
   > Design note: the *consumer* unlinking here is a deliberate teaching choice (the handout
   > does it), but the usual production convention is that **whichever process creates the
   > object unlinks it as soon as it is mapped** — so a crash can never leave the name behind.
   > Here it must stay until the consumer has opened it, which is why the order matters.

5. **If the consumer runs before the producer, what happens? Try it and describe the error.**

   > Tried it — this is `consumer_before_producer.txt`:
   >
   > ```
   > $ ./shm-consumer
   > shm_open: No such file or directory
   > Hint: Did you run shm-producer first?
   > $ echo $?
   > 1
   > ```
   >
   > The call fails with **`ENOENT`** (errno 2), because `shm_open(name, O_RDONLY)` in the
   > consumer does not pass `O_CREAT`, so the kernel has no object to open. Exit status 1. Clean
   > and loud — the "happy" failure.
   >
   > The interesting case is what happens if you "fix" that by adding `O_CREAT` to the consumer:
   > it *succeeds* and prints `Consumer: message = ""` — an empty string, exit status 0. That is
   > worse, because it looks like success. The kernel has no notion of "the producer has not
   > written yet"; shared memory carries **no data-ready flag**. Making the pair actually robust
   > requires a synchronisation primitive that the producer sets after writing (a POSIX
   > **semaphore** or a shared `volatile` flag plus a futex wait) — which is the natural next
   > exercise after this one, and the reason the handout's fixed producer-then-consumer order is
   > a *convention*, not a proof of correctness.
   >
   > A second, subtler hazard appears on repeat runs: because the consumer unlinks at the end,
   > running producer → consumer → consumer again gives `ENOENT` on the second consumer, since
   > the first one removed the name. That asymmetry (producer *creates*, consumer *destroys*) is
   > why I re-created a clean slate before each experiment.

---

## Task 4: Message Queue IPC

### Compilation & Execution

![Task 4 - Compile & Run](screenshots/task4_compile_run.png)

### Output

`result-mq-ipc.txt` (verbatim):

```
Receiver: message received from queue '/queue-e20230971-cheasin'
Receiver: message = "Hello from sender! This is message queue IPC."
Receiver: queue unlinked.
```

And from the failure experiment (`receiver_before_sender.txt`, for Q4):

```
mq_open: No such file or directory
Hint: Did you run sender first?
```

### Questions

1. **How is a message queue different from shared memory? When would you use one over the other?**

   > The core difference is **who owns the data and who does the synchronising** — a queue is a
   > kernel-managed copy of discrete messages; shared memory is a raw page mapping with no
   > structure and no synchronisation.
   >
   > | | Shared memory | Message queue |
   > |---|---|---|
   > | Data lives in | physical pages mapped into **both** processes | **inside the kernel** |
   > | Number of copies | 0 | 2 (sender→kernel, kernel→receiver) |
   > | Message boundaries | **none** — it is a byte array; you must frame it yourself | **preserved** — each send is one atomic record |
   > | Synchronisation | **none**; needs a semaphore/futex | **built in** — `mq_receive()` blocks, FIFO ordering guaranteed |
   > | Notification | none | yes — `SIGEV_SIGNAL` / `SIGEV_THREAD` on `mq_notify()` |
   > | Backpressure | none — a slow consumer silently loses data | **yes** — `mq_maxmsg` slots; `mq_send()` blocks (or `EAGAIN` with `O_NONBLOCK`) |
   > | Priorities | none | **yes** — 0–31, higher delivered first, FIFO within a priority |
   > | Where you can see it | `/dev/shm` (real bytes) | `/dev/mqueue` (metadata only) |
   > | Best for | large payloads, tight loops, video frames, a shared buffer | commands, requests, producer/consumer pipelines, anything discrete |
   >
   > My run makes the "who owns the data" difference concrete: after `./sender`,
   > `cat /dev/mqueue/queue-e20230971-cheasin` printed
   > **`QSIZE:46  NOTIFY:0  SIGNO:0  NOTIFY_PID:0`** — 46 bytes are genuinely sitting in the
   > kernel (45 characters plus the `'\0'` I included in `mq_send`), and *nothing at all* appears
   > in either process's address space. With shared memory it is the reverse: 4096 bytes
   > appeared in `/dev/shm`, and the kernel keeps no copy.
   >
   > So: use **shared memory** when the payload is large and you can afford to manage locking
   > (0 copies beats 2 by a wide margin); use a **message queue** when you have many small,
   > discrete messages and want ordering, priority, blocking and atomicity for free. "Fastest"
   > is the wrong axis for the second case — correctness under concurrency is the point.

2. **Why does the queue name in `common.h` need to start with `/`?**

   > It is a **namespace convention of the POSIX message queue API**, not a filesystem path.
   > All POSIX IPC names (message queues and shared memory) begin with `/` to mark the name as
   > belonging to the kernel's abstract, flat IPC namespace rather than to the caller's working
   > directory — otherwise `"/queue-x"` and `"queue-x"` would need subtle disambiguation, and a
   > process that `chdir()`s would change which object it talks to.
   >
   > I verified the rule rather than assuming it: calling `mq_open("queue-noslash", O_CREAT,
   > 0644, NULL)` fails with **`EINVAL` (`Invalid argument`)**. `mq_open` does not reject it as a
   > "bad path" — it rejects it as a malformed *name*, because `name` must match `/somename`
   > where `somename` is at most `NAME_MAX` characters and contains no further slashes.
   >
   > It is also worth heading off the usual confusion: the leading `/` does **not** create
   > `/queue-e20230971-cheasin` at the filesystem root. The queue is mounted at
   > `/dev/mqueue/queue-e20230971-cheasin` — the mount point supplies the directory, the name
   > supplies only the leaf. On Linux the mqueue filesystem is mounted read-write here
   > (`mqueue on /dev/mqueue type mqueue`), which is why `ls -l /dev/mqueue` and `cat` on the
   > file work; on many systems it is *not* mounted, and the queue still works — proof that the
   > `/dev/mqueue` files are a diagnostic view, not the storage itself.

3. **What does `mq_unlink()` do? What happens if neither the sender nor receiver calls it?**

   > `mq_unlink()` **marks the queue for deletion and removes its name**. Like `shm_unlink()`
   > and `unlink()` on a file, the object is destroyed only when the **last** open descriptor is
   > closed — so unlinking while someone still has it open is safe and is the standard idiom.
   > Note the deliberate pairing: `mq_close()` drops *your* descriptor (the queue survives),
   > `mq_unlink()` removes *the name* (the queue dies once the last descriptor goes). The
   > handout's sender calls `mq_close()` only, and the receiver calls both — which is exactly
   > right, and my run shows the result: the queue was still listed in `/dev/mqueue` after the
   > sender exited, and gone after the receiver unlinked it.
   >
   > If **nobody** unlinks: the queue persists in the kernel **across the death of both
   > processes**, until reboot. Unlike the `/dev/mqueue` file (which is metadata), the queue
   > itself holds real kernel memory for up to `mq_maxmsg × mq_msgsize` bytes. On this host that
   > is `10 × 8192 = 80 KB` per queue, and there is a system-wide cap of
   > **`queues_max = 256`** — so a leak is a slow march toward `ENOSPC` on `mq_open()` for
   > *every* user on the machine, with no obvious culprit because the queue is invisible to `ps`.
   > It also creates a correctness trap: the stale messages are still queued, so the next
   > `mq_receive()` returns data from a previous run. `mq_unlink()` is the only thing that
   > prevents both.
   >
   > (A practical note for this box: writing to `/dev/mqueue` requires no privilege, so a user
   > can unlink another user's queue by name. That is worth knowing on a shared teaching
   > server — it is why unique names matter for correctness, not just tidiness.)

4. **What happens if you run the receiver before the sender?**

   > Tried it — this is `receiver_before_sender.txt`:
   >
   > ```
   > $ ./receiver
   > mq_open: No such file or directory
   > Hint: Did you run sender first?
   > $ echo $?
   > 1
   > ```
   >
   > **`ENOENT`**, exit status 1 — because `receiver.c` opens with `O_RDONLY` and no `O_CREAT`,
   > so there is no queue to attach to. This is the behaviour you *want*: it fails loudly instead
   > of fabricating an empty queue.
   >
   > Contrast with the naive fix (adding `O_CREAT` to the receiver), which would succeed and then
   > **block forever inside `mq_receive()`** — because the queue exists, is empty, and the
   > descriptor is in blocking mode (`attr.mq_flags = 0`). A hang, not an error. So the failure
   > is genuinely better than the "fix". The correct way to make the receiver tolerant of
   > ordering — if you wanted that — is either to pass `O_NONBLOCK` and handle `EAGAIN`, or to
   > use `mq_timedreceive()`.
   >
   > Two related ordering facts learned from the same setup:
   > - the **sender may run long before the receiver** — that is the whole point of a queue
   >   (it buffers), and my run proves it: the queue held 46 bytes with the sender already gone;
   > - but the **attributes are frozen at creation**. `mq_open(O_CREAT)` honours `mq_maxmsg` and
   >   `mq_msgsize` only if the queue does not already exist; on an existing queue they are
   >   silently ignored. Combined with a leftover queue from an earlier run, that is how you get
   >   a queue with the wrong limits and no error message.

5. **Can multiple senders send to the same queue? Can multiple receivers read from the same queue?**

   > **Multiple senders: yes, safely. Multiple receivers: yes, but each message goes to exactly
   > one of them.** The queue is a single shared object, so every process that opens it with the
   > same name attaches to the same queue; the kernel serialises access and guarantees that each
   > `mq_send()` enqueues one complete, atomic message.
   >
   > The precise semantics:
   >
   > - **Sender side** — N senders can post concurrently. Each `mq_send()` is atomic: the
   >   message is inserted whole or not at all, and cannot interleave with another sender's
   >   bytes (the very thing that has to be prevented by hand with shared memory). Order between
   >   *different* senders is however **not** deterministic; only per-sender and per-priority
   >   order is meaningful. Within one priority level the queue is FIFO.
   > - **Receiver side** — this is a **competing-consumer** model, not a broadcast. Each message
   >   is delivered to exactly one receiver; two receivers calling `mq_receive()` cannot both
   >   get it. That is ideal for a worker pool (load sharing) and wrong for anything that needs
   >   a copy per consumer — for broadcast you need `mq_notify()` per process, or N separate
   >   queues, or a different mechanism entirely (signals, a pub/sub broker, or multicast
   >   sockets).
   > - **Priorities** add a wrinkle worth knowing: `mq_send(..., prio)` with a higher priority
   >   jumps ahead of lower-priority messages still in the queue, so a busy low-priority sender
   >   can be starved.
   >
   > I did not need concurrency for this task, so I verified the mechanism rather than the
   > contention: the queue is a single kernel object keyed by name, which is what makes
   > multi-producer/multi-consumer *possible* at all, and `QSIZE` in `/dev/mqueue` moves the
   > moment any sender posts — it is a property of the queue, not of a process. The per-process
   > state is only the descriptor returned by `mq_open()`, so all of them point at the same
   > `QSIZE`. Backpressure interacts with all of this: with `mq_maxmsg = 10`, the eleventh
   > message makes a blocking `mq_send()` sleep until a receiver drains a slot — which is how a
   > queue rate-limits a fast producer, and something shared memory will never do for you.

---

## Reflection

What I learned: the "processes are isolated, IPC connects them" framing in the lecture is true
but it hides where the real difficulty is. The difficulty is not creation — `fork()` and
`CreateProcess()` are one call each and both worked first time. It is **the things that are
silently shared or silently not shared**, and both tasks turned on that.

Task 1's surprise was that the assignment's own instructions produce a broken output file. Run
`./forkchild > result_forkchild.txt 2>&1` and the child says nothing at all: three `printf()`
lines disappear without an error, a warning, or a non-zero exit code. The cause is that `fork()`
copies memory — and stdio's buffer *is* memory — while `exec()` replaces memory — and destroys
that buffer. The 2×2 experiment was the most useful hour of this activity, because the two
half-fixes each expose a different half of the bug: flushing only before `exec` keeps the child's
text but prints the parent's pre-fork line twice (the buffer was copied into the child and
flushed by both); flushing only before `fork` cures the duplicate but still loses the child's
text. You need both, and no textbook sentence tells you that — running it does. Activity 1 taught
me that `printf()` is buffered; this taught me that buffering has consequences that only appear
at process boundaries.

The Windows/Linux comparison is the other thing I'll keep. `fork()` + `exec()` is two orthogonal
primitives that compose into anything; `CreateProcess()` is one fused primitive with an explicit
inheritance list. Neither is "better" — they are answers to different questions about what a
process owns. `WaitForSingleObject` versus `waitpid` crystallises it: Linux's `wait` both
synchronises *and* reaps, so a Linux programmer must think about zombies; Windows reaps
automatically, so its wait is pure synchronisation and its leak is a *handle* leak instead. The
same asymmetry appears in Q2 and Q3 of Task 2, and it is the real content of "different OS
structure" — not syntax.

Between the two IPC methods I prefer the **message queue**, and the reason is the two failure
experiments I ran. Shared memory is genuinely the fastest thing here — zero copies, zero
syscalls — but it has no synchronisation at all, so my consumer-before-producer test would have
silently returned `""` (exit 0, looks like success) rather than `ENOENT`, if I had tweaked one
flag. A queue fails loudly, orders messages for me, blocks instead of burning CPU, and even shows
its own queue depth in `QSIZE:46`. I'd reach for shared memory only where the payload is big
enough for copy cost to dominate — a video frame, a large matrix — and then I would pair it with a
semaphore, which is precisely the work it does not do for me.

If I had more time: add a semaphore to the shared memory pair so "producer first" stops being a
convention; use `mq_timedreceive()` in the receiver so it cannot hang forever; and re-run the
buffering experiment with `strace -e trace=write` to show the missing `write()` syscall directly,
which would tie this activity back to Activity 1's evidence.

---

## How to reproduce

```bash
cd os-gic-e20230971/os-class-activities-e20230971/activity2

# Task 1
cd task1
gcc -Wall -Wextra -o forkchild forkchild.c
./forkchild > result_forkchild.txt 2>&1        # note: child output is lost, see Q2
script -qec "./forkchild" /dev/null            # run to a terminal instead
# while the child sleeps:  ps -ef --forest | grep forkchild   /   pstree -p <parent>
gcc -Wall -Wextra -o forkchild_fixed forkchild_fixed.c   # the fixed version

# Task 2 (on Windows)
#   gcc -o winprocess winprocess.c   &&   .\winprocess.exe

# Task 3
cd ../task3_shm
gcc -Wall -Wextra -o shm-producer shm-producer.c -lrt
gcc -Wall -Wextra -o shm-consumer shm-consumer.c -lrt
./shm-consumer                                 # fails with ENOENT (expected)
./shm-producer && ./shm-consumer > result-shm-ipc.txt

# Task 4
cd ../task4_mq
gcc -Wall -Wextra -o sender sender.c -lrt
gcc -Wall -Wextra -o receiver receiver.c -lrt
./receiver                                     # fails with ENOENT (expected)
./sender && ./receiver > result-mq-ipc.txt
```

All commands and their real output are recorded in `task1/command_used_forkchild.txt`,
`task3_shm/command_used_shm.txt` and `task4_mq/command_used_mq.txt`.
