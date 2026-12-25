#include "common.h"
#include "x86.h"
#include "device.h"
#include "proc.h"
#include "syscall.h"
#include "fat.h"

void initTimer();

static void idle_write(const char *s) {
	int len = 0;
	while(s[len]) len++;
	asm volatile("int $0x80" : : "a"(SYS_WRITE), "b"(s), "c"(len));
}

static inline int idle_fork() {
	int ret;
	asm volatile("int $0x80" : "=a"(ret) : "a"(SYS_FORK));
	return ret;
}

static inline int idle_vfork() {
	int ret;
	asm volatile("int $0x80" : "=a"(ret) : "a"(SYS_VFORK));
	return ret;
}

static inline int idle_exec(const char *path) {
	int ret;
	asm volatile("int $0x80" : "=a"(ret) : "a"(SYS_EXEC), "b"(path));
	return ret;
}

void idle_main() {
	idle_write("Idle process (PID 0) started.\r\n");
	if (idle_vfork() == 0) {
		idle_write("Child process (PID 1) starting exec...\r\n");
		idle_exec("/bin/app.bin");
	}
	while(1);
}

void kEntry(void) {
	// Disable interrupts during init
	initSerial();
	initIdt(); 
	initIntr(); 
	initTimer();
	initSeg(); 
	initVga(); 
	fat_init();

	kprintf("Kernel initialized.\n");

	// Initialize PCBs
	for (int i = 0; i < MAX_PCB; i++) {
		pcb[i].state = UNUSED;
		pcb[i].pid = i;
		pcb[i].ppid = -1;
		pcb[i].mem_limit = SEG_LIMIT;
		if (i == 0) pcb[i].mem_base = 0;
		else pcb[i].mem_base = 0x20000 + (i-1) * SLOT_SIZE;
	}

	// Setup Idle process (pcb[0])
	struct PCB *p = &pcb[0];
	p->state = RUNNING;
	current = p;
	
	// Construct initial TrapFrame on kstack
	p->tf = (struct TrapFrame *)((uint32_t)p->kstack + KSTACK_SIZE - sizeof(struct TrapFrame));
	p->tf->cs = USEL(SEG_UCODE);
	p->tf->ds = p->tf->es = p->tf->fs = p->tf->gs = USEL(SEG_UDATA);
	p->tf->ss_user = USEL(SEG_UDATA);
	p->tf->esp_user = SEG_LIMIT; // Top of Slot 0
	p->tf->eip = (uint32_t)idle_main;
	p->tf->eflags = 0x202; // IF=1

	kprintf("Entering user space (Idle)...\n");
	
	extern TSS tss;
	tss.esp0 = (uint32_t)p->kstack + KSTACK_SIZE;

	asm volatile(
		"movl %0, %%esp\n"
		"popal\n"
		"popl %%gs\n"
		"popl %%fs\n"
		"popl %%es\n"
		"popl %%ds\n"
		"addl $8, %%esp\n"
		"iret"
		: : "r"(p->tf) : "memory"
	);

	while(1);
	assert(0);
}
