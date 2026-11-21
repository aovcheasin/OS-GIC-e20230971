# Class Activity 3 — Socket Communication & Multithreading

- **Student Name:** AOV CHEASIN
- **Student ID:** e20230971
- **Ubuntu username on the server:** `gic-aov-cheasin`
- **Host used:** `i4gic-os` — Ubuntu 26.04.1 LTS, kernel `7.0.0-38-generic`, 8 vCPUs, gcc, OpenJDK **25.0.5.1**, htop **3.4.1**
- **Date:** 21 November 2026

> **How to read this report.** Every Linux screenshot and output file below was produced by
> compiling and running the programs shown, on the host above. The raw output files are
> committed in the task folders. Each subject has a dark and a light screenshot of the same
> run — pick whichever you prefer; the content is identical.
>
> ⚠️ **One placeholder:** `screenshots/task4_taskmanager_threads.png` needs Windows. The Linux
> equivalent of that evidence (a Java process with 21 OS threads, listed by name) *is* real and
> is in `task4_java_threads.png`.

---

## Summary of results

| Task | Deliverable | Status |
|------|-------------|--------|
| 1 | `server.c` + `client.c`, message exchange, output saved | ✅ (port changed 8080 → 9090, see Q1) |
| 2 | `threads.c` (race), `threads_mutex.c` (fix), `threads_observe.c` | ✅ race measured and explained |
| 3 | `ThreadDemo`, `RunnableDemo`, `PoolDemo` (+ optional `ThreadManagerCheck`) | ✅ |
| 4 | `ps`/`/proc`/htop captures + kthreadd evidence | ✅ htop captured from a real pty |

All C programs compile with `gcc -Wall -Wextra` and **zero warnings**; all Java programs compile
with `javac 25.0.5.1`.

### Four findings worth flagging up front

1. **The handout's port 8080 is already in use on this host.** `bind()` fails with
   `EADDRINUSE`. I used 9090, as the handout's own "port conflicts" tip suggests, and kept the
   failing 8080 run as evidence.
2. **The handout's `H` key instruction is backwards.** In htop 3.4.1, `H` is *"Hide user
   threads"* and threads are **shown by default**. Pressing `H` does not reveal five rows — it
   removes them. Measured: 5 rows before `H`, 1 row after. `man htop` agrees.
3. **htop will not list kernel threads for a non-root user on this host**, even with
   `hide_kernel_threads=0`. Its own header still reports `143 kthr`. The handout anticipates
   this ("a container or WSL may hide the kernel threads"), so I used `ps --ppid 2` — and I
   found a hard test that a thread really is a kernel thread, which the handout does not give.
4. **`pthread_self()` is not the kernel TID.** The handout's starter code prints it as "TID",
   but the `LWP` column and `/proc/<pid>/task/` names come from `gettid()`. The two values are
   completely different (`gettid` 2997197 vs `pthread_self` 138912411875136). I print both.

---

## Task 1: TCP Socket Communication (C)

### Compilation & Execution

```bash
gcc -Wall -Wextra -o server server.c     # 0 warnings
gcc -Wall -Wextra -o client client.c     # 0 warnings
./server &            # terminal 1
./client              # terminal 2
```

![Socket exchange](screenshots/task1_socket_exchange.png)

> **Why port 9090 and not 8080:** `ss -ltn` shows `127.0.0.1:8080` already `LISTEN`ing for
> another user on this shared server. The same server compiled with `PORT 8080` fails with
> `bind: Address already in use`. Both programs therefore use 9090. See Q1.

### Output

`result_server.txt`:

```
Server: socket created (fd=3)
Server: bound to port 9090
Server: listening... waiting for a client to connect.
Server: client connected! (new fd=4)
Server: received from client: "Hello from client!"
Server: sent response: "Hello from server!"
Server: connection closed.
```

`result_client.txt`:

```
Client: socket created
Client: connecting to server on port 9090...
Client: connected!
Client: sent message: "Hello from client!"
Client: received from server: "Hello from server!"
Client: connection closed.
```

### Answers

1. **Role of `bind()` / why the client doesn't call it:**

   > `bind()` **reserves a local address-and-port pair for the socket**. Until a socket is
   > bound, it exists but has no name; nothing else can know how to reach it. The server must
   > bind because it is the *passive* side: clients have to know in advance which port to
   > connect to, so the server pins the port (here `INADDR_ANY:9090`) and keeps it. That is why
   > two programs cannot both bind 9090 — which is precisely the `EADDRINUSE` failure I hit on
   > the handout's 8080, where someone else already held it.
   >
   > The client does not bind because it does not need a *well-known* name. When it calls
   > `connect()`, the kernel automatically binds it to an **ephemeral port** (the `45318` in my
   > `ss` output) on the local interface chosen by the route to the peer, then starts the
   > handshake. So the client *is* implicitly bound — just not by you, and not to a port
   > anybody needs to know. This is deliberate: it lets many clients from the same machine
   > connect to the same server simultaneously, each distinguished by its own ephemeral
   > source port, which is what makes the 4-tuple (src IP, src port, dst IP, dst port) unique
   > per connection.
   >
   > One caveat worth knowing: clients *can* bind if they need a specific source port (some
   > firewalls require it) — it is simply not required, and binding a fixed port on the client
   > prevents more than one such client from connecting.

2. **What `accept()` returns / how it differs from the server socket:**

   > `accept()` returns a **brand-new** file descriptor for the *connection*, not for the
   > listening socket. In my run they are **fd 3** (listener) and **fd 4** (connection).
   >
   > | | listening socket (`server_fd`) | connected socket (`client_fd`) |
   > |---|---|---|
   > | Created by | `socket()` | `accept()` |
   > | Bound to | `0.0.0.0:9090` | the peer 4-tuple (`127.0.0.1:45318` ↔ `127.0.0.1:9090`) |
   > | Can `read()`/`write()`? | no — it only accepts connections | yes, this is the data channel |
   > | Lifetime | for the whole server run | for one client session |
   > | How many | one | one per accepted connection |
   >
   > This split is what makes a server able to serve many clients: you loop on `accept()` to
   > mint a new fd per client, while the listener stays where it is. Confusing the two is the
   > classic beginner bug — writing to `server_fd` gives `ENOTCONN`.
   >
   > Note also that `accept()` **blocks** until a client completes the handshake, so the
   > server's "listening..." line is the last thing printed until the client runs.

3. **Starting the client before the server:**

   > ```
   > $ ./client
   > Client: socket created
   > Client: connecting to server on port 9090...
   > connect: Connection refused
   > $ echo $?
   > 1
   > ```
   >
   > `connect()` fails with **`ECONNREFUSED`** (errno 111). The mechanism: the kernel sends a
   > SYN, and because nothing is bound and listening on that port, the far end replies `RST`
   > rather than `SYN-ACK`. The client reports "connection refused" immediately.
   >
   > The distinction worth remembering is **refused vs. timeout**. `ECONNREFUSED` means a
   > machine answered and said no — the port is closed. A *silent* failure (no reply at all,
   > `ETIMEDOUT` after ~2 minutes) usually means a firewall is dropping packets, and the
   > problem is somewhere else entirely. Reversing the start order is therefore a genuinely
   > useful diagnostic: it tells you the network path is fine and only the listener is missing.
   > With `SO_REUSEADDR` removed you would also see the related `EADDRINUSE` when restarting
   > the server too quickly while old connections sit in `TIME-WAIT` — my `ss` capture shows
   > exactly that `TIME-WAIT` state after the exchange finishes.

4. **What `htons()` does:**

   > `htons()` = **h**ost **to** **n**etwork, **s**hort: it converts a 16-bit integer from the
   > machine's byte order to network byte order (big-endian), and `htonl()` does the same for
   > 32-bit values. On this x86-64 host the byte order is little-endian, so `htons(9090)`
   > genuinely reverses the two bytes: `9090 = 0x2382` is stored in memory as `82 23` locally
   > but must go on the wire as `23 82`.
   >
   > Byte order conversion is needed because **the two ends may disagree**. Network protocols
   > fix a canonical order (big-endian, "network order") precisely so a little-endian x86 host
   > and a big-endian machine interpret the same bytes identically. Without `htons()`, an x86
   > server and a big-endian client would disagree about which port was meant — and because it
   > is a *byte swap*, the wrong port is a plausible-looking number, not an obvious error,
   > which makes it a nasty bug to find. `inet_pton()`/`inet_ntop()` do the same job for IP
   > addresses.
   >
   > (Amusingly, socket **address structures** like `sin_port` need conversion, but the data
   > you `send()` does not — unless it contains integers, in which case *you* must define and
   > apply a convention.)

5. **Socket call sequence diagram:**

   > ```
   >        SERVER                                        CLIENT
   >          │                                             │
   >   socket(AF_INET, SOCK_STREAM, 0)  -> fd 3      socket(...)  -> fd 3
   >          │                                             │
   >   setsockopt(SO_REUSEADDR)                            │
   >          │                                             │
   >   bind(fd3, 0.0.0.0:9090)      <-- reserves the name    │
   >          │                                             │
   >   listen(fd3, backlog=1)       <-- passive, starts queue│
   >          │                                             │
   >   accept(fd3) ── BLOCKS ────────────────┐               │
   >          │                              │        connect(fd3, 127.0.0.1:9090)
   >          │                              │               │  (kernel auto-binds an
   >          │                       TCP 3-way handshake ───┤   ephemeral port, 45318)
   >          │                              │               │
   >          │                              │        send(fd3, "Hello from client!")
   >          │                              │               │
   >   accept returns fd 4  <─────────── (RST if nobody listening:
   >          │                            ECONNREFUSED)     │
   >   read(fd4, buf, 1023)  <──────────────────────────────┘
   >          │
   >   send(fd4, "Hello from server!")
   >          │──────────────────────────────────────────> read(fd3, buf, 1023)
   >          │                                             │
   >   close(fd4); close(fd3)                        close(fd3)
   >          │                                             │
   >        (fd 4 side lingers in TIME-WAIT for 2*MSL)
   > ```
   >
   > The asymmetry is the point: the server's first four calls are about *being findable*, the
   > client's are about *finding*. Only `accept()`/`connect()` actually establish the
   > connection, and only after that does the `read`/`write` pair matter.

---

## Task 2: POSIX Threads (C)

### Output — Without Mutex (Race Condition)

Five consecutive runs of `./threads`:

| run | expected | actual | lost updates |
|----|---------:|-------:|-------------:|
| 1 | 400 000 | 128 216 | 271 784 |
| 2 | 400 000 | 168 369 | 231 631 |
| 3 | 400 000 | 135 205 | 264 795 |
| 4 | 400 000 | 136 822 | 263 178 |
| 5 | 400 000 | 139 724 | 260 276 |

### Output — With Mutex (Correct)

Five consecutive runs of `./threads_mutex`: **400 000 every time**, zero lost updates.

![Threads output](screenshots/task2_threads_output.png)

### Output — pthread_join() removed (Q3)

`/tmp/threads_nojoin`: 12 482 / 13 949 / 21 320 — wildly wrong, because the main thread read
and printed the counter while the workers were still running, then the process died and took
them with it.

### Answers

1. **What is a race condition?**

   > A race condition is **a bug whose outcome depends on the order in which concurrent
   > threads happen to execute** — i.e. on scheduling, which the program does not control. It
   > arises when two or more threads access shared state and at least one of them *writes*,
   > without synchronisation.
   >
   > `shared_counter++` looks atomic in C but is **three machine instructions**; I confirmed
   > this with `objdump` on the compiled binary:
   >
   > ```
   > mov   0x2d9a(%rip),%eax     # 1. LOAD  shared_counter into a register
   > add   $0x1,%eax             # 2. ADD   1
   > mov   %eax,0x2d91(%rip)     # 3. STORE the result back to memory
   > ```
   >
   > If two threads both execute step 1 before either reaches step 3, they both read the same
   > value, both add one, and both store the same result — so **one increment is lost**. With
   > four threads doing this 100 000 times each, the interleaving happens constantly: my runs
   > lost ~231 000 to ~272 000 of 400 000 increments, about two thirds. The exact number
   > changes every run, which is the signature of a race — a deterministic bug would give the
   > same wrong answer each time.
   >
   > I also had ThreadSanitizer confirm the diagnosis independently:
   >
   > ```
   > WARNING: ThreadSanitizer: data race (pid=2993394)
   >   Location is global 'shared_counter' of size 4
   > SUMMARY: ThreadSanitizer: data race .../threads.c:30 in worker
   > ```
   >
   > Worth noting the race here is not "the counter is slow" — it is that `int` increments are
   > not atomic and the language does not promise they are. `atomic_int` (C11) or
   > `__sync_fetch_and_add` would be the lock-free fix; a mutex is the general one.

2. **What does `pthread_mutex_lock()` do? Why does it fix the race condition?**

   > `pthread_mutex_lock()` **acquires exclusive ownership of a mutex**, blocking the calling
   > thread if another thread already holds it; `pthread_mutex_unlock()` releases it and wakes
   > a waiter. The pair creates a **critical section** — code that at most one thread executes
   > at a time.
   >
   > It fixes the race because it makes the load/add/store triple behave as one indivisible
   > step *with respect to other threads using the same mutex*: a second thread cannot start
   > its load until the first has finished its store. All three instructions still execute,
   > but no other thread can interleave inside them. Result: exactly 400 000 in all five runs.
   >
   > Two things worth adding for honesty:
   >
   > - The mutex only works because **every** access goes through it. One unguarded
   >   `shared_counter++` elsewhere would reintroduce the race completely.
   > - It is not free. The mutex version performs 400 000 lock/unlock pairs, each with an
   >   atomic instruction and possible context switch; that is why the correct version is
   >   noticeably slower than the broken one. `pthread_mutex_lock` is also not *guaranteed*
   >   fair — a thread can be starved in principle (in practice glibc uses a futex and has a
   >   reasonably fair handoff).
   > - The modern C11 alternative is `atomic_int` with `atomic_fetch_add()`, which gives
   >   correctness without any lock at all, because the CPU's `lock xadd` instruction does the
   >   read-modify-write atomically. A mutex is the right tool when the critical section is
   >   more than one variable.

3. **What happens if you forget to call `pthread_join()`?**

   > Three distinct consequences, and I measured the first two:
   >
   > 1. **The result becomes garbage.** Removing the join loop, the three runs printed
   >    12 482 / 13 949 / 21 320. The main thread does not wait, so it reads `shared_counter`
   >    while the workers are mid-flight — the number is a snapshot of 0.1% of the work, not a
   >    total. It is not merely wrong, it is wrong *nondeterministically*, which is worse.
   > 2. **The work is cut short.** When `main` returns, `exit()` terminates the whole process,
   >    and every other thread dies with it immediately. Whatever the workers had not done is
   >    simply never done. (Note this is not a "leak" of threads in the OS sense — the process
   >    death cleans them up — it is lost work and lost output.)
   > 3. **Resources are not reclaimed while the process lives.** An un-joined thread is
   >    *joinable by default*, so its exit status and some kernel resources are retained until
   >    someone joins it or the process exits. A long-running program that creates threads in a
   >    loop without joining (or detaching) leaks those.
   >
   > So `pthread_join()` is doing two jobs at once, and both matter: **synchronisation** (wait
   > for completion, so results are complete) and **reaping** (release the thread's resources).
   > If you genuinely do not need to wait, call `pthread_detach()` instead — that tells the
   > system "nobody will join this", so resources are freed automatically. Doing neither is the
   > bug. This is the exact analogue of the process-level `waitpid()` lesson from Activity 2.

4. **How is a thread different from a process?**

   > A thread is an **execution context inside a process**; a process is an **isolated
   > container of resources** that owns at least one thread.
   >
   > | | Threads in one process | Separate processes |
   > |---|---|---|
   > | Address space (code, global data, heap) | **shared** — a pointer works in both | separate; needs IPC (Activity 2) |
   > | Stack | **private**, one per thread | one per process |
   > | CPU registers / program counter | **private** | private |
   > | Open file descriptors, cwd, umask | **shared** — `close()` in one affects all | own table (unless inherited) |
   > | Signal handlers, signal mask | shared handlers; **mask is per-thread** | own |
   > | `errno` | **private** (thread-local) | private |
   > | Creation cost | cheap — no new address space, no page tables | expensive — copy page tables (COW), new kernel structures |
   > | Communication | just read/write shared memory | needs pipes/shm/queues/sockets |
   > | Isolation / fault tolerance | **none**: a bad pointer or `abort()` kills the whole process | strong: one crash does not touch others |
   > | Kernel view on Linux | one **task** per thread, own TID/LWP | one task per process (plus its threads) |
   >
   > The practical trade-off, which is what the lecture is really about: threads make sharing
   > free and fast, and that is exactly what makes them dangerous — every shared variable is a
   > potential race, so correctness now depends on locking discipline rather than on the OS.
   > My measured data shows both sides: `threads` (shared counter, no lock) was fast and
   > wrong; `threads_mutex` was slow and right. Processes would have been right by default
   > (no shared memory to corrupt) but would have needed IPC and copying to combine results.
   >
   > One Linux-specific nuance: threads are not a special kernel object — the kernel has only
   > *tasks*. A process is a task that happens to be a thread-group leader. That is why
   > `/proc/<pid>/task/` holds one directory per thread, and why `ps -L` shows main thread's
   > LWP equal to the PID.

---

## Task 3: Java Multithreading

### ThreadDemo Output

![Java threading](screenshots/task3_java_output.png)

```
Main thread (getId: 3, threadId: 3): starting...
PID: 2993428 — observe threads with ps or htop

[Alpha] Count: 1 (getId: 25, threadId: 25)
[Beta] Count: 1 (getId: 26, threadId: 26)
[Gamma] Count: 1 (getId: 27, threadId: 27)
[Alpha] Count: 2 (getId: 25, threadId: 25)
...
[Alpha] Finished!
[Gamma] Finished!
[Beta] Finished!

Main thread: all threads finished.
```

A second run produced a **different order** (`Beta` first), which is the point: the OS
schedules the three threads, not the program.

### RunnableDemo Output

```
Main: creating threads with Runnable interface

[Download] Step 1 (Thread: downloader, ID: 25)
[Process] Step 1 (Thread: processor, ID: 26)
[Upload] Step 1 (Thread: uploader, ID: 27)
...
Main: all tasks completed.
```

### PoolDemo Output

```
Main: creating thread pool with 2 threads for 6 tasks

Task 1 started  on thread pool-1-thread-1 (ID: 25)
Task 2 started  on thread pool-1-thread-2 (ID: 26)
Task 1 completed on thread pool-1-thread-1
Task 2 completed on thread pool-1-thread-2
Task 3 started  on thread pool-1-thread-2 (ID: 26)
Task 4 started  on thread pool-1-thread-1 (ID: 25)
...
Task 6 completed on thread pool-1-thread-1
Main: all tasks completed. Pool shut down.
```

Only `pool-1-thread-1` and `pool-1-thread-2` ever appear, in three waves of two — and the same
two threads are **reused** for all six tasks.

### Answers

1. **Thread vs Runnable:**

   > | | `extends Thread` | `implements Runnable` |
   > |---|---|---|
   > | What you write | a class that **is** a thread, overriding `run()` | a class that **describes work**, implementing `run()` |
   > | Inheritance | uses up your one superclass — cannot also extend anything else | leaves the superclass free |
   > | Reuse | the object is single-use; `start()` cannot be called twice | the same `Runnable` can be handed to many threads or re-submitted to a pool |
   > | Separation of concerns | task and thread are fused | task (what to do) separate from thread (how/when to run) |
   > | Works with `ExecutorService` | only via `submit(Runnable)`/adapter | **directly** — this is the API's currency |
   > | Extra thread state (name, priority, daemon) | inherent | must be set on the wrapping `Thread` |
   >
   > **Prefer `Runnable` by default**: it separates "what to do" from "how to schedule it",
   > composes with thread pools, and does not burn the inheritance slot. `extends Thread` is
   > fine for a throwaway demo, or when you genuinely want to override other `Thread`
   > behaviour (e.g. custom `interrupt()` handling or thread-local defaults).
   >
   > Since Java 8 the better answer for a task that returns a value is `Callable<T>` +
   > `Future`, and for fire-and-forget work `ExecutorService.submit()` rather than a bare
   > `Thread` at all — which is the point of `PoolDemo`.
   >
   > One Java-25 detail this activity exposed: **`Thread.getId()` is deprecated** since Java
   > 19. The Javadoc is explicit — the value is "generated at thread creation time and may be
   > reused, so it is not a reliable identifier"; `Thread.threadId()` is the replacement. In my
   > output the two happen to be identical (3, 25, 26, 27) because this JVM's counter has not
   > wrapped, but they are not guaranteed to agree. The handout uses `getId()`; I kept it and
   > printed `threadId()` alongside so you can see both.

2. **Pool size limiting concurrency:**

   > Because `Executors.newFixedThreadPool(2)` creates exactly **two** worker threads *once*
   > and never more. `submit()` does not create a thread — it puts the task on the pool's
   > internal queue. Each of the two threads loops "take a task, run it, take the next". So at
   > any instant at most two `run()` methods are executing; tasks 3–6 sit in the queue until a
   > thread becomes free.
   >
   > The output shows this precisely: `Task 3` does not start until `Task 1 completed` or
   > `Task 2 completed` has printed, and it runs on one of the *same two* thread names. If the
   > pool were unbounded (`newCachedThreadPool()`), all six would start immediately on six
   > threads.
   >
   > This is deliberate back-pressure, not a limitation: the pool size caps concurrency, which
   > in turn caps resource use (threads, memory, and — for I/O tasks — connections or DB
   > sessions). Picking one too small under-uses the machine; too large causes contention and
   > context-switch overhead. For CPU-bound work the sane default is ~number of cores (8 on
   > this host); for I/O-bound work more threads than cores is fine because they are mostly
   > blocked.

3. **`thread.join()` in Java / what if removed:**

   > `t.join()` makes the calling thread **block until thread `t` terminates** (or until an
   > optional timeout elapses). In `ThreadDemo` the three joins are what make
   > `"Main thread: all threads finished."` actually printed last.
   >
   > If you remove them, `main` returns immediately after `start()`, so its final line prints
   > **first**, interleaved arbitrarily with the workers' output — and there is a real
   > possibility the program exits before the daemon-less worker threads have printed their
   > "Finished!" lines. Note the subtlety versus C: Java worker threads are **non-daemon by
   > default**, so the JVM will keep running until they finish; you would get a scrambled
   > order, not truncated work. (Mark them `setDaemon(true)` and the JVM *would* exit early and
   > kill them — the exact analogue of C's `exit()`.) Either way, any value the workers
   > produced would not be reliably visible to `main` afterwards, because the join is also the
   > **memory barrier** that guarantees you see their writes.
   >
   > So `join()` is both "wait for completion" and "make their results visible" — the same two
   > jobs as `pthread_join()` in Task 2, and the same as `waitpid()` in Activity 2. It is the
   > recurring pattern in this course.

4. **Why `ExecutorService` is better than manual threads at scale:**

   > Because it separates **task submission** from **thread lifecycle**, and then manages the
   > lifecycle correctly for you. Concretely:
   >
   > | Concern | Manual `new Thread(...)` | `ExecutorService` |
   > |---|---|---|
   > | Thread reuse | one thread per task; creating 10 000 threads is fatal | fixed pool reuses N threads for any number of tasks |
   > | Queueing / back-pressure | you must hand-roll it | built in — excess tasks wait in a queue |
   > | Bounded resource use | unbounded: a burst of tasks is a burst of threads | hard cap = pool size |
   > | Failure handling | an exception just kills that thread, silently to you | captures into the `Future`, or via `UncaughtExceptionHandler` |
   > | Results | must hand-roll shared state + joins | `submit(Callable)` → `Future.get()` |
   > | Scheduling / delay / repetition | `Thread.sleep` hacks | `ScheduledExecutorService` |
   > | Shutdown | nothing; JVM waits for non-daemon threads | `shutdown()` + `awaitTermination()` — graceful, with a timeout |
   > | Cost per task | thread creation (~1 MB stack, kernel task) | a queue push, typically microseconds |
   >
   > The scaling argument is the decisive one: thread creation is expensive (each gets its own
   > stack and a kernel task), so tying thread count to *task* count collapses under load.
   > A pool bounds both concurrency and memory. Since Java 21 there is a further step —
   > **virtual threads** (`Executors.newVirtualThreadPerTaskExecutor()`), which give you the
   > simple "one thread per task" programming model *without* the per-thread cost, because
   > thousands of virtual threads are multiplexed onto a few carrier threads. For
   > request-per-task servers that is now the recommended default; `newFixedThreadPool` remains
   > the right choice when you specifically want to cap concurrency.

---

## Task 4: Observing Threads

### Linux — `ps -eLf` / `ps -L` Output

`ps -eLf | grep threads_observe` — five rows, same PID, different LWP:

```
UID          PID    PPID     LWP  C NLWP STIME TTY          TIME CMD
gic-aov+ 2993908 2993905 2993908  0    5 20:00 ?        00:00:00 ./threads_observe
gic-aov+ 2993908 2993905 2993910  0    5 20:00 ?        00:00:00 ./threads_observe
gic-aov+ 2993908 2993905 2993911  0    5 20:00 ?        00:00:00 ./threads_observe
gic-aov+ 2993908 2993905 2993912  0    5 20:00 ?        00:00:00 ./threads_observe
gic-aov+ 2993908 2993905 2993913  0    5 20:00 ?        00:00:00 ./threads_observe
```

`ps -L -o pid,lwp,nlwp,psr,stat,comm` — adds the core each thread last ran on:

```
    PID     LWP NLWP PSR STAT COMMAND
2997197 2997197    5   3 Ssl  threads_observe     <- main thread: LWP == PID
2997197 2997199    5   5 Ssl  threads_observe
2997197 2997200    5   1 Ssl  threads_observe
2997197 2997201    5   0 Ssl  threads_observe
2997197 2997202    5   2 Ssl  threads_observe
```

`/proc/<PID>/task/` holds exactly one directory per thread, named by TID, and
`/proc/<PID>/status` reports `Threads: 5`.

### Linux — htop Thread View

![htop threads](screenshots/task4_htop_threads.png)

Captured from a real `htop 3.4.1` running in a pty, with the `PROCESSOR` and `NLWP` columns
added. Five rows; `NLWP` is 5 on every row; the core differs per thread (3, 5, 1, 0, 2).

> ⚠️ **Correction to the handout's key instructions.** The handout says to press `H` until five
> rows appear. `man htop` says `H` is *"Hide user threads"*, and threads are **shown by
> default** in 3.4.1 — so `H` *removes* rows. Measured, same process: **5 rows without `H`,
> 1 row after `H`**. `K` is the opposite case: kernel threads are *hidden* by default, so `K`
> *shows* them. In short: `H` hides user threads, `K` shows kernel threads.

### Linux — Kernel Threads (`kthreadd`)

![kernel threads](screenshots/task4_kernel_threads.png)

```
$ ps -o pid,ppid,psr,comm -p 2
    PID    PPID PSR COMMAND
      2       0   2 kthreadd

$ ps --ppid 2 -o pid,ppid,psr,comm | head -8
    PID    PPID PSR COMMAND
      3       2   0 pool_workqueue_release
      4       2   0 kworker/R-rcu_gp
      5       2   0 kworker/R-sync_wq
      6       2   0 kworker/R-kvfree_rcu_reclaim
     14       2   0 ksoftirqd/0
     15       2   3 rcu_preempt
     18       2   0 migration/0
```

`ps --ppid 2 --no-headers | wc -l` → **138** kernel threads.

> ⚠️ **htop could not show them for this user.** Even with `hide_kernel_threads=0`, and after
> pressing `K`, in both list and tree view, `kthreadd` never appears in htop's list — while
> htop's own header simultaneously reports `Tasks: 110, 355 thr, **143 kthr**`. So the threads
> exist and htop counts them; it just will not render them for an unprivileged user. This is
> the situation the handout explicitly allows for ("a container or WSL may hide the kernel
> threads. If `K` shows almost nothing… say so in your README"). I used `ps --ppid 2`, which
> works, plus the test in answer 5 below.

### Linux — a Java process's threads (bridge to Task 3)

![Java threads](screenshots/task4_java_threads.png)

`ps -L` on `java ThreadDemo`: **21 OS threads**, of which exactly **three** are the ones the
program declared (`Thread-0`, `Thread-1`, `Thread-2`).

### Windows — Task Manager

![Task Manager threads](screenshots/task4_taskmanager_threads.png)

> ⚠️ **Placeholder** — needs a Windows machine. `ThreadManagerCheck.java` is included and
> ready to run there; it prints the JVM's real OS-thread count so the Task Manager "Threads"
> column can be checked against it rather than guessed.

### Answers

1. **The LWP column:**

   > **LWP = Light-Weight Process**, which on Linux is simply *the kernel's name for a
   > thread*. It holds the thread's **TID** — the numeric id the kernel uses to schedule that
   > thread, and the same number that names its directory under `/proc/<pid>/task/`.
   >
   > It relates to threads as follows: `ps -eLf` prints **one line per thread**, all sharing
   > the same `PID` (which is the *thread-group* id, i.e. the process) but each with a distinct
   > `LWP`. So "LWP = 2993910" *is* the thread. The clue that this is per-thread is the row
   > count: 5 lines for one program with 4 worker threads plus `main`.
   >
   > The historical reason for the name: on Linux, threads and processes are the same kernel
   > object (`task_struct`) — a "process" is a task that owns an address space, and a thread is
   > a task that shares its parent's. `clone(CLONE_VM|CLONE_FS|...)` blurs the line entirely,
   > which is why the older terminology says "light-weight process". This is also why the main
   > thread's LWP **equals** the PID: it is the task that created the group.
   >
   > And the trap this activity exposed: `pthread_self()` is *not* the LWP. The handout's
   > starter code prints `pthread_self()` labelled "TID", but it returns a glibc-internal
   > handle (a pointer, e.g. `138912411875136`) that shares nothing with the kernel TID
   > (`2997197`). Use `gettid()` if you want the number `ps` shows — which is what my
   > `threads_observe.c` prints alongside `pthread_self()`.

2. **How many entries in `/proc/<PID>/task/`:**

   > **5 — and yes, it matches exactly**: the main thread plus the 4 workers. The listing was
   > `2993908 2993910 2993911 2993912 2993913`, and `/proc/<PID>/status` independently
   > reported `Threads: 5`. Each entry is a directory named by that thread's TID, and contains
   > its own `stat`, `status`, `comm` and `stack`.
   >
   > It is worth noting the entries are **non-contiguous** (…908, 910, 911… — 909 is missing)
   > because TIDs come from the same global counter as PIDs and are shared with every other
   > process on the machine. It is *not* "PID + i", a mistake that makes people think threads
   > are missing.
   >
   > Two caveats: the directory can change while you look (a thread may exit), so a count is a
   > sampling, not a guarantee; and comparing it with `ps -L | wc -l` is a good self-check —
   > they agree here at 5 + 1 header line.

3. **Why `java.exe` shows more threads than the 3 you created:**

   > Because a **JVM is itself massively multi-threaded** — it starts a set of housekeeping
   > threads at boot, long before `main()` runs, and they all count in Task Manager. I measured
   > this on the Linux side with `ps -L`, which is the identical evidence:
   >
   > **21 OS threads** for a program that declares 3. The 18 that are not ours:
   >
   > | Thread | Role |
   > |---|---|
   > | `GC Thread#0`, `G1 Main Marker`, `G1 Conc#0`, `G1 Refine#0`, `G1 Service` | the G1 garbage collector — parallel and concurrent marking/evacuation |
   > | `C1 CompilerThread`, `C2 CompilerThread` | the two JIT compilers (fast/quick vs. optimising) |
   > | `VM Thread` | runs VM-level operations (e.g. safepoints) |
   > | `VM Periodic Task Thread` | sampler, compiler and GC heuristics |
   > | `Reference Handler`, `Finalizer`, `Common-Cleaner` | reference queues, `finalize()`, `Cleaner` |
   > | `Signal Dispatcher` | turns OS signals into Java-level handling |
   > | `Service Thread`, `Monitor Deflation Thread`, `Notification Thread` | JVM services |
   > | `main`, `Thread-0`, `Thread-1`, `Thread-2` | **ours** |
   >
   > So the expected Task Manager figure is **> 3, and the exact number is JVM- and
   > workload-dependent** (GC threads scale with core count; the C2 compiler thread appears
   > once the JIT warms up). That is precisely why I wrote `ThreadManagerCheck.java` — it
   > prints `ThreadMXBean.getThreadCount()` from inside the JVM, so the Task Manager number can
   > be compared against ground truth instead of guessed.
   >
   > (On the Java side there is a second layer of confusion worth knowing: `Thread.currentThread().getId()`
   > returns a *Java* thread id, which is unrelated to the OS TID in Task Manager or `ps -L`.

4. **Linux vs Windows thread viewing:**

   > **Linux gives far more detail, and gives it as text.** Windows Task Manager is designed
   > for interactive triage; Linux's tools are designed for evidence you can save, diff and
   > script.
   >
   > | | Linux (`ps`, `/proc`) | Windows (Task Manager) |
   > |---|---|---|
   > | Granularity | per-thread rows (`ps -L`), per-thread directories (`/proc/<pid>/task/<tid>/`) | a **count** per process in the Details column; no per-thread rows |
   > | Can you see *which* thread is doing what? | yes — each TID, its state, its core, its stack (`/proc/<pid>/task/<tid>/stat`) | **no** — only the total |
   > | Core affinity / last core | `PSR` column | not available |
   > | Thread names | `ps -L comm`, and `/proc/<pid>/task/<tid>/comm` | hidden (which is why the Java names above are invisible there) |
   > | Scriptable / saveable | yes, plain text | GUI only; screenshot |
   > | Latency / live view | `top -H`, `htop` | live, but aggregate |
   > | Extra Windows tools for parity | — | Sysinternals **Process Explorer** (per-thread tab) or Visual Studio's Threads window come close |
   >
   > The qualitative difference is the one that matters for debugging: Linux will tell you
   > *which* thread is burning CPU and what its name is; Task Manager tells you only *how many*
   > threads exist. For real Windows thread analysis you reach for Process Explorer (thread
   > tab, with per-thread CPU), `jstack` for JVM processes, or ETW — not Task Manager. The
   > handout's own `jstack` tip is the more useful Windows-side tool for exactly this reason.
   >
   > Practical consequence for this activity: I could prove the "21 threads for 3" claim
   > *by name* on Linux. On Windows the same claim could only be shown as a number, which is
   > why the Linux capture is the stronger evidence.

5. **What is `kthreadd`, and three kernel threads — how do you know?**

   > `kthreadd` is the **kernel thread daemon**, and its PID is **2**. It is the ancestor of
   > every other kernel thread: it sits waiting in `kthreadd()` and spawns new kernel threads
   > on demand from workqueues (`kthread_create`), then reaps them. Its PPID is **0**, not 1 —
   > it is not a child of `init`/`systemd`, it is created by the kernel itself during boot
   > beside PID 1.
   >
   > Three of its children from my capture, with their roles:
   >
   > | PID | Name | What it does |
   > |---|---|---|
   > | 4 | `kworker/R-rcu_gp` | a workqueue worker for RCU grace-period processing |
   > | 14 | `ksoftirqd/0` | runs softirqs (deferred interrupt work) for CPU 0 |
   > | 18 | `migration/0` | performs task migration / CPU hotplug work for CPU 0 |
   >
   > (also seen: `rcu_preempt` 15, `kprobe-optimizer` 19, `pool_workqueue_release` 3.)
   >
   > **Four independent tests that these are kernel threads**, all of which I ran:
   >
   > 1. **Parentage** — `PPID = 2`, i.e. children of `kthreadd` (`ps --ppid 2`). Normal
   >    processes hang off PID 1.
   > 2. **Brackets in `ps -ef`** — `ps -ef` shows them as `[pool_workqueue_release]`,
   >    `[kthreadd]`. The brackets are `ps` saying "this has no command line", because a
   >    kernel thread never went through `execve` and so has no argv.
   > 3. **Empty `/proc/<pid>/cmdline`** — `/proc/3/cmdline` is zero bytes. Confirms test 2
   >    directly rather than trusting `ps`'s formatting.
   > 4. **No user address space** — `/proc/3/maps` has **0 lines**, while our own
   >    `/proc/<pid>/maps` has **26**. This is the decisive one: a kernel thread has no
   >    user-space mappings at all, because it never runs user code and has no `mm` of its own.
   >
   > Test 4 is the one the handout doesn't mention, and it is the only one that is hard to
   > fake: user threads in a normal process always have an address space. On this host there
   > were **138** child threads of `kthreadd`, and htop's header independently counted
   > `143 kthr` — consistent, even though htop would not list them for an unprivileged user
   > (see the caveat above).

6. **Which thread has an ID equal to the PID, NLWP, and which cores:**

   > **The main thread.** In `ps -L` its `LWP` equals the `PID` exactly — 2997197 and 2997197
   > above. Reason: the thread that calls `fork()`/`exec()` is the one that creates the
   > thread group, so its own TID becomes the group's ID, and `getpid()` is defined to return
   > the thread-group id. My program confirms it from inside: `gettid: 2997197 (this EQUALS the
   > PID)`. The four workers then got 2997199–2997202.
   >
   > **NLWP = "Number of Light-Weight Processes" = the thread count of the process.** It was
   > **5** on every row — because it is a property of the *process*, repeated on each thread's
   > line, not a per-thread number. It matches `ls /proc/<pid>/task/ | wc -l` = 5, and
   > `/proc/<pid>/status`'s `Threads: 5`.
   >
   > **Cores (PSR / PROCESSOR):** thread 2997197 → core **3**; 2997199 → **5**; 2997200 →
   > **1**; 2997201 → **0**; 2997202 → **2**. htop's `PROCESSOR` column showed the same
   > (3, 5, 1, 0, 2), so the two tools agree.
   >
   > Two observations from that spread: the eight threads on this 8-vCPU host were spread over
   > distinct cores **without any hint to the program** — no affinity was set, so the Linux CFS
   > scheduler placed them; and because these threads only `sleep(60)`, `PSR` shows "last core
   > used" rather than "where it is hot". Re-running gives different numbers. That
   > nondeterminism is normal and is why `PSR` is a sample, not a property.

7. **What `H` and `K` do in htop, and what you'd miss without them:**

   > From `man htop` 3.4.1 and verified by measurement on the same process:
   >
   > | Key | Long name in man page | Default state | Effect of pressing it |
   > |---|---|---|---|
   > | `H` | "Hide user threads" | threads **shown** (`hide_userland_threads=0`) | **hides** the per-thread rows — measured: 5 rows → 1 row |
   > | `K` | "Hide kernel threads" | kernel threads **hidden** (`hide_kernel_threads=1`) | **shows** them |
   >
   > Both are *toggles* of a HIDE flag, and their defaults are **opposite**, which is what
   > makes the handout's "press `H` until you see five rows" misleading — pressing `H` can only
   > ever reduce the row count. `F5`/`t` gives the tree view, `F4` filters, `F3` searches,
   > `F2` opens Setup to add columns (`PROCESSOR`, `NLWP`), `F6` picks the sort column.
   >
   > What you would miss without them:
   >
   > - **Without `H` you do not see threads at all** in the default list, because... actually
   >   the reverse: you *do* see them by default, and you would not *know* they were threads.
   >   Each thread has its own row whose PID column holds a TID, so a process with 20 threads
   >   looks like 20 processes with the same name. `H` is the way to collapse that noise to one
   >   row per process; it is a *simplifier*, not a revealer. That is the trap in the handout's
   >   wording.
   > - **Without `K` you see no kernel threads**, which means you cannot see the 143 `kthr`
   >   that actually keep the machine running — no `kworker`, no `ksoftirqd`, no `kthreadd` —
   >   and, more importantly for this task, you cannot see that `kthreadd` is PID 2 and the
   >   root of a whole second family of tasks beside `systemd`'s. Without `K` (or
   >   `ps --ppid 2`) the mental model "the OS has two forests of tasks" is invisible.
   > - And on this host, with or without `K`, htop **still** won't render them for a
   >   non-root user — the header's `kthr` count is the only trace. Knowing that `K` exists but
   >   is being suppressed, rather than concluding "there are no kernel threads", is the
   >   correct reading, and the handout tells you to say so rather than guess.

---

## Reflection

The most interesting thing in this activity was that both halves kept turning into
**buffering-and-lifetime** problems rather than syntax problems — the same theme as Activities
1 and 2, in a new costume.

On sockets, the surprise was that everything hard happens *before* the first byte moves. The
`accept()`/`connect()` split, the new fd for the connection, the ephemeral client port,
`htons()`: none of it is about data, all of it is about *establishing identity and reachability*.
Seeing `fd=3` (listener) and `fd=4` (the connection) side by side made the design obvious in a
way the textbook diagram never did, and `ECONNREFUSED` from the reversed start order turned out
to be a genuinely useful diagnostic — a machine answering "no" versus a firewall saying nothing
are completely different bugs. And finding that the handout's port 8080 was already taken by
another student's service on the shared box was a better lesson than a clean run would have
been: `EADDRINUSE` is what "the name is already claimed" looks like, and it is the same
collision hazard as the leftover `OS-yourname` in Activity 2.

On threads, the finding I'll actually keep is the **`gettid()` vs `pthread_self()`** one. The
handout's starter code prints `pthread_self()` and calls it "TID". It is a glibc handle — a
*pointer*, `138912411875136` — and it has no relationship at all to the `LWP` column that `ps`
shows or the directory names under `/proc/<pid>/task/`. Students following the handout
literally would look for that 15-digit number in `ps` output and never find it, then conclude
`ps` was broken. It cost me a debugging round in my own code, which is exactly why it is worth
writing down.

The race condition was the best-value part: measuring ~231 000–272 000 lost updates out of
400 000 is viscerally convincing in a way "the increment is not atomic" is not, and the
`objdump` load/add/store plus ThreadSanitizer's `SUMMARY: data race … threads.c:30` are two
kinds of proof that don't depend on trusting me. The `pthread_join()` experiment was the same
story at process granularity: 12 482 instead of 400 000, because `main` did not wait and `exit()`
killed the workers. That is the third time this course has shown me the same lesson — `waitpid`
in Activity 2, `awaitTermination` in Java — that **concurrency without a join is a race against
`exit()`**.

Two smaller things I'd flag as genuinely useful, both from htop: the handout's `H` key advice
is backwards (`H` hides threads; they are shown by default, and 5 rows became 1 when I pressed
it), and htop on this host will not show kernel threads to a non-root user even though it counts
143 of them in its own header. In both cases the evidence contradicted the instructions, and the
only reason I know is that I ran it instead of assuming. The `/proc/<pid>/maps` → 0-lines test
for "is this really a kernel thread" is my own addition and is the strongest of the four checks,
because a user thread cannot fake having no address space.

If I had more time: make the server handle multiple clients concurrently (fork-per-connection,
then thread-per-connection, then `select()`/`epoll`) — that would connect Task 1's sockets to
Task 2's threads and show where the thread-per-request model stops scaling; replace the
counter race with `atomic_int` to show the lock-free fix and compare throughput against the
mutex; and try Java 21+ virtual threads against `newFixedThreadPool` to see the "one thread per
task, but cheap" trade-off directly.

---

## How to reproduce

```bash
cd os-gic-e20230971/os-class-activities-e20230971/activity3

# Task 1  (port 9090 — 8080 is taken on this host; change both files together)
cd task1_socket
gcc -Wall -Wextra -o server server.c && gcc -Wall -Wextra -o client client.c
./server > result_server.txt 2>&1 &   sleep 1;   ./client > result_client.txt 2>&1
cat result_server.txt result_client.txt > result_socket.txt

# Task 2
cd ../task2_threads
gcc -Wall -Wextra -o threads threads.c -pthread
gcc -Wall -Wextra -o threads_mutex threads_mutex.c -pthread
gcc -Wall -Wextra -o threads_observe threads_observe.c -pthread
./threads > result_threads.txt 2>&1
./threads_mutex > result_threads_mutex.txt 2>&1
./threads_observe &        # then Task 4 below, while it sleeps
ps -eLf | grep threads_observe
ps -L -o pid,lwp,nlwp,psr,stat,comm -p $(pgrep -o -x threads_observe)
ls /proc/$(pgrep -o -x threads_observe)/task/
htop --readonly -p $(pgrep -o -x threads_observe)   # threads are shown; H hides them
ps -o pid,ppid,psr,comm -p 2                        # kthreadd
ps --ppid 2 -o pid,ppid,psr,comm | head -15

# Task 3
cd ../task3_java
javac ThreadDemo.java RunnableDemo.java PoolDemo.java
java ThreadDemo   > result_thread_demo.txt 2>&1
java RunnableDemo > result_runnable_demo.txt 2>&1
java PoolDemo     > result_pool_demo.txt 2>&1
```

All commands and their real output are recorded in `task1_socket/command_used_socket.txt`,
`task2_threads/command_used_threads.txt` and `task3_java/command_used_java.txt`.
