/* PoolDemo.java — thread pool with ExecutorService
 * Class Activity 3, Task 3   — AOV CHEASIN (e20230971)
 *
 * 6 tasks are submitted to a fixed pool of 2 threads, so at most 2 run at
 * any instant and the rest wait in the pool's queue.
 *
 * Compile: javac PoolDemo.java
 * Run:     java PoolDemo
 */
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;

public class PoolDemo {

    static class Task implements Runnable {
        private final int taskId;

        Task(int id) {
            this.taskId = id;
        }

        @Override
        public void run() {
            System.out.printf("Task %d started  on thread %s (ID: %d)%n",
                    taskId, Thread.currentThread().getName(),
                    Thread.currentThread().getId());
            try {
                Thread.sleep(1000);             /* simulate work */
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
            System.out.printf("Task %d completed on thread %s%n",
                    taskId, Thread.currentThread().getName());
        }
    }

    public static void main(String[] args) throws InterruptedException {
        System.out.println("Main: creating thread pool with 2 threads for 6 tasks\n");

        ExecutorService pool = Executors.newFixedThreadPool(2);

        for (int i = 1; i <= 6; i++) {
            pool.submit(new Task(i));
        }

        pool.shutdown();                                   /* no new tasks */
        pool.awaitTermination(30, TimeUnit.SECONDS);       /* wait for all  */

        System.out.println("\nMain: all tasks completed. Pool shut down.");
    }
}
