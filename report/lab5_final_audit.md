# Lab 5 必做功能最终审查

## 1. 已实现的必做功能清单

审查对象为 `/home/fall/oslab/OS` 的 `lab5` 分支。对照本地指导书 `lab5_2_1_exercises.html`、实际头文件和调用路径，四个必做模块均已有真实实现：

1. **用户态系统调用：** `exception_handler()` 识别 `CAUSE_USER_ECALL` 并推进 `epc`；`syscall()` 从 TrapFrame 的 `a0`、`a1`～`a5` 读取编号和参数，通过有边界检查的分发表调用九个 `sys_*` 入口，并把返回值写回 `a0`。
2. **创建并加载第一个用户进程：** `init_main()`、`user_main()`、`kernel_execve()`、`do_execve()`、`load_icode()`、`do_wait()`、支持用户态返回的 `RESTORE_ALL` 均已实现。ELF 头、程序头、文件范围、用户地址、段权限和入口地址均在分配新地址空间前检查。
3. **复制用户进程：** `do_fork()`、`copy_mm()`、`dup_mmap()`、`copy_range()` 已实现。普通 `fork()` 深拷贝 VMA 和有效用户页；`CLONE_VM` 路径共享 `mm_struct` 并增加引用计数；子进程 TrapFrame 的 `a0` 被置为 0。
4. **退出与其余进程控制：** `do_exit()`、`do_yield()`、`do_kill()` 已实现，并与 `do_wait()`、时钟中断、Trap 返回时的 `PF_EXITING/need_resched` 检查组成完整生命周期闭环。

未发现以空函数、固定返回值或硬编码评分文本冒充上述必做实现的情况。

## 2. 官方测试结果

### 2.1 官方文件完整性

当前文件与 `/home/fall/oslab/labcode-source/lab5/source/lab5_new/tools/` 中的官方原件逐字节 SHA-256 一致：

- `grade.sh`：`a23381232a8231db5974a3d3b6910da912c2a21cb508019476e06534cef38ee9`
- `inject.py`：`6ff9a71187a3167880201a416c4c0ec59a91f696d5e1827f86c195087fd4b893`
- `test_lab5.c`：`c2893891c97e5ef0995c8cead8d15885975e677b8e2e290e4f700b14541de4c7`
- `test_lab5.h`：`2ba6e78271d2badb8721c9706eaca2410b828086f02a5c29388ac5104bea0c1c`

因此本轮没有修改官方测试断言、注入逻辑或评分标准。

### 2.2 干净构建和评分

实际执行：

```bash
cd /home/fall/oslab/OS/code
make clean
make -j2
make grade
```

非登录 shell 的首次尝试因没有加载交叉工具链 PATH，在编译开始前以 `riscv64-unknown-elf-gcc: not found` 终止；随后在加载相同用户环境的 WSL 登录 shell 中重新执行上述三条命令。重新执行成功生成内核和用户程序，13 项测试的 result/output 均为 `OK`：

`badsegment`、`divzero`、`softint`、`faultread`、`faultreadkernel`、`hello`、`testbss`、`pgdir`、`yield`、`badarg`、`exit`、`spin`、`forktest`。

真实最终成绩：

```text
Total Score: 130/130
```

唯一构建警告来自官方 `user/testbss.c` 主动越过静态数组边界的故障测试，不是内核实现产生的警告。

## 3. 历史功能兼容性检查

每次改变编译宏前均执行 `make clean`，避免复用旧目标文件。各模式均真实编译并在 QEMU 4.1.1 + OpenSBI v0.4 环境中启动：

| 模式 | 命令要点 | 实际结果 |
| --- | --- | --- |
| First-Fit（默认） | `make -j2 && timeout 15s make qemu` | 输出 `default_pmm_manager`、`check_alloc_page() succeeded!`、`exit pass.`、`init check memory pass.` |
| Best-Fit | `make PMM=best_fit -j2` 后限时 QEMU | 输出 `best_fit_pmm_manager`，页面检查、用户进程退出和内存检查均通过 |
| Buddy | `make PMM=buddy -j2` 后限时 QEMU | Buddy 7 类独立测试全部 PASS，随后 Lab 5 用户进程流程通过 |
| SLUB | `make SLUB_CHALLENGE=1 -j2` 后限时 QEMU | SLUB 7 类独立测试全部 PASS，随后 Lab 5 用户进程流程通过 |

限时 QEMU 最终由 `timeout` 发送 SIGTERM，因内核已经进入等待输入的 `K>` 监视器；该退出码不代表功能失败。测试后已再次 `make clean && make -j2`，最终构建恢复为默认 First-Fit，未遗留 Buddy/SLUB 编译宏。

Lab 2 的 Best-Fit、Buddy、SLUB 源码仍保留；Lab 3 的 Trap/时钟路径和 Lab 4 的 VMM、PCB、调度与上下文切换仍被 Lab 5 实际调用，并通过上述用户态流程验证。

## 4. 内存与进程管理审查

### 4.1 系统调用与非法参数

- 系统调用号在访问分发表前检查上界和空表项，非法编号返回 `-E_INVAL`。
- `do_execve()` 检查空指针、长度、整数溢出、用户地址可读性和 ELF 文件边界；新映像装载失败时保留旧地址空间。
- `do_wait()` 在写退出码前检查目标用户地址可写，并通过 `copy_to_user()` 完成实际写入。
- `user_mem_check()` 使用 `USER_ACCESS(start, end)`；该宏同时要求 `start < end`，因此 `addr + len` 回绕会被拒绝。

### 4.2 ELF、页表和 U-mode/S-mode

`load_icode()` 只接受 RISC-V ELF64 可执行文件，验证 LOAD 段文件大小、内存大小、页内偏移、用户地址和 R/W/X 组合；每个新页先清零再复制文件内容，BSS 保持为零。TrapFrame 设置用户入口和栈顶，清除 `SSTATUS_SPP/SIE` 并设置 `SPIE`。

`RESTORE_ALL` 在恢复通用寄存器前恢复 `sstatus/sepc`，根据 `SPP` 决定 `sscratch` 保存内核栈顶还是保持 0，并最后恢复 `sp`。`SAVE_ALL`、`__alltraps`、`__trapret` 与该布局对应，实际通过全部用户程序的 ecall、异常和返回路径。

### 4.3 fork、权限与引用计数

普通 `fork()` 为目标地址空间创建独立根页表，逐 VMA 复制映射。`copy_range()` 只处理有效叶 PTE，保留 U/R/W/X 权限；新页由 `page_insert()` 建立映射并增加引用计数，失败时释放尚未接管的页面。共享路径由 `page_insert()` 增加源页引用计数。目标构造失败时，`copy_mm()` 统一回收已建立映射、页表、VMA 和 `mm_struct`。

### 4.4 exit、wait、kill 与资源回收

`do_exit()` 先切回永久内核页表再减少 `mm_count`，最后一个引用负责释放用户映射、页表根和 VMA；PCB 与内核栈保留到父进程 `do_wait()` 收尸。父进程仅在 `PROC_SLEEPING + WT_CHILD` 时唤醒，避免多子进程重复唤醒。孤儿被重新挂到 `initproc`。`do_kill()` 只设置 `PF_EXITING`，不远程释放目标资源；目标在安全的 Trap 返回路径调用 `do_exit()`。

### 4.5 `init check memory pass.` 的真实含义

该文本只在以下断言全部成立后输出：`initproc` 无子进程、系统中只剩 `idleproc/initproc`、进程链表结构正确、`nr_free_pages()` 恢复到创建用户进程前的值、`kallocated()` 恢复到初始值。

其中 `nr_free_pages()` 是实际的 PMM 空闲页计数，能够发现本次曾出现的 SLOB 页面未归还问题；但当前老师官方 `kmalloc.c` 中 `slob_allocated()` 固定返回 0，因此 `kallocated()` 这一项本身不能检测对象级泄漏。本轮没有擅自改变官方 SLOB 统计接口，故不能把这条输出解释为覆盖所有小对象泄漏的完备证明。

### 4.6 退出后的 panic

默认 `exit` 用户程序及其子进程已经退出并被回收后，`init_main()` 打印 `all user-mode processes have quit.` 和 `init check memory pass.`，随后返回。`kernel_thread_entry` 会把返回值交给 `do_exit()`，而 `do_exit()` 明确禁止关键 `initproc` 退出，因此触发：

```text
idleproc or initproc cannot exit.
```

该 panic 是关键内核进程保护路径，不是用户程序、评分测试或资源回收失败；它发生在成功判定之后，随后进入可交互 Kernel Debug Monitor。

## 5. 特殊兼容性修改的解释

### 5.1 `divzero.c` 的 `-O0`

C 语言整数除零属于未定义行为。新版 GCC 在全局 `-O2` 下可以根据该前提删除或改写官方 `1 / zero` 表达式，使测试不再真实执行 RISC-V DIV 指令。Makefile 只把 `user/divzero.c` 从普通用户程序源集合中排除后，以同样的用户编译参数追加 `-O0` 单独编译；其余内核和用户程序仍保持 `-O2`。

该修改的影响范围仅为 `divzero` 故障测试目标，目的在于让硬件规定的 RISC-V 除零结果 `-1` 被实际执行和观察，而不是改变内核异常语义或官方预期输出。

### 5.2 默认分配器和可选模式

Lab 5 官方评分预期默认 First-Fit，因此 `PMM ?= default`。Best-Fit 和 Buddy 通过显式 `PMM=` 选择，SLUB 通过 `SLUB_CHALLENGE=1` 启用；默认配置没有把扩展测试注入评分流程。

## 6. 实验报告及提交要求检查

- `report/lab5_report.md` 已覆盖四个模块、调用链、真实 Bug、构建、QEMU 和 130/130 结果；本轮补充了整体逻辑、Prompt/Spec 组织、OS 原理对应关系及未覆盖知识点。
- `report/lab5_framework_integration.md` 保留框架整合、初始失败和后续状态更新。
- `report/prompt.md` 已清除 Lab 4 Prompt，仅保留并按编号排列 Lab 5 Prompt 1～11；本次最终验收 Prompt 亦完整归档。
- 指导书要求保留的 `lab5` 注释仍在；已完成位置的 `YOUR CODE` 已替换为确认学号 `2413995`。最终扫描未发现 Lab 5 必做位置遗留 `YOUR CODE`。
- `.gitignore` 排除 `/code/bin/` 和 `/code/obj/`，构建产物未出现在 Git 状态中。
- 当前 `tools/grade.sh`、`tools/inject.py`、`tools/test_lab5.c/.h` 虽相对 Lab 4 分支显示为新增或修改，但与老师 Lab 5 原始框架完全一致，属于 Lab 5 必需交付文件，不是篡改。

## 7. 发现的问题与实际修复

本轮没有发现需要修改已经通过测试的 Trap、ELF、fork、exit、wait、kill 或内存分配核心逻辑的确凿错误。按最小修改原则，只完成以下提交规范和文档修订：

1. 将五处已完成 Lab 5 练习注释中的 `YOUR CODE` 替换为学号 `2413995`，保留 `lab5 function*` 标记。
2. 在 `report/prompt.md` 补入缺失的 Lab 5 Prompt 1 和本次 Prompt 6 原文。
3. 在 `report/lab5_report.md` 补充指导书要求的整体逻辑、Prompt/Spec 设计、OS 原理联系与差异、未覆盖知识点。
4. 新建本审查文件。

## 8. 扩展任务最终状态

- 审查当时尚未实现的 COW Challenge 已在后续 `lab5-cow` 分支完成；状态转换、专项测试和 Dirty COW 安全模型见 `lab5_cow_challenge.md`。
- 指导书“GDB 调试系统调用以及返回”分支任务已在后续 Prompt 7 中完成，独立报告和真实 Host/Guest GDB 日志见 `report/lab5_gdb_ecall_sret.md` 与 `report/lab5_gdb/`。
- `kallocated()` 的对象级统计仍是官方框架的空实现；不影响官方必做评分，但限制了小对象泄漏诊断能力。

这些扩展不能被 130/130 必做评分替代；它们已经分别通过独立测试和日志证据完成。

## 9. 稳定基准建议

当前代码可以作为 **Lab 5 四个必做模块** 的稳定基准版本：官方原件未修改，干净评分可复现 130/130，四种已有内存管理模式均通过其独立检查和 Lab 5 用户进程回归，核心调用路径未发现明显的权限、引用计数或生命周期错误。

该审查形成稳定必做基线后，COW Challenge 与双 GDB 分支任务均已在后续独立报告中完成；完备的 `kmalloc` 对象泄漏统计仍不在本实验范围。最终提交仅选择 Lab 5 源码、官方框架文件、GDB 证据和报告，不包含构建产物。

## 10. 最终交付复验（2026-12-09）

- 必做稳定标签 `lab5-mandatory-130` 存在并指向 `aba74006fd64835a26b2db30a1768ae61452ac5b`。
- 干净默认构建和官方评分：`130/130`。
- `COW_CHALLENGE=0` 深拷贝评分：首次受评分器串口采集竞态影响为 `123/130`，未修改脚本重跑后为 `130/130`。
- `COW_CHALLENGE=1` 评分：多次重跑曾随机漏采不同单项，最终原始流程完整得到 `130/130`；随机性和脚本固定 1 秒 GDB 等待相符，不是固定功能错误。
- COW 专项：内核 5/5、用户态 5/5，内存检查通过。
- Dirty COW：仅运行安全状态模型，错误模型被断言捕获，修正模型三项不变量通过；没有执行真实漏洞利用。
- 官方 `grade.sh`、`inject.py` 和 Lab 5 测试源码相对必做基线无差异。
- Lab 3/Lab 4 专用验证日志、脚本和图片已从本分支清理，Lab 2～4 的运行基础源码完整保留。
