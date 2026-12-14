# Lab 6 实验报告：进程调度

## 基本信息

- 实验：2026 年 riscv64-ucore Lab 6
- 学号：2413995
- 开发分支：`lab6`
- 官方框架：`/home/fall/oslab/labcode-source/lab6/source/lab6_new`
- 指导书：`/home/fall/oslab/archive/lab4/docs/course-guide/lab6`

## 1. 实验目标与整体逻辑

Lab 6 在 Lab 2～5 已有的内存管理、Trap、用户进程和系统调用基础上引入统一调度类。实验计划按“调度框架准备 → Round Robin → Stride Scheduling → 对比与扩展”的顺序进行。

当前阶段只完成官方框架整合，没有实现标有 `lab6 ... YOUR CODE` 的正式练习，也没有宣称 Lab 6 评分通过。

## 2. 官方框架整合

### 2.1 来源与完整性

官方源码包来自课程索引指向的 `http://oslab.mobisys.top/lab2026/lab6.zip`，本地 SHA-256 为：

```text
c12e4a0fb1b81015706cb48f8a2d46cb01c89f8ef0abd0dcec2df0969580f54d
```

ZIP 完整性检查通过，实际源码根目录为 `lab6_new/`。压缩包中的重复目录 `kern/process/tools/` 和 `kern/debug/Makefile` 不在指导书项目结构中，因此没有引入；采用的是根目录 `tools/` 中的官方评分与构建文件。

### 2.2 新增框架

- `kern/schedule/default_sched.c/.h`：RR 调度类骨架。
- `kern/schedule/default_sched_stride.c`：Stride 调度类骨架。
- `libs/skew_heap.h`：Stride 使用的斜堆。
- `user/matrix.c`、`user/priority.c`：调度行为测试程序。
- `tools/test_lab6.c/.h`、`grade.sh`、`inject.py`：官方 Lab 6 测试与评分框架。
- PCB、运行队列、调度类、gettime 和优先级系统调用所需的数据结构及接口。

### 2.3 前序成果保留策略

Lab 5 的系统调用、ELF 装载、进程复制、退出回收和 Trap 返回实现均保留。Lab 2 的 Best-Fit、Buddy、SLUB 及 Lab 5 COW 源码也保留为可选扩展，但 Lab 6 默认设置 `COW_CHALLENGE=0`，避免把 COW 行为无条件混入官方调度基线。

Lab 5 专项报告、双 GDB 日志和旧实验评分注入文件只从 `lab6` 分支清除；`lab5` 分支和 `/home/fall/oslab/archive/lab5/` 归档未修改。

## 3. 功能模块一：调度框架准备

### 3.1 待实现内容

- `alloc_proc()`：初始化 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride` 和 `lab6_priority`。
- `interrupt_handler()`：在 S 模式时钟中断中调用 `sched_class_proc_tick(current)`。

上述位置保留官方 `lab6 function1-* YOUR CODE` 标记，尚未实现。

### 3.2 理解题规划

后续报告将分析 `struct sched_class` 的五个接口、`struct run_queue` 的链表与斜堆、`sched_init()`/`wakeup_proc()`/`schedule()` 的解耦关系、初始化调用链、时钟中断到重新调度的流程，以及调度算法切换方式。

## 4. 功能模块二：Round Robin

待实现 `RR_init()`、`RR_enqueue()`、`RR_dequeue()`、`RR_pick_next()`、`RR_proc_tick()` 和 `default_sched_class`。后续将记录链表不变量、时间片边界、QEMU 调度现象、官方评分以及 RR 优缺点。

## 5. 功能模块三：Stride Scheduling

待实现 `proc_stride_comp_f()`、`stride_init()`、`stride_enqueue()`、`stride_dequeue()`、`stride_pick_next()`、`stride_proc_tick()` 和 `stride_sched_class`。后续将验证优先级为零、无符号 stride 溢出、斜堆一致性及 CPU 时间比例。

## 6. Challenge 规划

- Challenge 1：FIFO、SJF 等其他基本调度算法及定量测试。
- Challenge 2：CFS 教学实现，指导书注明不计入成绩。

当前阶段未实现任何 Challenge。

## 7. 构建与测试记录

框架整合后实际执行：

```bash
cd /home/fall/oslab/OS/code
make clean
make -j2
```

实际构建环境为：

```text
riscv64-unknown-elf-gcc (g1b306039ac4) 15.1.0
QEMU emulator version 4.1.1
GNU Make 4.3
```

第一次构建发现 `trap.c` 依赖旧 `sched.h` 间接包含 `proc.h`。Lab 6 将 `sched.h` 改为前向声明后，`current`、`PF_EXITING` 和 `do_exit()` 不再可见。修复方式是按官方 Lab 6 依赖关系在 `trap.c` 显式包含 `proc.h`。

再次构建时，全部内核与用户源码均通过编译，唯一链接错误为：

```text
undefined reference to `default_sched_class'
```

该符号应由尚未完成的 RR 练习在 `default_sched.c` 中定义。因此当前失败是正式练习占位造成的预期边界，不是框架路径、头文件或构建规则错误。由于没有生成内核镜像，本阶段不能执行真实 QEMU 启动。

随后执行官方 `make grade`，注入脚本输出 `lab6 injection complete`，`priority` 构建失败。直接在评分临时副本中展开构建后，真实缺失符号为 `default_sched_class` 和 `stride_sched_class`，分别对应 RR 与 Stride 两个未实现模块。没有通过填写假实现绕过。

官方评分脚本在练习完成后总分为 60 分：RR 结构测试 10 分、Stride 结构测试 10 分、`priority` 行为 30 分、基础内核输出 10 分。当前阶段未取得分数，也未声称通过。

## 8. Prompt、AI 协作与问题记录

本实验使用的完整 Prompt 保存在 `prompt.md`。后续每个功能模块将记录 Prompt、实际错误、修复依据和验证结果，不把预期输出写成真实结果。

## 9. 操作系统原理联系与未覆盖内容

后续将比较调度策略与调度机制、时间片与响应时间、优先级与公平性、单核关中断与多核运行队列锁，并说明本实验尚未覆盖的 SMP 负载均衡、CPU 亲和性、实时调度和调度延迟统计。
