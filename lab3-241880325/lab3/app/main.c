#include "myos.h"

/* TODO 1: 添加全局变量用于测试fork/vfork的内存共享特性
 * - 定义一个全局变量（如计数器）
 * - 在fork/vfork后，父子进程分别修改该变量
 * - 通过输出观察值的变化，验证fork为独立内存、vfork为共享内存
 */
/* TODO: 定义全局变量 */
int global_counter = 100;

int main(void) {
	printf("User App Started. My PID: %d, PPID: %d\r\n", getpid(), getppid());
	
	// Test Fork Failure
	printf("Testing Fork Failure (exhausting slots)...\r\n");
	for (int i = 0; i < 6; i++) {
		int pid = fork();
		if (pid == 0) {
			// Child process
			int my_pid = getpid();
			printf("Child PID %d created. Sleeping...\r\n", my_pid);
			sleep(10); // Stay alive long enough to exhaust slots
			printf("Child PID %d exiting.\r\n", my_pid);
			exit();
		} else if (pid == -1) {
			printf("Fork failed as expected! (No more slots available)\r\n");
		} else {
			printf("Parent created child with PID %d\r\n", pid);
		}
	}

	// Test vfork (available if slots freed up, which they should be after 10s sleeps in children above expire)
	// We wait a bit to ensure some children exit
	sleep(12);

	printf("\r\nTesting vfork concurrency control...\r\n");
	int v1 = vfork();
	if (v1 == 0) {
		printf("vfork Child 1 (PID %d) created, sleeping before exec...\r\n", getpid());
		sleep(3);
		exec(129, 128);
	} else if (v1 > 0) {
		printf("Parent: Created vfork child 1 (PID %d), attempting vfork 2...\r\n", v1);
		int v2 = vfork();
		if (v2 == -1) {
			printf("Parent: vfork 2 failed as expected (Concurrency Control Works!)\r\n");
		} else if (v2 == 0) {
			printf("vfork Child 2 (PID %d) - ERROR: This should not happen!\r\n", getpid());
			exit();
		} else {
			printf("Parent: vfork 2 succeeded with PID %d - ERROR: Concurrency control failed!\r\n", v2);
		}
	}

	printf("Parent PID %d going into main loop.\r\n", getpid());

	/* TODO 2: 在main函数末尾的while循环之前添加上述测试代码
	 * - 先用fork测试，观察父子进程修改全局变量是否互不影响
	 * - 再用vfork测试，观察父子进程修改全局变量是否互相影响
	 */
	/* TODO: 填写fork/vfork共享特性测试代码 */

	while(1) {
		int h, m, s;
		now(&h, &m, &s);
		printf("Parent (PID %d) Time: %2d:%2d:%2d\r\n", getpid(), h, m, s);
		sleep(5);
	}
}
