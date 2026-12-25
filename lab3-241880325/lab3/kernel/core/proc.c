#include "proc.h"
#include "device.h"

struct PCB pcb[MAX_PCB];
struct PCB *current = NULL;

void schedule() {
    /* TODO 1: 实现逆向扫描策略
     * - 从pcb[MAX_PCB-1]向pcb[0]扫描
     * - 查找第一个RUNNABLE或RUNNING状态的进程
     * - 实现高PID优先的调度策略
     */
    struct PCB *next = NULL;
    /* TODO: 填写逆向扫描代码 */
    for (int i = MAX_PCB - 1; i >= 0; i--) {
        if (pcb[i].state == RUNNABLE || pcb[i].state == RUNNING) {
            next = &pcb[i];
            break;
        }
    }

    /* TODO 2: 上下文切换核心逻辑
     * - 若有进程切换：
     *   - 将当前进程state从RUNNING改为RUNNABLE
     *   - 设置next进程state为RUNNING
     *   - 更新current指针
     *   - 更新TSS.esp0指向新进程内核栈顶
     *   - 调用update_user_seg_base切换GDT基址
     */
    if (next != current) {
        /* TODO: 填写上下文切换代码 */
       	if (current && current->state == RUNNING) {
            current->state = RUNNABLE;
        }
        if (next) {
            next->state = RUNNING;
            current = next;
            extern TSS tss;
            tss.esp0 = (uint32_t)current->kstack + KSTACK_SIZE;
            update_user_seg_base(current->mem_base, current->mem_limit);
        }
    }
}

int do_fork() {
    /* TODO 1: 查找空闲PCB槽位
     * - 遍历pcb[1]到pcb[MAX_PCB-1]
     * - 找到第一个state==UNUSED的进程
     * - 若无空闲则返回-1
     */
    int child_idx = -1;
    /* TODO: 填写查找空闲槽位的代码 */
    for (int i = 1; i < MAX_PCB; i++) {
        if (pcb[i].state == UNUSED) {
            child_idx = i;
            break;
        }
    }
    
    if (child_idx == -1) return -1;

    struct PCB *child = &pcb[child_idx];
    struct PCB *parent = current;

    /* TODO 2: 复制128KB物理内存槽位
     * - 使用SLOT_SIZE循环拷贝
     * - 从父进程mem_base复制到子进程mem_base
     */
    uint8_t *src = (uint8_t *)parent->mem_base;
    uint8_t *dst = (uint8_t *)child->mem_base;
    /* TODO: 填写内存复制代码 */
    for (uint32_t i = 0; i < SLOT_SIZE; i++) {
        dst[i] = src[i];
    }
    /* TODO 3: 复制内核栈和TrapFrame
     * - 拷贝KSTACK_SIZE字节的内核栈
     * - 重新计算子进程tf相对于kstack的偏移
     */
    uint32_t offset = (uint32_t)parent->tf - (uint32_t)parent->kstack;
    /* TODO: 填写TrapFrame指针设置和内核栈复制代码 */
    for (uint32_t i = 0; i < KSTACK_SIZE; i++) {
        child->kstack[i] = parent->kstack[i];
    }
    child->tf = (struct TrapFrame *)((uint32_t)child->kstack + offset);
    /* TODO 4: 调整子进程TrapFrame
     * - 设置子进程eax=0（fork返回值：子进程返回0）
     * - 设置pid和ppid
     * - 设置state=RUNNABLE
     * - 设置vfork_count=0
     */
    /* TODO: 填写TrapFrame调整代码 */
    child->tf->eax = 0;
    child->pid = child_idx;
    child->ppid = parent->pid;
    child->state = RUNNABLE;
    child->vfork_count = 0;
    
    schedule();
    return child->pid;
}

int do_vfork() {
    /* TODO 1: 查找空闲PCB槽位（与fork相同） */
    int child_idx = -1;
    /* TODO: 填写查找空闲槽位的代码 */
    for (int i = 1; i < MAX_PCB; i++) {
        if (pcb[i].state == UNUSED) {
            child_idx = i;
            break;
        }
    }
    if (child_idx == -1) return -1;

    struct PCB *parent = current;

    /* TODO 2: 检查vfork并发控制
     * - 父进程vfork_count++
     * - 若vfork_count>1则失败回退，返回-1
     * - 确保同一时间父进程只有一个未exec的vfork子进程
     */
    /* TODO: 填写vfork并发控制代码 */
    parent->vfork_count++;
    if (parent->vfork_count > 1) {
        parent->vfork_count--;
        return -1;
    }
    struct PCB *child = &pcb[child_idx];

    /* TODO 3: 设置vfork特殊属性——共享内存
     * - 子进程mem_base临时指向父进程mem_base（区别于fork的独立拷贝）
     * - 子进程栈顶偏移VFORK_STACK_OFFSET(32KB)避免栈冲突
     */
    /* TODO: 填写mem_base和mem_limit设置 */
    child->mem_base = parent->mem_base;
    child->mem_limit = parent->mem_limit;
    /* TODO 4: 复制TrapFrame（与fork类似但内存共享）
     * - 拷贝内核栈
     * - 调整子进程esp_user
     * - 设置子进程eax=0
     */
    /* TODO: 填写TrapFrame复制代码 */
    uint32_t offset = (uint32_t)parent->tf - (uint32_t)parent->kstack;
    for (uint32_t i = 0; i < KSTACK_SIZE; i++) {
        child->kstack[i] = parent->kstack[i];
    }
    child->tf = (struct TrapFrame *)((uint32_t)child->kstack + offset);
    child->tf->eax = 0;
    child->tf->esp_user = parent->tf->esp_user - VFORK_STACK_OFFSET;

    /* TODO 5: vfork后续处理
     * - 设置子进程state=RUNNABLE
     * - 调用schedule()
     * - 返回子进程pid
     */
    /* TODO: 填写后续处理代码 */
    child->pid = child_idx;
    child->ppid = parent->pid;
    child->state = RUNNABLE;
    child->sleep_ticks = 0;
    
    schedule();
    return child->pid;
}

void do_exec(uint32_t sec, uint32_t num) {
    /* TODO 1: 恢复vfork子进程的独立内存空间
     * - 判断当前进程是否由vfork创建（mem_base != 正确基址）
     * - 若是，恢复到独立槽位
     * - 减少父进程的vfork_count
     */
    if (current->pid > 0) {
        uint32_t correct_base = 0x20000 + (current->pid - 1) * SLOT_SIZE;
        /* TODO: 填写内存基址恢复逻辑 */
        if (current->mem_base != correct_base) {
            for (int i = 0; i < MAX_PCB; i++) {
                if (pcb[i].pid == current->ppid) {
                    if (pcb[i].vfork_count > 0) {
                        pcb[i].vfork_count--;
                    }
                    break;
                }
            }
            current->mem_base = correct_base;
        }
    }

    /* TODO 2: 从磁盘加载程序
     * - 根据传入的sec和num参数
     * - 循环调用readSect从指定扇区读取
     * - 加载到当前进程mem_base地址
     */
    /* TODO: 填写磁盘加载代码 */
    for (uint32_t i = 0; i < num; i++) {
        readSect((uint8_t *)(current->mem_base + i * 512), sec + i);
    }
    /* TODO 3: 重置执行上下文
     * - eip重置为0（程序入口偏移）
     * - esp_user重置为槽位界限+1
     * - eax清零
     * - 更新GDT用户段基址
     */
    /* TODO: 填写执行上下文重置代码 */
    current->tf->eip = 0;
    current->tf->esp_user = current->mem_limit + 1;
    current->tf->eax = 0;
    update_user_seg_base(current->mem_base, current->mem_limit);
}

void do_exit() {
    /* TODO: 实现do_exit函数
     * - 将当前进程state设为UNUSED
     * - 直接触发schedule()进行调度
     * - 进程结束，槽位可被重新使用
     */
    /* TODO: 填写do_exit代码 */
    current->state = UNUSED;
    schedule();
}

void do_sleep(int ticks) {
    /* TODO: 实现do_sleep函数
     * - 设置当前进程sleep_ticks为传入的ticks值
     * - 设置state为BLOCKED
     * - 触发schedule()让出CPU
     */
    /* TODO: 填写do_sleep代码 */
    current->sleep_ticks = ticks;
    current->state = BLOCKED;
    schedule();
}

int do_getpid() {
    return current->pid;
}

int do_getppid() {
    return current->ppid;
}
