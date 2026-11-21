/* ThreadManagerCheck.java — OPTIONAL: needs a Windows + JDK machine
 * Class Activity 3, Task 4 Part B  — AOV CHEASIN (e20230971)
 *
 * Windows-only demonstration for the Task Manager question. It prints the
 * JVM's real OS thread count from inside the JVM, so Task Manager's "Threads"
 * column can be compared against it. Answers "more threads than the 3 I
 * created — what are the extra ones?" with evidence instead of a guess.
 *
 * Uses com.sun.management.ThreadMXBean. If your JDK does not expose it,
 * fall back to ManagementFactory.getThreadMXBean().getThreadCount() and note
 * in the README that it counts Java threads only.
 *
 * Compile: javac ThreadManagerCheck.java
 * Run:     java ThreadManagerCheck      (then inspect java.exe in Task Manager)
 *
 * Adapted from the handout's ThreadDemo, with the sleep lengthened to 5 s so
 * there is time to look at Task Manager.
 */
import java.lang.management.ManagementFactory;
import java.util.ArrayList;
import java.util.List;

public class ThreadManagerCheck {

    static class Worker extends Thread {
        private final String name;

        Worker(String name) {
            this.name = name;
        }

        @Override
        public void run() {
            for (int i = 1; i <= 5; i++) {
                System.out.printf("[%s] step %d (Thread ID: %d)%n",
                        name, i, Thread.currentThread().getId());
                try {
                    Thread.sleep(5000);        /* long enough to observe */
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    return;
                }
            }
        }
    }

    public static void main(String[] args) throws Exception {
        var osBean = (com.sun.management.ThreadMXBean)
                ManagementFactory.getThreadMXBean();

        System.out.println("PID: " + ProcessHandle.current().pid()
                + "   <- find java.exe with this PID in Task Manager > Details");
        System.out.println("OS threads BEFORE starting workers: "
                + osBean.getThreadCount());
        System.out.printf("%-28s %s%n", "JVM internal thread", "state");
        System.out.println("-----------------------------------------------------");
        for (long id : osBean.getAllThreadIds()) {
            var info = osBean.getThreadInfo(id);
            if (info != null) {
                System.out.printf("%-28s %s%n", info.getThreadName(), info.getThreadState());
            }
        }

        System.out.println("\nStarting 3 worker threads; observe Task Manager now "
                + "(~25 s window)...");
        Worker a = new Worker("Alpha"), b = new Worker("Beta"), g = new Worker("Gamma");
        a.start();
        b.start();
        g.start();

        Thread.sleep(2000);
        System.out.println("\nOS threads WITH workers running: "
                + osBean.getThreadCount()
                + "   <- this is the number Task Manager should show");

        a.join();
        b.join();
        g.join();
        System.out.println("\nAll workers finished. OS threads now: "
                + osBean.getThreadCount());
    }
}
