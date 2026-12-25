#include "myos.h"

#define ITER_NUM 500000

// Shared variables for synchronization tests
volatile int shared_var = 0;
int sem_id;

void busy_loop(int n) {
    for (volatile int i = 0; i < n; i++);
}

int main(void) {
    if (getpid() == 1) {
        int h, m, s;
        printf("--- Lab 4 Verification Suite (High Intensity) ---\n");

        // --- Test 1: Semaphore Synchronization (Standard PV) ---
        now(&h, &m, &s);
        printf("\n[%02d:%02d:%02d] [Test 1] Semaphore Synchronization:\n", h, m, s);
        sem_id = sem_init(1);
        //printf("sem_id = %d\n",sem_id);
        shared_var = 0;
        if (vfork() == 0) {
            //printf("vfork=0\n");
            // Child: increment ITER_NUM times (500000)
            printf("create a child\n");
            for (int i = 0; i < ITER_NUM; i++) {
                sem_wait(sem_id);
                shared_var++;
                sem_post(sem_id);
            }
            printf("Exit vfork\n");
            exit();
        } else {
            //printf("vforl!=0\n");
            for (int i = 0; i < ITER_NUM; i++) {
            	//printf("1919810 %d %d\n",i,ITER_NUM);
                sem_wait(sem_id);
                shared_var++;
                sem_post(sem_id);
            }
            printf("child need to exit\n");
            wait(); // Wait for child to exit
            printf("Final Value: %d (Expected: %d)\n", shared_var, 2*ITER_NUM);
            if (shared_var == 2*ITER_NUM) {
                printf("RESULT: SUCCESS - Semaphore ensured data integrity.\n");
            } else {
                printf("RESULT: FAILURE - Race condition detected despite semaphore.\n");
            }
            sem_destroy(sem_id);
        }

        // --- Test 2: Race Condition (Lost Updates) ---
        now(&h, &m, &s);
        printf("\n[%02d:%02d:%02d] [Test 2] Race Condition (%d per process, UNPROTECTED):\n", h, m, s, ITER_NUM);
        shared_var = 0;
        if (vfork() == 0) {
            for (int i = 0; i < ITER_NUM; i++) {
                int tmp = shared_var;
                shared_var = tmp + 1;
            }
            exit();
        } else {
            for (int i = 0; i < ITER_NUM; i++) {
                int tmp = shared_var;
                shared_var = tmp + 1;
            }
            wait();
            printf("Final Value: %d (Expected < %d)\n", shared_var, 2*ITER_NUM);
            if (shared_var < 2*ITER_NUM) {
                printf("RESULT: SUCCESS - Race condition captured!\n");
            } else {
                printf("RESULT: NOTE - No race detected (try increasing loop).\n");
            }
        }

        // --- Test 3: Round-Robin Scheduling Interleaving ---
        now(&h, &m, &s);
        printf("\n[%02d:%02d:%02d] [Test 3] Round-Robin Interleaving (Observe alternating PIDs):\n", h, m, s);
        for (int i = 0; i < 2; i++) {
            if (fork() == 0) {
                int p = getpid();
                for (int j = 0; j < 3; j++) {
                    printf("Process %d loop %d\n", p, j);
                    busy_loop(5000000); // 5,000,000 is enough to see interleaving
                }
                exit();
            }
        }
        wait();
        
        printf("\n--- Lab 4 Verification Complete ---\n");
    }
/* TODO: 测试父进程未调用 wait 时，子进程 exit 后能被正确回收，后续还能再创建新的进程*/
    // All processes enter idle loop
    // 创建一个父进程没有等待的子进程
    if (fork() == 0) {
        printf("Child process (PID %d) created, parent is PID %d\n", getpid(), getppid());
        printf("Child will exit now...\n");
        exit();
    } else {
        printf("Parent (PID %d) exiting without waiting for child\n", getpid());
        exit();
    }
    
    // 测试可以创建新进程
    int newpid = fork();
    if (newpid == 0) {
        printf("New child process (PID %d) successfully created - PID slot reused!\n", getpid());
        exit();
    } else if (newpid > 0) {
        wait();
        printf("Orphan reclamation test PASSED - PID slots reusable\n");
    }
    while(1) {
        sleep(10);
    }
}
