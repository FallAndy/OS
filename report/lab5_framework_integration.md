# Lab 5 官方框架整合记录

## 1. 工作区与基准

- 正式工作区：`/home/fall/oslab/OS`
- 当前分支：`lab5`
- 整合基准提交：`cca5ca2`（Lab 4 已完成提交）
- 官方框架：`/home/fall/oslab/labcode-source/lab5/source/lab5_new`
- 指导书来源：当前分支未跟踪 `docs/`，因此本次只读参考 `/home/fall/oslab/archive/lab4/docs/course-guide/lab5/`

整合开始前工作区干净。Lab 4 归档和备用 Stash 均未修改。

## 2. 文件差异与整合方式

### 2.1 新增的 Lab 5 框架

- `code/kern/syscall/`：系统调用分发框架。
- `code/user/`：官方用户程序、用户态库和系统调用封装。
- `code/libs/rand.c`、`code/libs/unistd.h`：用户程序公共依赖和系统调用号。
- `code/tools/test_lab5.c`、`test_lab5.h`、`user.ld`：Lab 5 测试及用户程序链接脚本。
- `code/CMakeLists.txt`：官方辅助工程配置。
- 官方 Lab 5 `grade.sh` 和 `inject.py` 已替换 Lab 4 对应版本，测试断言和评分逻辑未修改。

### 2.2 合并的同名文件

- `code/Makefile`：项目名改为 Lab 5；加入用户程序编译、链接、二进制嵌入、`kern/syscall` 构建规则和 Lab 5 评分临时目录。保留现有 PMM、Buddy、SLUB、`SHUTDOWN_AFTER` 及本机可用的 `-kernel` QEMU 启动配置。
- `code/kern/libs/readline.c`：从原 `code/libs/` 移到官方的内核库目录，避免被链接进用户程序。
- `kern/mm/memlayout.h`、`mmu.h`、`pmm.h`：补充用户地址空间布局、`PDSIZE`、区间解除映射/回收/复制接口。
- `kern/mm/pmm.c`：保留现有物理内存初始化、Best-Fit 及页表实现，加入官方提供的 `unmap_range()` 和 `exit_range()`；`copy_range()` 保留为 Lab 5 练习标记。
- `kern/mm/vmm.h`、`vmm.c`：加入 `mm_count`、地址空间锁、用户 VMA 映射、用户内存检查和地址空间退出框架；`dup_mmap()` 保留为练习标记。
- `kern/process/proc.h`、`proc.c`：加入退出码、等待状态、父子/兄弟关系、页目录辅助函数和 Lab 5 生命周期接口；保留 Lab 4 已完成的 PCB、内核线程、调度与上下文切换实现。
- `kern/trap/trapentry.S`：合入官方提供的用户栈/内核栈 Trap 入口切换逻辑，保留已完成的 Lab 3 上下文恢复和统一入口实现；用户态返回所需的 Lab 5 更新仍保留为后续任务。
- `kern/trap/trap.h`、`trap.c`：采用官方 `tval` 命名，加入进程感知的 Trap 包装流程；用户态 ecall 分发仍保留为 Lab 5 练习标记。
- `kern/sync/sync.h`：加入官方地址空间锁接口，同时保留原中断开关接口。
- `libs/error.h`：补充 Lab 5 所需错误码。

未直接覆盖 `boot.ld`、`riscv.h`、`defs.h` 等文件：官方包中存在旧架构或旧工具链内容，当前版本已经过 RV64 与现有 QEMU 环境验证。`kernel.ld` 的差异仅为输入段书写方式，现有版本继续保留入口段优先顺序。

## 3. 已有实验成果保留情况

- Lab 2：`page_init()`、Best-Fit、Buddy System、SLUB 及其选择性构建配置仍在。
- Lab 3：Trap 保存/恢复、异常与时钟中断实现仍在，`SHUTDOWN_AFTER` 配置仍在。
- Lab 4：PCB、内核线程创建、调度、上下文切换和现有 VMM 基础实现仍在。
- Lab 4 归档中未提交的 `vmm.c` 注释改动没有重新带入当前工程。
- 官方框架中的空实现没有覆盖以上已完成功能。

## 4. 验证结果

### 4.1 用户程序构建链

执行：

```bash
cd /home/fall/oslab/OS/code
make print-USER_BINS
make obj/__user_badarg.out obj/__user_badsegment.out obj/__user_divzero.out \
     obj/__user_exit.out obj/__user_faultread.out \
     obj/__user_faultreadkernel.out obj/__user_forktest.out \
     obj/__user_forktree.out obj/__user_hello.out obj/__user_pgdir.out \
     obj/__user_softint.out obj/__user_spin.out obj/__user_testbss.out \
     obj/__user_waitkill.out obj/__user_yield.out
```

结果：成功识别并构建全部 15 个官方用户程序目标，`user/libs/` 和 `libs/` 依赖均编译、链接成功。`testbss.c` 的故意越界测试触发一条 `-Warray-bounds` 警告，但未影响目标生成。

### 4.2 完整构建

执行：

```bash
cd /home/fall/oslab/OS/code
make clean
make -j2
```

结果：Trap、内存管理、VMM、进程和调度等合并文件均通过编译；构建在 `kern/syscall/syscall.c` 停止。首个错误是 `sys_exit` 未声明，随后是 `sys_fork`、`sys_wait`、`sys_exec`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc`、`sys_pgdir` 未声明。

这些符号位于官方 `//lab5 function1 YOUR CODE` 区域，属于正式练习一，而不是路径、头文件或构建规则遗漏。本次未添加空函数或伪实现绕过错误，因此当前完整内核尚不能链接和运行。

## 5. 尚未实现的 Lab 5 功能

1. 系统调用与用户 ecall：`exception_handler()`、`syscall()` 和各 `sys_*` 处理函数。
2. 第一个用户进程与程序装载：更新 `alloc_proc()`、`kernel_thread()` 和 Trap 返回路径，实现 `user_main`、`kernel_execve`、`do_execve`、`load_icode` 等流程。
3. 进程复制：完成 `copy_range()`、`dup_mmap()`、`copy_mm()` 和用户态 `do_fork()` 语义。
4. 退出、等待和回收：完成 `do_exit()`、`do_wait()`、`do_kill()` 及父子进程资源回收。
5. COW Challenge 和双 GDB 调试尚未开始。

## 6. 遗留问题与下一步

- 当前构建失败是官方 Lab 5 练习占位所致；下一阶段应先完成系统调用分发模块，再继续用户进程装载。
- `RESTORE_ALL` 在真正返回用户态前还需按 Lab 5 约定维护 `sscratch` 中的内核栈指针，本次仅整合官方入口框架，没有提前完成该练习。
- `mm_unmap()`、`get_unmapped_area()`、`mm_brk()` 等官方头文件接口目前没有调用点，后续实现相关用户内存功能时再按指导书确认是否需要补全。
- 未执行 `git commit` 或 `git push`。

## 7. 后续状态更新：功能模块一

框架整合完成后，已继续实现用户态系统调用模块：`exception_handler()`、`syscall()` 以及九个 `sys_*` 包装函数均已完成并通过单独编译。框架中原先缺失的 `print_pgdir()` 也已补齐。当前完整链接只剩 `do_wait()`、`do_execve()`、`do_yield()` 和 `do_kill()` 四个后续模块符号未定义；详细过程见 `report/lab5_report.md`。

模块二完成后，`do_wait()`、`do_execve()`、ELF 装载、首次用户 Trap 返回路径均已实现。当前最终链接只剩模块四的 `do_yield()` 和 `do_kill()`，首次进入用户态尚未进行真实 QEMU 验证。

## 8. 最终状态说明（2026-12-09）

第 4～7 节保留框架整合当时的真实阶段记录，其中“尚未实现”和“未提交”不再代表最终工程状态。后续四个必做模块、双 GDB 分支任务和 COW Challenge 均已完成；默认、`COW_CHALLENGE=0` 与 `COW_CHALLENGE=1` 的官方评分最终均为 `130/130`，COW 内核与用户态专项测试均为 5/5 PASS。最终实现和问题修复见 `lab5_report.md`，COW 与 GDB 证据分别见 `lab5_cow_challenge.md` 和 `lab5_gdb_ecall_sret.md`。
