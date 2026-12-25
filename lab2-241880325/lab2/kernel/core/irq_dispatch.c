#include "common.h"
#include "x86.h"
#include "device.h"

static void GProtectFaultHandle(struct TrapFrame *tf);
static void syscallHandle(struct TrapFrame *tf);
static void syscallWrite(struct TrapFrame *tf);
static void syscallNow(struct TrapFrame *tf);
static void timerHandle(struct TrapFrame *tf);
static void syscallZeroTimeTicks(struct TrapFrame *tf);
static void syscallGetTimeTicks(struct TrapFrame *tf);

void irqHandle(struct TrapFrame *tf) {
	switch(tf->irq) {
		case -1:
			if (tf->err_code != 0) {
				GProtectFaultHandle(tf);
			}
			break;
		case 0xd:
			GProtectFaultHandle(tf);
			break;
		case 0x20:
			timerHandle(tf);
			break;
		case 0x80:
			syscallHandle(tf);
			break;
		default:
			kprintf("Unhandled IRQ %x, ERR %x\n", tf->irq, tf->err_code);
			assert(0);
	}
}

static void GProtectFaultHandle(struct TrapFrame *tf){
	kprintf("\n--- General Protection Fault Caught by Kernel ---\n");
	kprintf("Application tried to access restricted memory or performed invalid operation.\n");
	kprintf("Trap Frame Info:\n");
	kprintf("  IRQ: %x, Error Code: %x\n", tf->irq, tf->err_code);
	kprintf("  EIP: %x, CS: %x, CPL: %d\n", tf->eip, tf->cs, tf->cs & 3);
	kprintf("  DS: %x, ES: %x, SS: %x\n", tf->ds, tf->es, tf->ss_user);
	
	if ((tf->cs & 3) == 3) {
		kprintf("Confirmed: Exception occurred in USER MODE (CPL 3).\n");
		kprintf("Segmentation protection is ACTIVE.\n");
	}

	kprintf("Halting system.\n");
	while(1);
}

// TODO 1: 实现 syscallHandle 系统调用分发函数
#define SYS_WRITE 0
#define SYS_NOW 2
#define SYS_ZERO_TIME_TICKS 3
#define SYS_GET_TIME_TICKS 4
static void syscallHandle(struct TrapFrame *tf) {
	// TODO: 在此实现系统调用分发代码
	switch (tf->eax) {
        case SYS_WRITE:
            syscallWrite(tf);
            break;
        case SYS_NOW:
            syscallNow(tf);
            break;
        case SYS_ZERO_TIME_TICKS:
            syscallZeroTimeTicks(tf);
            break;
        case SYS_GET_TIME_TICKS:
            syscallGetTimeTicks(tf);
            break;
        default:
            kprintf("Unknown syscall: %d\n", tf->eax);
            assert(0);
        }
}

// TODO 2: 实现 syscallWrite 写屏功能
static void syscallWrite(struct TrapFrame *tf) {
	// TODO: 在此实现写屏功能
    	uint32_t base = getSegBase(tf->ds);
    	uint32_t user_buf_vaddr = tf->ecx;
    	char *user_buf_phys = (char *)(base + user_buf_vaddr);
    	int len = tf->edx;
    	char *vga_base = (char *)0xB8000;
    	static int cursor = 0;
    	for (int i = 0; i < len; i++) {
    		char c = user_buf_phys[i];
        	if (c == '\n') {
            		cursor = (cursor / 80 + 1) * 80;
        	} else if (c == '\r') {
            		cursor = (cursor / 80) * 80;
        	} else if (c >= 0x20 && c < 0x7F) {
        		vga_base[cursor * 2] = c;
            		vga_base[cursor * 2 + 1] = 0x07;
            		cursor++;
            		if (cursor >= 80 * 25) cursor = 0;
        	}
    	}
}

// TODO 3: 实现 syscallNow 获取实时时钟
static void syscallNow(struct TrapFrame *tf){
	// TODO: 在此实现获取RTC时间代码
	 uint32_t base = getSegBase(tf->ds);
    
    	uint8_t *hh_ptr = (uint8_t *)(base + tf->ecx);
    	uint8_t *mm_ptr = (uint8_t *)(base + tf->edx);
    	uint8_t *ss_ptr = (uint8_t *)(base + tf->ebx);
    	
    	uint8_t bcd_hour = readRTC(0x04);
    	uint8_t bcd_min = readRTC(0x02);
    	uint8_t bcd_sec = readRTC(0x00);
    
    	*hh_ptr = ((bcd_hour >> 4) * 10) + (bcd_hour & 0x0F);
    	*mm_ptr = ((bcd_min >> 4) * 10) + (bcd_min & 0x0F);
    	*ss_ptr = ((bcd_sec >> 4) * 10) + (bcd_sec & 0x0F);
}

static int ticks = 0;
static int tickCount = 0;

// TODO 4: 实现 timerHandle 时钟中断处理
static void timerHandle(struct TrapFrame *tf) {
	// TODO: 在此实现时钟中断处理代码
	//kprintf("114514\n");
    	//outByte(0x20, 0x20); 
    	
    	ticks++;
    	tickCount++;
    	
    	if (tickCount >= 100) {
        	tickCount = 0;
    	}
}

static void syscallZeroTimeTicks(struct TrapFrame *tf) {
	// kprintf("Syscall: ZeroTimeTicks\n");
    ticks = 0;
}

static void syscallGetTimeTicks(struct TrapFrame *tf) {
    tf->eax = ticks;
}
