/* ThreadDemo.java — creating threads by EXTENDING Thread
 * Class Activity 3, Task 3   — AOV CHEASIN (e20230971)
 *
 * NOTE ON JAVA 25: Thread.getId() is deprecated since Java 19 (it returns an
 * opaque, reused long). The modern equivalent is Thread.threadId(), which is
 * an incrementing counter. I keep getId() because the handout asks for it,
 * and print threadId() alongside it so the difference is visible. Compiles
 * clean under javac 25.0.5.1; add -Xlint:deprecation to see the warning.
 *
 * Compile: javac ThreadDemo.java
 * Run:     java ThreadDemo
 */
public class ThreadDemo {

    /* A thread class: extend Thread and override run(). */
    static class CounterThread extends Thread {
        private final String name;
        private final int    count;

        CounterThread(String name, int count) {
            this.name  = name;
            this.count = count;
        }

        @Override
        public void run() {
            for (int i = 1; i <= count; i++) {
                System.out.printf("[%s] Count: %d (getId: %d, threadId: %d)%n",
                        name, i, Thread.currentThread().getId(),
                        Thread.currentThread().threadId());
                try {
                    Thread.sleep(500);          /* simulate work */
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    return;
                }
            }
            System.out.printf("[%s] Finished!%n", name);
        }
    }

    public static void main(String[] args) throws InterruptedException {
        System.out.println("Main thread (getId: " + Thread.currentThread().getId()
                + ", threadId: " + Thread.currentThread().threadId() + "): starting...");
        System.out.println("PID: " + ProcessHandle.current().pid()
                + " — observe threads with ps or htop\n");

        CounterThread t1 = new CounterThread("Alpha", 5);
        CounterThread t2 = new CounterThread("Beta", 5);
        CounterThread t3 = new CounterThread("Gamma", 5);

        t1.start();     /* start() creates the OS thread and calls run() */
        t2.start();
        t3.start();

        /* join(): the main thread blocks until each target terminates. */
        t1.join();
        t2.join();
        t3.join();

        System.out.println("\nMain thread: all threads finished.");
    }
}
