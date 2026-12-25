# Lab 5 TODO Summary

| 文件 | Function | TODO 内容概括 |
|---|---|---|
| `lab5/app/main.c` | `main()` | 填写文件系统验证程序中的 `open`、`read`、`close` 调用，用于验证 `fork()` 后共享文件偏移，以及父子进程分别 `open()` 时的独立文件偏移。 |
| `lab5/bootloader/boot.c` | `bootMain()` | 按 FAT cluster 链读取 kernel 文件内容，将每个 cluster 对应的数据 sector 加载到内存，并根据 FAT12 表推进到下一个 cluster。 |
| `lab5/kernel/core/fat.c` | `fat_init()` | 初始化 FAT 缓存，将 FAT1 的各个 sector 预加载到 `fat_cache`。 |
| `lab5/kernel/core/fat.c` | `fat_open()` | 为当前进程分配空闲 fd slot，为系统全局 open file table 分配空闲项，并在找到目标文件后初始化对应的 `FileDescription`。 |
| `lab5/kernel/core/fat.c` | `fat_read()` | 根据当前文件偏移计算 sector 内偏移和本轮读取长度，读取对应数据 sector，将数据复制到用户缓冲区，推进共享文件偏移，并在跨 sector 时沿 FAT 链切换到下一个 cluster。 |
| `lab5/kernel/core/fat.c` | `fat_close()` | 关闭当前进程的 fd，减少共享 `FileDescription` 的引用计数，引用计数归零时释放全局 open file table 项，并清空当前进程 fd slot。 |
| `lab5/kernel/core/proc.c` | `do_fork()` | 复制父进程的 fd 指针到子进程，并为每个非空共享 `FileDescription` 增加引用计数。 |
| `lab5/kernel/core/proc.c` | `do_vfork()` | 复制父进程的 fd 指针到 vfork 子进程，并为每个非空共享 `FileDescription` 增加引用计数。 |
| `lab5/kernel/core/proc.c` | `do_exec()` | 在替换进程映像前关闭旧 fd，打开目标可执行文件，将文件内容读入 `current->mem_base`，再关闭该文件。 |
| `lab5/kernel/core/proc.c` | `do_exit()` | 进程退出时关闭当前进程所有打开的文件。 |
