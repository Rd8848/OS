# Lab5: 文件系统

本实验在 Lab4 的基础上，实现FAT文件系统上的文件读操作：1）利用fat_tool工具构造一个格式化为FAT文件系统的磁盘镜像，并将bootloader，kernel.bin, app.bin和演示文本文件导入磁盘镜像文件系统的正确目录）；2）修改bootloader能够正确加载位于磁盘镜像中"/kernel.bin"（内核）；3）修改kernel，实现文件的open，read，close和exec（基于文件系统重构），idle进程通过exec加载"/bin/app.bin"（应用）；4）修改app，测试父子进程共享文件指针方式读文件"/data/test.txt"。

## 实验报告

请在实验报告中回答以下问题，并将答案写入 `[学号].pdf` 中：

1. Lab5 的构建流程中，`Makefile` 是如何使用 `fat_tool` 生成 `os.img` 的？`fat_tool` 主要完成了哪些工作？
2. `fat_tool create os.img` 是如何把一个普通文件初始化成 FAT12 磁盘镜像的？请结合代码说明它写入了哪些关键元数据。
3. 以 `fat_tool import os.img test.txt /data/test.txt` 为例，导入一个文件时，`fat_tool` 需要完成哪些步骤，才能让这个文件之后被找到并读出？
4. `fat_tool` 是如何在 FAT 表中分配和连接 cluster 的？请说明 FAT12 中 12-bit 表项的读写方式。
5. `fat_tool` 创建的目录项中，文件名、属性、起始簇号、文件大小这些字段分别有什么作用？它们后续如何支持 bootloader 或 kernel 读取文件？

## 注意事项
Bootloader 位于磁盘镜像的第一个扇区，BIOS 启动时只会加载这个 512 字节的扇区，并且最后两个字节必须是启动签名 `0x55AA`。因此 bootloader 实际可用空间最多约为 510 字节；在 Lab5 中，这部分空间还包含 `start.asm` 中的跳转指令、BPB 头部以及后续引导代码。

`bootloader/Makefile` 当前会先通过 `objcopy` 生成裸二进制，再使用 `dd` 将 `bootloader.bin` 补齐或截断到 512 字节，最后写入 `0x55AA` 启动签名。因此，构建完成后看到 `bootloader.bin` 正好是 512 字节，并不代表原始 bootloader 代码一定没有超出限制。如果补齐前的二进制已经超过 510 字节，后续步骤可能会截断代码，或者用启动签名覆盖第 510、511 字节处的指令，导致启动后卡死、重启、跳转异常或无法正确加载内核。

这个问题可能和 GCC 版本、交叉编译工具链以及优化结果有关。即使 C 源码相同，不同版本的 `gcc -m32 -Os` 或 `x86_64-elf-gcc` 生成的机器码大小也可能不同，从而让某些环境下可以通过、某些环境下超过限制。

建议在测试时执行以下检查：
1.  打开 `lab5/bootloader/Makefile`，在 `$(OBJCOPY)` 生成 `bootloader.bin` 的下一行加入大小检查。修改后对应位置应类似如下，注意每一条命令前面都必须是 Makefile 的 tab 缩进：
    ```make
    	$(OBJCOPY) -S -j .text -O binary bootloader.elf bootloader.bin
    	@test $$(wc -c < bootloader.bin) -le 510 || \
    	  (echo "ERROR: bootloader exceeds 510 bytes before boot signature"; exit 1)
    	dd if=bootloader.bin of=bootloader.bin bs=512 count=1 conv=notrunc,sync 2>/dev/null
    	/bin/bash -c 'echo -ne "\x55\xAA"' | dd of=bootloader.bin bs=1 count=2 seek=510 conv=notrunc 2>/dev/null
    ```
2.  每次修改 bootloader 后，重新执行：
    ```bash
    cd lab5/bootloader
    make clean
    make
    ```
3.  若需要进一步定位体积来源，可以使用 `size -A -d bootloader.elf` 或 `objdump -h bootloader.elf` 查看 `.text` 段大小。最终的 `bootloader.bin` 应为 512 字节且末尾包含 `0x55AA`，但这只能说明镜像格式正确，不能替代补齐前的大小检查。

## 项目结构
本实验涉及的核心文件树如下：
```text
.
├── fat_tool/                # 宿主机 FAT12 格式化与导入导出工具
│   ├── fat_tool.c           # 镜像操作核心逻辑
│   └── Makefile             # 工具编译脚本
├── bootloader/
│   ├── start.asm            # 引导入口，包含 FAT12 BPB 头部
│   └── boot.c               # 轻量级 FAT12 解析器，加载 KERNEL.BIN
├── kernel/
│   ├── core/
│   │   ├── fat.c            # 系统已打开文件表 (SOFT) 与文件系统驱动实现
│   │   └── proc.c           # 进程管理逻辑 (重构 fork/exec/exit)
│   └── include/
│       ├── fat.h            # 文件描述项与系统表结构体声明
│       └── proc.h           # PCB 定义 (包含指向 SOFT 的指针数组)
├── lib/
│   ├── myos.h               # 用户态库头文件 (声明 open/read/close)
│   └── syscall.c            # 系统调用封装与增强型 printf (%x/%c/%s)
├── app/
│   └── main.c               # 用户态验证程序 (共享/独立指针测试)
├── Makefile                 # 全局构建脚本 (集成 fat_tool 镜像构建)
└── test.txt                 # 测试源数据 (内容为 "A-Z" 的文本文件)
```

## 系统调用接口

| ID | 系统调用 | 功能描述 | 来源/变更 |
| :--- | :--- | :--- | :--- |
| 0 | `write` | 格式化输出字符串到 VGA 和串口 | Lab 2 |
| 1 | `now` | 获取 CMOS 实时时钟 | Lab 2 |
| 2 | `sleep` | 阻塞式休眠（单位：秒） | Lab 2 引入，Lab 3 重构 |
| 3 | `fork` | 克隆进程并同步增加文件引用计数 | Lab 3 引入，**Lab 5 修改** |
| 4 | `vfork` | 轻量级 Fork 并同步增加文件引用计数 | Lab 3 引入，**Lab 5 修改** |
| 5 | `exec` | 基于文件系统路径加载应用模块 | Lab 3 引入，**Lab 5 重构** |
| 6 | `exit` | 结束进程并自动关闭所有已打开文件 | Lab 3 引入，**Lab 5 修改** |
| 7 | `getpid` | 获取当前进程 ID | Lab 3 |
| 8 | `getppid` | 获取父进程 ID | Lab 3 |
| 9 | `wait` | 等待所有子进程结束并回收 | Lab 4 |
| 10 | `sem_init` | 创建信号量并返回索引 | Lab 4 |
| 11 | `sem_destroy` | 销毁指定索引的信号量 | Lab 4 |
| 12 | `sem_post` | 信号量 V 操作（FIFO 唤醒） | Lab 4 |
| 13 | `sem_wait` | 信号量 P 操作（FIFO 阻塞） | Lab 4 |
| 14 | `open` | 打开指定路径文件并返回描述符 | **Lab 5 新增** |
| 15 | `read` | 从文件描述符读取指定字节数据 | **Lab 5 新增** |
| 16 | `close` | 关闭指定的文件描述符 | **Lab 5 新增** |

## 核心设计与实现细节

### 1. FAT12 文件系统布局与磁盘镜像结构
磁盘采用标准的 1.44MB 软盘格式，总计 2880 个扇区。镜像文件结构如下：

| 扇区范围 | 长度 (扇区) | 描述 | 内容 / 功能 |
| :--- | :--- | :--- | :--- |
| 0 | 1 | 引导扇区 | 包含跳转指令、BPB (BIOS 参数块) 及引导代码 |
| 1 - 9 | 9 | FAT 表 1 | 记录数据簇的链接情况 (12-bit 格式) |
| 10 - 18 | 9 | FAT 表 2 | FAT 表 1 的备份 |
| 19 - 32 | 14 | 根目录区 | 存储根目录下的文件名、属性及首簇号 (224 个条目) |
| 33 - 2879 | 2847 | 数据区 | 存储实际的文件内容及子目录项 |

**磁盘镜像视觉分布图：**
```text
[ Boot (0) ][ FAT1 (1-9) ][ FAT2 (10-18) ][ RootDir (19-32) ][ Data (33-2879) ]
```

### 2. Bootloader 解析流程
由于空间限制（512 字节），Bootloader 采用精简实现：
1.  **BPB 对齐**：在 `start.asm` 中硬编码 FAT12 参数，确保 `dd` 写入后磁盘结构完整。
2.  **根目录搜索**：从第 19 扇区开始搜索 `KERNEL  BIN`（FAT 8.3 格式）。
3.  **簇链加载**：读取 FAT1 表追踪簇链接，循环调用 `readSect` 将所有数据加载至 `0x10000`。
4.  **跳转**：加载完成后，直接通过函数指针跳转到内核入口。

### 3. 系统已打开文件表 (SOFT) 与 FAT 预加载
内核引入了 **系统已打开文件表 (System Open File Table)**，实现了标准的 UNIX 共享文件指针语义：
*   **进程 FD 表**：`struct PCB` 中的 `fds` 数组存储指向系统表中文件描述项 (File Description) 的指针。
*   **共享 Offset**：`fork` 后的子进程与父进程指向同一个系统表项。若父进程读取数据导致 `curr_pos` 移动，子进程后续的读取将从更新后的位置开始。
*   **引用计数**：每个系统表项包含 `ref_count`，记录当前持有的进程数，仅当计数归零时才释放该项。
*   **FAT 预加载**：为了提升文件操作性能，内核在 `kEntry` 阶段调用 `fat_init()` 将完整的 FAT 表（9 个扇区）预加载至内核静态缓冲区。后续的簇链解析直接在内存中完成，消除了频繁的磁盘 FAT 扇区读取 IO。

### 4. 系统调用实现细节描述 (Lab 5)

#### 新增文件操作接口
*   **`sys_open(path)`**: 
    1.  解析路径，在 FAT12 文件系统中搜索对应文件的目录项。
    2.  在内核全局 **SOFT** 表中分配一个空闲项 `FileDescription`。
    3.  初始化该项：记录文件大小、起始簇号、当前簇号、并将 `curr_pos` 设为 0，`ref_count` 设为 1。
    4.  在当前进程的 FD 数组中建立映射并返回索引。
*   **`sys_read(fd, buf, count)`**: 
    1.  通过 FD 获取共享的 `FileDescription`。
    2.  根据 `curr_pos` 和簇大小计算物理扇区，分块读取数据到用户缓冲区。
    3.  自动追踪 FAT 簇链以跨越不连续的存储区域。
    4.  实时更新共享的 `curr_pos`。
*   **`sys_close(fd)`**: 
    1.  递减对应系统表项的 `ref_count`。
    2.  若引用计数归零，彻底释放该全局资源。
    3.  清理当前进程的 FD 槽位。

#### 修改后的进程管理接口
*   **`do_fork / do_vfork`**: 
    *   **改进**：子进程在复制时，会遍历父进程的所有 FD。
    *   **同步**：对每个非空的 `FileDescription` 执行 `ref_count++`。这保证了父子进程在 `fork` 后对同一个文件流拥有同步的视角。
*   **`do_exec(path)`**: 
    *   **改进**：在加载新应用镜像前，自动关闭当前进程持有的所有旧 FD，确保资源不随 `exec` 泄露（符合常规安全规范）。
*   **`do_exit()`**: 
    *   **改进**：进程退出时，内核会强制执行清理逻辑，自动关闭所有打开的文件，触发引用计数递减。

## 构建与运行

### 编译与镜像构建
本实验使用 `fat_tool` 自动化构建镜像：
1.  `./fat_tool create os.img`：格式化 1.44MB 镜像。
2.  `./fat_tool mkdir os.img /bin`：创建系统目录。
3.  `./fat_tool import ...`：将二进制文件和演示数据导入。
4.  `dd if=bootloader.bin of=os.img`：注入引导程序（保留/重置 BPB）。

**镜像内目录结构：**
```text
/
├── KERNEL.BIN      (内核二进制文件)
├── bin/
│   └── app.bin     (应用程序二进制文件)
└── data/
    └── test.txt    (包含 "A-Z" 的演示文本文件)
```

**快捷命令**：`make os.img`

### 运行
*   `make run`：在 QEMU 中启动。
*   使用 M 芯片 MacBook 的同学请注意：需要先修改 `Makefile` 中的运行相关配置，再执行 `make run`。

## 测试内容及验证结果
测试程序 `app/main.c` 演示了父子进程在两种场景下读取 `/data/test.txt` (内容为 "A-Z")：

1.  **共享文件指针测试**：
    *   **验证操作**：父进程打开文件并读取前 10 个字符 "ABCDEFGHIJ"，随后 `fork`。子进程接着读取 10 个字符。
    *   **预期结果**：子进程读到 "KLMNOPQRST"，证明父子进程共享了系统已打开文件表中的偏移量。
2.  **独立文件指针测试**：
    *   **验证操作**：父进程 `fork` 后，父子进程分别独立调用 `open` 打开同一个文件并读取 10 个字符。
    *   **预期结果**：父子进程均读到 "ABCDEFGHIJ"，证明每次 `open` 调用都分配了独立的系统已打开文件表项。

**实际输出**：
```text
--- Lab 5 File System Verification Suite ---

Testing Shared File Pointer with /data/test.txt:
Parent opened /data/test.txt (fd=0)
Parent read str: ABCDEFGHIJ (Expected: ABCDEFGHIJ)
Child read str: KLMNOPQRST (Expected: KLMNOPQRST)

Testing Independent File Pointers with /data/test.txt:
Child (independent) read str: ABCDEFGHIJ (Expected: ABCDEFGHIJ)
Parent (independent) read str: ABCDEFGHIJ (Expected: ABCDEFGHIJ)

--- Lab 5 Verification Complete ---
```
