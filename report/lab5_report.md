# Lab 5 实验记录：用户进程与系统调用

## 基本信息

- 姓名：王帅
- 学号：2413995
- 实验分支：`lab5`
- 实验方式：个人独立完成
- 工程目录：`/home/fall/oslab/OS/code`

## 1. 功能模块一：用户态系统调用

### 1.1 任务与调用链

本模块负责建立用户程序进入内核的系统调用通路：

```text
用户库 syscall()
  -> a0 放系统调用号，a1～a5 放参数
  -> ecall
  -> __alltraps / SAVE_ALL
  -> exception_handler()
  -> syscall()
  -> sys_exit/sys_fork/.../sys_pgdir
  -> do_* 内核服务
  -> 返回值写入 trapframe.a0
  -> __trapret / sret
```

`exception_handler()` 识别 `CAUSE_USER_ECALL` 后将 `epc` 增加 4。RISC-V 的 `ecall` 是固定长度的 32 位指令，因此返回用户态后从下一条指令继续，不会重复执行同一系统调用。

### 1.2 系统调用分发

`syscall()` 从 `current->tf` 中读取现场：

- `a0`：系统调用号。
- `a1`～`a5`：最多五个参数。
- 返回值：重新写入 `a0`。

分发前同时检查系统调用号是否小于 `NUM_SYSCALLS`、对应表项是否非空。非法编号返回 `-E_INVAL`，不会越界访问分发表。

### 1.3 各处理函数

- `sys_exit()`：把退出码交给 `do_exit()`。
- `sys_fork()`：使用当前 TrapFrame 和用户栈指针调用 `do_fork()`。
- `sys_wait()`：把 PID 和退出状态地址交给 `do_wait()`；包装层不直接解引用用户指针。
- `sys_exec()`：按用户 ABI 传递名称、名称长度、二进制地址和大小，由 `do_execve()` 完成检查与装载。
- `sys_yield()`、`sys_kill()`：分别转交 `do_yield()` 和 `do_kill()`。
- `sys_getpid()`：返回当前 PCB 的 PID。
- `sys_putc()`：通过内核控制台 `cputchar()` 输出字符。
- `sys_pgdir()`：调用现有页表查看接口 `print_pgdir()`。

`do_wait()` 和 `do_execve()` 是用户指针检查及实际访问的责任边界。本阶段不直接读取这些用户地址，也没有用临时实现替代后续进程管理模块。

### 1.4 Pre/Post-Condition

进入 `exception_handler()` 前，Trap 入口已经把寄存器和 CSR 保存到有效 TrapFrame；进入 `syscall()` 前，`current` 和 `current->tf` 必须有效。处理完成后，可返回的系统调用结果位于 TrapFrame 的 `a0`，`epc` 指向 `ecall` 后一条指令，其他异常仍沿用原有处理路径。

### 1.5 修改文件

- `code/kern/trap/trap.c`：加入用户态 ecall 识别、`epc += 4` 和系统调用入口。
- `code/kern/syscall/syscall.c`：实现完整分发表、参数提取、非法编号处理和九个 `sys_*` 包装函数。
- `code/kern/mm/pmm.c`：补齐框架已声明但缺失的 `print_pgdir()`，按 Sv39 三级页表遍历当前 `satp` 指向的页表并合并连续映射输出。

### 1.6 编译与验证

模块编译命令：

```bash
make obj/kern/syscall/syscall.o obj/kern/trap/trap.o
```

结果：两个目标文件均编译成功。

完整构建命令：

```bash
make -j2
```

结果：全部源码和 15 个用户程序完成编译，最终链接停在以下尚未实现的后续模块入口：

```text
undefined reference to `do_wait'
undefined reference to `do_execve'
undefined reference to `do_yield'
undefined reference to `do_kill'
```

最初还发现 `print_pgdir()` 只有声明、没有定义，导致 `sys_pgdir()` 无法链接。本轮补齐 Sv39 页表输出实现后，该未定义符号已经消失。

官方 `test_lab5_syscall()` 会检查 `epc` 从 `0x1000` 推进到 `0x1004`、`SYS_getpid` 返回当前 PID，以及非法编号返回 `-E_INVAL`。由于官方测试注入后还会立即执行依赖上述四个后续函数的 Process Control 测试，当前工程无法完成最终链接，因此本阶段没有声称该运行测试已经通过。

## 2. 后续依赖

下一阶段仍需实现：

1. 第一个用户进程的创建、ELF 装载和用户态返回。
2. `do_wait()` 与程序执行替换 `do_execve()`。
3. 用户地址空间复制和完整 `do_fork()` 语义。
4. `do_exit()`、`do_yield()`、`do_kill()` 及进程回收。
5. 支持用户态返回的完整 `RESTORE_ALL`。

本阶段未修改官方测试，未执行 Git Commit 或 Push。

## 3. 功能模块二：创建并加载第一个用户进程

### 3.1 启动流程

本模块建立的执行链为：

```text
proc_init
  -> init_main
  -> kernel_thread(user_main)
  -> user_main
  -> KERNEL_EXECVE / KERNEL_EXECVE2
  -> kernel_execve
  -> do_execve
  -> load_icode
  -> __trapret
  -> RESTORE_ALL
  -> sret
  -> 用户程序入口
```

`init_main()` 创建 `user_main` 内核线程，并通过 `do_wait(0, NULL)` 等待和回收其子进程。默认构建选择官方 `exit` 用户程序；带 `TEST`、`TESTSTART` 和 `TESTSIZE` 的测试构建使用 `KERNEL_EXECVE2` 选择注入的用户镜像。

### 3.2 PCB 与父子关系

`alloc_proc()` 在 Lab 4 字段基础上补充初始化退出码、等待状态以及父子和兄弟指针。`kernel_thread()` 保留已验证的 Lab 4 TrapFrame/Context 构造方式。

`do_fork()` 本阶段没有实现用户地址空间复制，只把原来的全局链表登记替换为框架提供的 `set_links()`，确保 `init_main` 能通过 `cptr/optr/yptr` 找到 `user_main`。真正的 `copy_mm()`、`dup_mmap()` 和 `copy_range()` 仍留给模块三。

### 3.3 ELF 装载与地址空间

`load_icode()` 先完整检查 ELF，再分配资源。检查内容包括：

- ELF magic、类型、RISC-V 机器号和版本。
- ELF 头、程序头大小及程序头表边界。
- `p_filesz <= p_memsz`、文件区间不越界、虚拟地址不溢出。
- LOAD 段页内偏移一致、用户地址合法、权限组合合法。
- 入口位于一个可执行 LOAD 段中。

验证成功后创建新的 `mm_struct` 和 Sv39 根页表，按 LOAD 段权限建立 VMA。每个物理页先整体清零，再复制与文件区间重叠的字节，因此 BSS 和页内未初始化区域保持为零。页表权限由 ELF 的 R/W/X 标志转换，并额外设置 `PTE_U`。

用户栈 VMA 为 `[USTACKTOP - USTACKSIZE, USTACKTOP)`，预先分配栈顶四页。TrapFrame 的 `sp` 设置为 `USTACKTOP`，`epc` 设置为 ELF 入口，`sstatus` 清除 `SPP/SIE` 并设置 `SPIE`，使后续 `sret` 返回 U-mode。

`do_execve()` 采用事务式替换：先验证名称和二进制地址，在新地址空间中完成装载并切换页表；只有成功后才减少旧 `mm` 的引用计数并回收旧映像。装载失败时保留旧进程映像，并清理所有新分配的页表和物理页。

### 3.4 `kernel_execve()` 与 Trap 返回

内核线程没有现成的用户态异常返回现场。`kernel_execve()` 在 `do_execve()` 成功后，将 `sp` 指向当前进程内核栈顶部的 TrapFrame，并直接跳转 `__trapret`，复用统一 Trap 返回路径。

`RESTORE_ALL` 根据保存的 `sstatus.SPP` 区分返回目标：

- 返回 S-mode 时把 `sscratch` 保持为 0。
- 返回 U-mode 时把 TrapFrame 顶部，也就是进程内核栈顶，写入 `sscratch`，最后恢复用户 `sp`。

下一次用户 Trap 发生时，`SAVE_ALL` 可通过 `csrrw sp, sscratch, sp` 交换用户栈和内核栈，形成 U-mode/S-mode 双向闭环。

### 3.5 `do_wait()`

`do_wait()` 支持指定 PID 或 PID 为 0 的任意子进程等待。若子进程仍在运行，父进程进入 `PROC_SLEEPING/WT_CHILD` 并调用调度器；发现僵尸子进程后复制退出码、解除哈希表和进程树关系，再释放内核栈与 PCB。`code_store` 在使用前通过用户内存检查，实际写入使用 `copy_to_user()`。

本实现与后续 `do_exit()` 约定兼容：模块四需要在子进程进入僵尸态后唤醒等待中的父进程。本轮没有提前实现该退出逻辑。

### 3.6 发现的问题与修复

1. `pgdir_alloc_page()` 已在 `pmm.h` 声明，官方框架也提供了实现，但此前框架整合时遗漏，导致 ELF 装载代码链接失败。本轮补回“分配物理页并建立映射”的官方辅助逻辑。
2. 静态检查发现原 `exit_range()` 对中间页表是否为空的判断相反：遇到无效项会阻止回收，而存在非空页表时又可能保留错误状态。本轮改为先清理范围内空叶子页表，再扫描完整中间页表决定是否回收，保证 ELF 装载失败时不会泄漏页表页。
3. Lab 3 的 `RESTORE_ALL` 只适用于内核返回，用户返回后 `sscratch` 仍为 0，下一次用户 Trap 无法切换到内核栈。本轮按实际 36 个寄存器槽布局补充双模式处理。

### 3.7 编译和静态验证

独立编译：

```bash
make obj/kern/process/proc.o \
     obj/kern/trap/trapentry.o \
     obj/kern/mm/pmm.o
```

结果：全部成功。

完整构建已经编译所有内核源码和 15 个用户程序，并进入最终链接。模块二完成后只剩：

```text
undefined reference to `do_yield'
undefined reference to `do_kill'
```

这两个符号属于模块四，按本轮边界没有实现。实际生成的 `obj/__user_exit.out` 经 `riscv64-unknown-elf-readelf -h -l` 检查为 ELF64/RISC-V，入口为 `0x800020`；两个 LOAD 段的页内偏移、文件大小、内存大小和权限均满足装载器校验。

由于模块四符号使最终内核无法链接，本轮没有执行 QEMU，也没有声称已经实际进入用户态。首次 U-mode 运行仍需在后续模块完成后进行真实验证。

## 4. 当前后续依赖

- 模块三：`copy_range()`、`dup_mmap()`、`copy_mm()` 和完整用户进程 `fork()`。
- 模块四：`do_exit()`、`do_yield()`、`do_kill()`，以及退出时唤醒父进程。
- 完成上述模块后需执行真实 QEMU 启动、用户程序输出和官方评分测试。

本轮未修改官方测试、评分脚本或注入脚本，未执行 Git Commit 或 Push。

## 5. 功能模块三：复制用户进程

### 5.1 总体调用链

本模块完成：

```text
sys_fork
  -> do_fork
  -> copy_mm
  -> dup_mmap
  -> copy_range
```

`sys_fork()` 把当前 TrapFrame 和父进程用户栈指针传给 `do_fork()`。`do_fork()` 分配子进程 PCB 和内核栈，建立内存环境，再复制 TrapFrame、分配 PID、登记哈希表和父子关系，最后将子进程置为可运行。父进程获得子进程 PID；`copy_thread()` 将子进程 TrapFrame 中的 `a0` 设置为 0，因此子进程恢复执行后从 `fork()` 得到 0。

### 5.2 PCB、内核栈和执行现场

子进程拥有独立的 `proc_struct` 和内核栈。TrapFrame 被复制到子进程内核栈顶部，用户 `sp` 保持为系统调用发生时的用户栈地址，Context 的 `ra` 指向 `forkret`、`sp` 指向新的 TrapFrame。首次被调度时，子进程经 `forkret -> forkrets -> __trapret` 恢复复制得到的用户现场。

PID 分配、进程哈希表、全局进程链表和父子/兄弟关系更新均位于 `local_intr_save()` 保护的临界区内。只有 PCB、内核栈、地址空间和 TrapFrame 均准备成功后，子进程才加入管理结构并被唤醒，因此不会暴露半初始化进程。此前 Lab 4 的内核线程路径仍复用 `do_fork()`；当父进程没有用户 `mm` 时，子线程继续使用 `boot_pgdir_pa`。

### 5.3 共享与独立地址空间

`copy_mm()` 根据 `CLONE_VM` 区分两种语义：

- 指定 `CLONE_VM` 时，子进程共享父进程的 `mm_struct` 和页表根，并增加 `mm_count`。
- 普通 `fork()` 不带 `CLONE_VM`，因此创建新的 `mm_struct` 和 Sv39 根页表，调用 `dup_mmap()` 深拷贝用户地址空间，成功后将新页表物理地址写入 `proc->pgdir`。

独立复制失败时，依次通过 `exit_mmap()`、`put_pgdir()` 和 `mm_destroy()` 回收已经建立的用户映射、页表页、VMA 和内存描述符。共享路径只维护引用计数，不把共享 `mm_struct` 误当成独立映像。

### 5.4 VMA 与物理页面复制

`dup_mmap()` 按源 `mmap_list` 的顺序遍历每个 VMA，为目标地址空间创建新的 VMA 节点，保留地址范围和 `vm_flags`，随后调用 `copy_range()`。VMA 节点本身不共享；目标链表仍由 `insert_vma_struct()` 保持有序和无重叠。

`copy_range()` 按 4 KiB 页面检查源 Sv39 三级页表：

- 页表缺失或叶 PTE 无效时直接跳过，保持尚未分配页面形成的空洞。
- 普通复制时，为每个有效叶映射申请新物理页，复制完整一页内容，再以源页面的 U/R/W/X 权限建立目标映射。
- `share == true` 时复用源物理页，通过 `page_insert()` 增加引用计数；本模块普通 `fork()` 不使用该路径，也没有引入 COW。
- 目标页映射失败时，释放尚未移交给页表的物理页并返回真实错误；此前成功建立的映射由 `copy_mm()` 的统一失败清理路径回收。

因此普通 `fork()` 后父子虚拟地址布局和初始数据相同，但底层数据页不同，后续写入互不影响。

### 5.5 编译与验证

独立编译命令：

```bash
make obj/kern/process/proc.o \
     obj/kern/mm/vmm.o \
     obj/kern/mm/pmm.o
```

实际结果为三个目标文件全部编译成功，未出现模块三新增警告。

完整构建命令：

```bash
make -j2
```

内核和用户程序源码均完成编译，最终链接仍只报告：

```text
undefined reference to `do_kill'
undefined reference to `do_yield'
```

这两个函数属于模块四，本轮没有添加空实现绕过。`user/testbss.c` 的数组越界警告来自官方故障测试的预期构造，与模块三无关。

由于模块四尚未完成、最终内核不能链接，本轮没有执行 QEMU，也没有声称父子返回值、页面独立性和进程树行为已经通过动态测试。上述语义已通过真实调用路径和资源清理路径的静态核对，最终运行验证留待模块四完成后执行。

### 5.6 后续依赖

模块四仍需实现 `do_exit()`、`do_yield()` 和 `do_kill()`。完成后应运行 `forktest`、`forktree`、`waitkill` 等用户程序以及官方评分测试，动态验证父子返回值、用户页面独立性、退出等待和资源回收。

本轮未修改官方测试、评分脚本或注入脚本，未执行 Git Commit 或 Push。

## 6. 功能模块四：进程退出与其余系统调用

### 6.1 模块目标与生命周期闭环

本模块实现 `do_exit()`、`do_yield()` 和 `do_kill()`，并与已有的 `do_wait()`、Trap 返回检查和调度器组成完整闭环：

```text
用户 ecall
  -> syscall
  -> do_exit / do_yield / do_kill
  -> 僵尸态、重新调度或退出标记
  -> do_wait 最终回收内核栈和 PCB
```

### 6.2 `do_exit()`

`do_exit()` 首先拒绝 `idleproc` 和 `initproc` 进入普通退出流程。普通用户进程退出时，先把 `satp` 切换到永久内核页表并刷新 TLB，再清除当前进程的 `mm` 引用。只有 `mm_count` 减到 0 时，才依次调用 `exit_mmap()`、`put_pgdir()` 和 `mm_destroy()` 回收用户映射、页表和地址空间描述符。

完成用户资源回收后，在关中断临界区内保存退出码并将当前进程设为 `PROC_ZOMBIE`。如果父进程正以 `WT_CHILD` 睡眠，则将其唤醒；当前进程仍有子进程时，把子进程重新挂到 `initproc` 名下，并在必要时唤醒等待中的 `initproc`。退出进程自身的内核栈和 PCB 不在此处释放，而是保留到父进程执行 `do_wait()` 时最终回收。

最后调用 `schedule()` 切换到其他可运行进程。僵尸进程若意外再次恢复会触发 panic，防止返回已经失效的用户执行流。

### 6.3 `do_yield()` 与 `do_kill()`

`do_yield()` 设置 `current->need_resched = 1` 并返回 0。用户 Trap 返回路径检测该标志后调用现有调度器，因此不需要在系统调用内部复制调度算法或破坏 TrapFrame。

`do_kill()` 在关中断临界区内按 PID 查找目标。不存在或属于 `idleproc/initproc` 时返回 `-E_INVAL`；目标已进入退出流程或僵尸态时返回 `-E_KILLED`；正常目标只设置 `PF_EXITING`。若目标正处于带 `WT_INTERRUPTED` 的睡眠状态，则将其唤醒。目标下一次从用户 Trap 返回时由现有 `trap()` 检查 `PF_EXITING`，统一进入 `do_exit(-E_KILLED)`，因此 `do_kill()` 不会远程释放目标 PCB、内核栈或地址空间。

### 6.4 `do_wait()` 协同与重复唤醒修复

多子进程测试最初在第二个子进程退出时触发 `wakeup_proc()` 断言。原因是第一个子进程已经把等待中的父进程从 `PROC_SLEEPING` 改为 `PROC_RUNNABLE`，但父进程尚未得到 CPU 清除 `wait_state`；另一个子进程随后只检查 `WT_CHILD`，对已处于 RUNNABLE 的父进程重复唤醒。

修复后，父进程和 `initproc` 只有同时满足 `PROC_SLEEPING` 与 `WT_CHILD` 才会被唤醒；`do_kill()` 同样只唤醒真正处于可中断睡眠状态的目标。`forktest` 随后成功创建、退出并回收 32 个子进程。

### 6.5 时钟抢占与用户异常退出

首次 `spin` 测试中，子进程进入死循环后父进程再也无法运行。根因是 S 模式时钟中断只更新 `ticks`，没有设置当前进程的重新调度请求。修复后每次时钟中断为当前进程设置 `need_resched`，用户 Trap 返回路径执行调度，父进程可以继续运行并通过 `kill()` 终止子进程。

此前用户访问非法地址时，默认异常分支打印 TrapFrame 后返回原指令，造成重复异常和约 90 秒超时。现在未处理的用户异常统一调用 `do_exit(-E_KILLED)`；内核态未处理异常仍触发 panic，避免掩盖内核错误。

### 6.6 内存一致性与 SLOB 修复

`init_main()` 增加了实验要求的进程树、进程数量、空闲物理页和内核分配状态检查，并在全部通过后输出：

```text
init check memory pass.
```

`forktest` 初次通过功能逻辑后，空闲页断言仍失败。根因是官方简化 SLOB 会从 PMM 获取新页面，但释放所有对象后只把块放回 SLOB 链表，从不把完整空闲页还给 PMM。修复时限制空闲块只在同一物理页内合并；当一次 `kfree()` 使某页恢复为完整空闲页时，将其从 SLOB 链表解除并归还 PMM。修复后 32 个子进程退出后空闲页数量恢复，真实通过内存一致性断言。

另外，首次 QEMU 执行 `fork()` 时曾在 `lock_mm()` 中触发非对齐 AMO。根因是 `lock_t` 被定义为 1 字节 `bool`，而 `atomic.h` 使用 8 字节 `unsigned long` AMO。将锁对象改为同宽、自然对齐的 `unsigned long` 后问题消失。

### 6.7 构建及工具链兼容

Lab 5 官方评分期望默认输出 `default_pmm_manager`。当前构建因此恢复 First-Fit 为默认配置，同时保留 `PMM=best_fit` 和 `PMM=buddy` 以继续使用 Lab 2 已完成的扩展分配器。

当前新版 GCC 在 `-O2` 下会利用 C 语言除零属于未定义行为这一规则，把官方 `divzero.c` 的 `1 / zero` 优化成非 RISC-V DIV 行为并输出 0。本轮没有修改官方用户程序，只在 Makefile 中对 `user/divzero.c` 单独使用 `-O0`，确保实际执行 RISC-V `divw`；专项运行真实输出 `value is -1.`。

### 6.8 真实运行和评分结果

完整构建：

```bash
make -j2
```

成功生成 `code/bin/kernel` 和 `code/bin/ucore.img`。唯一编译警告来自官方 `user/testbss.c` 故意越界写入的故障测试。

默认 QEMU 运行真实输出包括：

```text
I am the parent. Forking the child...
I am the child.
waitpid 3 ok.
exit pass.
all user-mode processes have quit.
init check memory pass.
```

之后 `init_main()` 返回，`do_exit()` 按规格阻止关键 `initproc` 退出并进入监视器；这属于保护性终止，不是用户进程执行失败。

第一次官方评分的真实结果为 `35/130`。修复分配器默认配置、重复唤醒、时钟抢占、用户异常退出、SLOB 页回收、内存检查和 GCC 除零优化兼容问题后，再次执行未经修改评分逻辑的：

```bash
make grade
```

13 项测试 `badsegment`、`divzero`、`softint`、`faultread`、`faultreadkernel`、`hello`、`testbss`、`pgdir`、`yield`、`badarg`、`exit`、`spin`、`forktest` 的 result 和 output 均为 OK，最终真实结果：

```text
Total Score: 130/130
```

至此 Lab 5 四个必做模块已经形成可运行闭环。后续独立任务又完成了 COW Challenge 和双 GDB 调试；本段保留的是必做阶段的历史测试记录，其中“未执行 Git Commit 或 Push”仅描述当时阶段，不代表最终交付状态。

## 7. 整体逻辑、Prompt 设计与操作系统原理

### 7.1 本实验的整体逻辑线

Lab 5 按“进入内核—建立用户进程—复制用户进程—结束并回收”的顺序形成闭环。用户程序先通过 `ecall` 和统一 Trap 入口进入系统调用分发层；内核再解析 ELF、建立用户地址空间和 TrapFrame，通过 `sret` 第一次进入 U-mode；`fork()` 复制 PCB、执行现场、VMA 和物理页，使父子进程能够独立运行；最后由 `exit()`、`wait()`、`kill()`、调度器和异常返回路径共同完成状态转换与资源回收。

四个模块不是彼此独立的函数集合。系统调用层只负责 ABI 转换，真正的进程语义由 `do_*` 完成；用户态返回依赖 TrapFrame、`sscratch` 和页表已经正确建立；进程复制依赖 VMA、页表映射和物理页引用计数；退出流程则必须与父子关系、等待队列和调度时机一致。

### 7.2 练习 Spec 与 Prompt 的组织方法

每个 Prompt 都按 `[RELY]`、`[GUARANTEE]` 和 `[SPECIFICATION]` 描述任务：`RELY` 限定可使用的真实接口与数据结构，防止套用其他版本 uCore；`GUARANTEE` 固定必须存在的函数、可观察行为和不能破坏的历史功能；`SPECIFICATION` 再用 Pre-Condition、Post-Condition、正常路径、失败路径和验证命令约束实现。

系统调用 Prompt 重点规定寄存器 ABI、非法编号和用户指针边界；ELF 装载 Prompt 重点规定文件范围、段权限、用户页表和 U-mode 返回状态；进程复制 Prompt 重点规定父子返回值、深拷贝/共享语义及失败回滚；退出模块 Prompt 重点规定僵尸态、父进程唤醒、孤儿收养和最终回收责任。完整原始 Prompt 保存在 `report/prompt.md`。

### 7.3 AI 协作中出现的真实问题

实现过程中出现并实际修复的问题包括：遗漏 `pgdir_alloc_page()` 导致链接失败；Lab 3 版 `RESTORE_ALL` 无法支持用户态返回；`lock_t` 与 AMO 宽度不一致导致非对齐异常；多个子进程退出时重复唤醒父进程；时钟中断未设置 `need_resched` 导致 `spin` 无法抢占；未处理的用户异常重复返回原指令；SLOB 完整空闲页未归还 PMM；新版 GCC 在 `-O2` 下依据 C 除零未定义行为优化掉预期的 RISC-V `divw`。这些问题均通过真实构建、QEMU 输出或官方测试暴露，而不是仅依据静态推测修改。

### 7.4 重要知识点及其与 OS 原理的联系

- **系统调用与普通函数调用：** 两者都遵循参数和返回值约定，但系统调用通过 `ecall` 触发特权级切换，需要保存完整 Trap 上下文、校验用户指针并由 `sret` 返回；普通函数调用只在同一地址空间和特权级内按 ABI 保存必要寄存器。
- **进程上下文与地址空间：** `proc_struct/context/trapframe` 描述调度和用户执行现场，`mm_struct/VMA/页表` 描述进程可见内存。上下文切换决定“由谁执行”，页表切换决定“执行时看到哪套地址空间”，二者相关但不能互相替代。
- **ELF 装载与需求分页：** 本实验把嵌入内核镜像的 ELF LOAD 段立即复制到新分配页面，并预先分配部分用户栈；通用操作系统通常从文件系统按需装页。本实验方式实现简单、适合尚无完整文件系统和缺页换入机制的阶段，但会提前占用物理页。
- **`fork()` 深拷贝与 COW：** 必做实现立即为子进程复制每个有效用户页，语义直接但时间和内存开销与地址空间大小成正比；COW 会先共享只读页，发生写缺页时才复制，效率更高但需要页故障、权限和并发状态机协同。
- **僵尸进程与资源分层回收：** `do_exit()` 立即回收用户地址空间，但保留 PID、退出码、PCB 和内核栈；`do_wait()` 读取退出信息后完成最终释放。这与 OS 原理中“退出与收尸分离”一致，避免父进程丢失子进程退出状态。
- **中断关闭与同步：** `local_intr_save/restore` 在单核实验环境中保护进程链表、哈希表和父子关系更新，防止时钟中断在半更新状态下触发调度；它不等价于多核锁，多核系统仍需要原子操作、自旋锁或更高层同步原语处理其他 CPU 的并发访问。

### 7.5 原理中重要但本实验尚未覆盖的内容

本实验尚未实现真正的按需分页、页面换入换出、ASID 与细粒度 TLB shootdown、多核进程表并发、信号机制、完整权限模型和文件系统按需装载。COW 已作为扩展完成，但只验证了单 Hart 情况，尚未覆盖 SMP 原子引用计数、远程 TLB shootdown 及真实并发竞态。必做部分也没有实现进程组、会话、孤儿进程通知或可抢占内核；当前调度与同步模型仍是为后续实验提供基础的单核简化实现。

### 7.6 扩展任务状态

指导书中的 COW Challenge 最初在独立 `lab5-cow` 分支完成，随后已快进合并到最终 `lab5`：普通 fork 共享物理页，原可写映射使用 RSW 位标记 COW，Store Page Fault 按引用计数执行复制或原地升级；内核级 PFN/refcount 测试和用户态 Trap/TLB 测试均通过。Dirty COW 部分采用安全状态模型分析，明确没有在当前 ucore 或宿主机复现真实 CVE。完整记录见 [Lab 5 COW Challenge 报告](./lab5_cow_challenge.md)。双 GDB 系统调用分支任务也已经完成，完整记录见 [Lab 5 双 GDB 调试报告](./lab5_gdb_ecall_sret.md)。两项扩展完成后官方评分仍为 130/130。

## 8. 分支任务：双 GDB 调试 ecall 与 sret

本次选择 `exit` 用户程序第一次 `SYS_putc('I')` 作为观察对象。用户态 `ecall` 地址为 `0x800102`，真实寄存器为 `a0=30`、`a1=0x49`。执行后 `scause=8`、`sepc=0x800102`，控制流进入 `stvec=0xffffffffc0200d6c`。内核把 TrapFrame 的 `epc` 推进到 `0x800106`，系统调用返回值写回 `a0=0`。

在 `0xffffffffc0200e38` 执行 `sret` 前，Guest GDB 读取到 `sepc=0x800106`、`sscratch=0xffffffffc04a2000`；Host GDB 在 `helper_sret()` 中观察到 `priv` 从 1 变为 0，返回 PC 为 `0x800106`。Guest GDB 随后也实际停在该用户地址，证明 U-mode → S-mode → U-mode 闭环成立。

独立报告、复现脚本和原始日志位于：

- [完整双 GDB 报告](./lab5_gdb_ecall_sret.md)
- [`host_dual.gdb`](./lab5_gdb/host_dual.gdb)
- [`guest_dual.gdb`](./lab5_gdb/guest_dual.gdb)
- [`host_gdb.log`](./lab5_gdb/host_gdb.log)
- [`guest_gdb.log`](./lab5_gdb/guest_gdb.log)

## 9. 扩展任务：Copy on Write Challenge

本次在 `lab5-cow` 分支将普通 fork 的立即页面复制升级为 COW。父子进程初始共享物理页；原本可写的映射清除 `PTE_W` 并设置 `PTE_COW`，任一方首次写入时触发 Store Page Fault。多引用页面分配新页并复制，单引用页面直接原地恢复写权限；原本只读的 ELF 页面永远不会被 COW 处理赋予写权限。

内核专项测试真实观察到 fork 后父子映射 `ppn=804ad`、`ref=2`，并验证拆分、单引用升级、只读拒写和分配失败回滚。用户态 `cowtest` 真实经过活动页表、Store Page Fault、Trap 返回和 TLB 刷新，五组测试全部 PASS。未经修改的官方 `make grade` 仍为：

```text
Total Score: 130/130
```

Dirty COW 的 Linux 竞态依赖当前教学内核并不具备的文件私有映射、GUP 强制写、页缓存失效及多执行流竞争机制，因此本实验只运行纯软件不变量模型，未在宿主机执行漏洞利用，也未在内核保留故意漏洞。

详细设计、状态机、测试命令、真实输出、性能分析和用户程序预加载思考题见：

- [Lab 5 COW Challenge 完整报告](./lab5_cow_challenge.md)
- [COW 安全状态模型](./cow_state_model.py)

## 10. 最终交付复验（2026-12-09）

最终提交前重新执行了全部要求，而不是沿用历史结论：

```bash
make clean
make -j2
make grade

make clean
make COW_CHALLENGE=0 grade

make clean
make COW_CHALLENGE=1 grade

make clean
make COW_CHALLENGE=1 COW_TEST=1 build-cowtest
make COW_CHALLENGE=1 COW_TEST=1 qemu
python3 report/cow_state_model.py
```

默认模式、关闭 COW 的深拷贝模式和显式开启 COW 的模式最终均由未经修改的官方评分流程得到 `Total Score: 130/130`。COW 专项测试再次得到内核 5/5、用户态 5/5，并输出 `init check memory pass.`；状态模型输出错误模型隔离断言被触发、修正模型三项不变量通过。

本轮还复现了官方 `grade.sh` 的偶发串口采集抖动：关闭 COW 时首轮随机缺失 `yield`，开启 COW 时三轮分别随机缺失 `spin`、`softint`、`faultread`，每次只有该项目整段业务输出缺失，其他项目均通过。脚本对每个以 `-S -gdb tcp::1234` 启动的 QEMU 只固定等待 1 秒，GDB 错误被重定向到 `/dev/null`，随后无条件结束 QEMU；在 WSL 启动较慢时会出现 GDB 尚未成功接管便被终止的竞态。检查时端口 1234 空闲且无残留 QEMU；按原命令重跑后两种模式均完整通过。因此该现象被记录为评分器时序抖动，没有修改官方测试、断言或等待时间，也没有将失败记录伪装为成功。
