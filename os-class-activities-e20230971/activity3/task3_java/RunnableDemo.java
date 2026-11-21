/* RunnableDemo.java — creating threads with the Runnable interface
 * Class Activity 3, Task 3   — AOV CHEASIN (e20230971)
 *
 * Compile: javac RunnableDemo.java
 * Run:     java RunnableDemo
 */
public class RunnableDemo {

    /* A task is just the work — it is not a thread. */
    static class PrintTask implements Runnable {
        private final String taskName;

        PrintTask(String name) {
            this.taskName = name;
        }

        @Override
        public void run() {
            for (int i = 1; i <= 3; i++) {
                System.out.printf("[%s] Step %d (Thread: %s, ID: %d)%n",
                        taskName, i,
                        Thread.currentThread().getName(),
                        Thread.currentThread().getId());
                try {
                    Thread.sleep(300);
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    return;
                }
            }
        }
    }

    public static void main(String[] args) throws InterruptedException {
        System.out.println("Main: creating threads with Runnable interface\n");

        /* The Runnable is passed to a Thread, which also gets a name. */
        Thread t1 = new Thread(new PrintTask("Download"), "downloader");
        Thread t2 = new Thread(new PrintTask("Process"),  "processor");
        Thread t3 = new Thread(new PrintTask("Upload"),   "uploader");

        t1.start();
        t2.start();
        t3.start();

        t1.join();
        t2.join();
        t3.join();

        System.out.println("\nMain: all tasks completed.");
    }
}
