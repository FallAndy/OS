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

### 3.1 PCB 调度字段初始化

`alloc_proc()` 在保留 Lab 4/5 全部初始化语义的基础上，显式建立 Lab 6 调度状态：

- `rq = NULL`：新进程尚未属于任何运行队列；
- 对 `run_link` 调用 `list_init()`：节点处于合法的自环未入队状态；
- `time_slice = 0`：等待具体调度器首次入队时分配时间片；
- 对 `lab6_run_pool` 调用 `skew_heap_init()`：父、左、右指针均为 `NULL`；
- `lab6_stride = 0`、`lab6_priority = 0`：采用确定的初始值，零优先级的防除零处理留给具体调度器。

即使前面的 `memset()` 已经把标量和指针清零，仍需调用链表和斜堆初始化函数，因为这些数据结构的合法空闲状态不是简单地依赖未说明的全零表示；特别是链表节点需要形成指向自身的空链。初始化过程没有调用入队接口，因此不会提前把 PCB 放入运行队列。

### 3.2 时钟中断更新

`IRQ_S_TIMER` 分支继续执行 `clock_set_next_event()`、递增 `ticks`、每 `TICK_NUM` 个节拍打印一次信息，并保留 `SHUTDOWN_AFTER` 自动关机逻辑。原来直接执行 `current->need_resched = 1` 的代码改为：仅在 `current != NULL` 时调用 `sched_class_proc_tick(current)`。

这样中断层只负责产生调度节拍，普通进程是否消耗时间片、何时设置 `need_resched` 由当前调度类决定；idle 进程则由框架中的 `sched_class_proc_tick()` 单独处理。其他中断分支和 TrapFrame 均未修改。

### 3.3 调度类结构体分析

`struct sched_class` 用五个函数指针描述一个完整调度策略：

- `init(rq)`：初始化该算法所需的运行队列结构；由 `sched_init()` 调用一次。
- `enqueue(rq, proc)`：把可运行进程加入算法管理的数据结构；由 `wakeup_proc()` 和 `schedule()` 的重新入队过程间接调用。
- `dequeue(rq, proc)`：把选中或不再参与调度的进程移出运行队列；当前由 `schedule()` 在选中下一进程后调用。
- `pick_next(rq)`：在不写死策略的情况下选择下一可运行进程；由 `schedule()` 调用。
- `proc_tick(rq, proc)`：处理当前进程的一个时钟节拍，通常扣减时间片并在耗尽时设置 `need_resched`；由时钟中断经 `sched_class_proc_tick()` 调用。

使用函数指针相当于在 C 中实现策略接口：通用调度流程只依赖 `sched_class`，不需要知道 RR 使用链表、Stride 使用斜堆，也不必为每种算法复制 `schedule()`、`wakeup_proc()` 和时钟中断代码。新增算法只需实现同一组操作并注册一个新的调度类对象。

### 3.4 Lab 5 与 Lab 6 的运行队列差异

Lab 5 实际上没有独立的 `struct run_queue`。它直接遍历全局 `proc_list`，从所有 PCB 中寻找下一个 `PROC_RUNNABLE` 进程，因此进程管理链表同时承担了简单调度查找功能。

Lab 6 新增的 `run_queue` 包含：

- `run_list`：RR 使用的双向链表队首；
- `proc_num`：当前可运行进程数量；
- `max_time_slice`：调度器统一采用的最大时间片；
- `lab6_run_pool`：Stride 使用的斜堆根节点。

链表适合 RR 的队尾入队、队首选择；斜堆适合 Stride 按最小 stride 快速选择进程。两种容器放在统一运行队列中，使调度框架可以复用同一份 `sched.c`，由当前调度类决定实际使用哪个成员。PCB 中对应的 `run_link` 和 `lab6_run_pool` 分别作为两种容器的节点。

### 3.5 框架函数的变化与解耦

- `sched_init()`：Lab 5 没有该入口；Lab 6 选择 `default_sched_class`，设置全局运行队列和 `MAX_TIME_SLICE`，再调用当前调度类的 `init()`。框架因此只保存“当前策略”的指针。
- `wakeup_proc()`：Lab 5 只把状态改为 `PROC_RUNNABLE`。Lab 6 在关中断保护下清除等待状态，并通过 `sched_class_enqueue()` 把不是当前进程的 PCB 加入当前策略的运行队列。
- `schedule()`：Lab 5 直接循环扫描 `proc_list`。Lab 6 先把仍可运行的当前进程重新入队，再通过 `pick_next()` 选择、通过 `dequeue()` 移除下一进程；若队列为空则回退到 `idleproc`，最后调用 `proc_run()` 完成上下文切换。

三者都只调用调度类接口，不包含 RR 链表顺序或 Stride 优先级计算，因此机制与策略被分离。

### 3.6 调度类初始化流程

启动调用链为：

```text
kern_entry
  -> kern_init()
     -> pmm_init()/vmm_init()
     -> sched_init()
        -> sched_class = &default_sched_class
        -> rq = &__rq
        -> rq->max_time_slice = MAX_TIME_SLICE
        -> sched_class->init(rq)
     -> proc_init()
        -> 创建 idleproc
        -> kernel_thread(init_main) 创建 initproc
        -> wakeup_proc(initproc) 将其交给当前调度类
     -> clock_init()/intr_enable()
     -> cpu_idle()
```

关键顺序是先 `sched_init()`，后 `proc_init()`；因此 `do_fork()` 最终调用 `wakeup_proc()` 时，`sched_class` 和运行队列已经有效。当前框架把 `default_sched_class` 设为默认策略；该对象将在模块二由 RR 的五个操作组成。本阶段没有伪造该符号，所以完整链接仍会在模块二边界停止。

### 3.7 完整调度流程与 `need_resched`

```text
Supervisor Timer Interrupt
  -> interrupt_handler()
     -> clock_set_next_event()
     -> ticks++
     -> sched_class_proc_tick(current)
        -> 非 idle：sched_class->proc_tick(rq, current)
        -> idle：current->need_resched = 1
     -> Trap 返回
        -> 若 Trap 来自用户态，trap() 检查 current->need_resched
           -> schedule()
              -> 清除 current->need_resched
              -> 当前进程仍可运行：enqueue(current)
              -> next = pick_next(rq)
              -> dequeue(next)
              -> 空队列时选择 idleproc
              -> proc_run(next) 完成页表和上下文切换
```

此外，`cpu_idle()` 会持续检查 idle 进程的 `need_resched` 并调用 `schedule()`。该标志表示“应在安全调度点让出 CPU”，而不是在时钟中断中立即切换上下文；具体调度类在时间片耗尽等条件成立时设置它，从而避免每个节拍都无条件切换普通进程。

### 3.8 调度算法切换与 Stride 接入

新增 Stride 时，需要实现比较函数及 `init/enqueue/dequeue/pick_next/proc_tick` 五项操作，定义 `stride_sched_class`，并让 `sched_init()` 的 `sched_class` 指向它。Stride 的 `enqueue/dequeue/pick_next` 使用 `run_queue.lab6_run_pool` 和 PCB 的 `lab6_run_pool/lab6_stride/lab6_priority`；通用框架、Trap 时钟入口和进程创建流程不需要改写。

这种切换方式把算法选择集中在一个调度类指针上。当前阶段只分析接入方法，尚未实现或启用 Stride，也没有把对其行为的预期当作运行验证结果。

## 4. 功能模块二：Round Robin

### 4.1 实现原理与调度类注册

RR 使用 `run_queue.run_list` 作为 FIFO 运行队列。`default_sched_class` 的名称为 `RR_scheduler`，并把通用调度框架的五项操作分别绑定到 `RR_init()`、`RR_enqueue()`、`RR_dequeue()`、`RR_pick_next()` 和 `RR_proc_tick()`。`sched.c` 因此不需要包含任何 RR 专用分支。

`RR_init()` 初始化链表头并把 `proc_num` 清零。正常启动时 `sched_init()` 已经设置 `max_time_slice`；为兼容官方单元测试直接对清零后的模拟队列调用 `init()` 的方式，若该值不大于零则恢复为 `MAX_TIME_SLICE`，已有合法配置不会被覆盖。

### 4.2 入队、出队与数据结构不变量

`RR_enqueue()` 通过 `list_add_before(&rq->run_list, &proc->run_link)` 把进程插入队尾，从而保留已有进程的 FIFO 顺序。入队前断言 `proc->rq == NULL` 且 `run_link` 处于自环空闲状态，防止同一 PCB 重复入队；完成后设置 `proc->rq = rq` 并增加 `proc_num`。

`RR_dequeue()` 要求进程确实属于目标队列、链表节点已入队且计数大于零。它使用 `list_del_init()` 移除并重新初始化节点，随后清空 `proc->rq`、减少 `proc_num`。因此始终维持以下一致性：

```text
进程在队列中  <=>  proc->rq == rq 且 run_link 已连接
rq->proc_num  ==   实际运行队列节点数
```

断言会暴露重复入队、重复出队、跨队列删除和计数下溢，而不是让错误继续破坏链表。

### 4.3 选择与时间片管理

`RR_pick_next()` 在队列为空时返回 `NULL`，否则只读取队首节点并用 `le2proc()` 得到 PCB；它不修改链表和计数，实际出队仍由通用 `schedule()` 完成。

入队时，如果原时间片位于 `(0, max_time_slice]`，则保留剩余值；如果时间片不大于零或超过上限，则重新赋值为 `max_time_slice`。这使被时间片抢占的进程再次入队时获得新时间片，同时允许因其他原因主动让出 CPU 的进程保留尚未用完的时间片。

`RR_proc_tick()` 每次只处理当前进程：时间片大于零时减一；调用时已经不大于零则规范化为零，避免出现负数。减至零或原本为零时只设置 `need_resched = 1`，不在中断上下文中直接调用 `schedule()`。

### 4.4 RR 调度流程

```text
wakeup_proc(proc)
  -> RR_enqueue(proc) 放入队尾并设置/保留时间片

时钟中断
  -> sched_class_proc_tick(current)
  -> RR_proc_tick(current)
  -> 时间片耗尽时设置 need_resched

Trap 返回安全调度点
  -> schedule()
  -> 当前进程仍可运行：RR_enqueue(current) 放回队尾
  -> RR_pick_next() 读取队首
  -> RR_dequeue(next)
  -> proc_run(next)
```

由此形成“队首运行、耗尽后回到队尾”的时间片轮转。空队列时 `schedule()` 回退到 `idleproc`。

### 4.5 边界情况

- 空队列选择：返回 `NULL`，不访问无效节点。
- 非法时间片：入队时恢复为队列上限。
- 时间片已经为零：不会继续减成负数，直接请求重新调度。
- 重复入队/出队：由 `rq`、自环节点及 `proc_num` 断言共同检测。
- 单节点队列：队首和队尾为同一进程，出队后恢复合法空队列。
- 主动让出 CPU：合法剩余时间片在重新入队时保留。

### 4.6 实际验证结果

执行干净构建：

```bash
cd /home/fall/oslab/OS/code
make clean
make -j2
```

内核成功链接并生成 `bin/ucore.img`。除 `user/testbss.c` 故意越界测试对应的既有编译器警告外，没有 RR 引入的编译错误。

使用 QEMU 4.1.1 启动默认内核，实际观察到：

```text
sched class: RR_scheduler
++ setup timer interrupts
kernel_execve: pid = 2, name = "exit".
exit pass.
all user-mode processes have quit.
init check memory pass.
```

之后 `initproc` 返回引发框架已有的 `idleproc or initproc cannot exit` panic，并稳定进入 Kernel Debug Monitor；该现象不是 RR 失败，测试进程和内存回收已在 panic 前完成。

直接执行 `make run-priority` 时，官方规则尝试调用当前环境未安装的 Spike，返回 `spike: No such file or directory`。因此保持官方源码不变，先执行 `make build-priority`，再用项目现有 QEMU 启动同一个 `bin/ucore.img`。五个子进程实际输出为：

```text
child pid 3, acc 1168000, time 2010
child pid 4, acc 1140000, time 2010
child pid 5, acc 1140000, time 2010
child pid 6, acc 1164000, time 2010
child pid 7, acc 1144000, time 2010
sched result: 1 1 1 1 1
all user-mode processes have quit.
init check memory pass.
```

各进程获得的 CPU 时间接近，且结果不随 `lab6_priority` 变化，符合普通 RR 的公平轮转语义。

最后执行未经修改的 `make grade`，注入步骤成功，但综合测试无法链接。展开评分临时副本后唯一错误为：

```text
undefined reference to `stride_sched_class'
```

这说明 `default_sched_class` 和 RR 实现已经满足链接要求，但官方注入会同时调用 RR 与 Stride 测试，模块三未完成前无法实际运行其中的 RR 断言。因此本阶段不声称取得官方分数，也没有用伪造 Stride 符号绕过。

### 4.7 算法优缺点与时间片影响

RR 的优点是实现简单、无饥饿、交互进程响应较均匀，对所有可运行进程提供近似相同的 CPU 份额；缺点是不了解进程优先级、截止时间和历史行为，无法表达差异化服务，频繁轮转还会带来上下文切换与缓存失效开销。

时间片过小会提高短任务和交互任务的响应速度，但增加切换开销；时间片过大可减少切换，却会逐渐退化为 FCFS，使后到进程等待更久。本实验采用 `MAX_TIME_SLICE = 5`，在教学环境中平衡轮转可见性和切换成本。当前实现是单运行队列、单 Hart 模型，不具备多核负载均衡、每 CPU 运行队列和跨核同步能力。

## 5. 功能模块三：Stride Scheduling

### 5.1 基本原理与比例关系

Stride Scheduling 为每个进程维护累计值 `stride`，每次选择当前 `stride` 最小的进程，并在选中时增加：

```text
pass = BIG_STRIDE / effective_priority
stride = stride + pass
```

优先级越高，单次增加的 pass 越小，因此更快再次成为最小值。经过足够多次选择后，各进程的累计 stride 大致接近，即：

```text
n_i * BIG_STRIDE / priority_i ≈ 常数
```

所以调度次数 `n_i` 与 `priority_i` 近似成正比。实现采用 `BIG_STRIDE = 0x7fffffff`，既充分利用 32 位精度，又保证单次最大步长小于模空间的一半，为回绕比较提供前提。

### 5.2 斜堆与回绕比较

运行队列的 `lab6_run_pool` 指向最小斜堆根，PCB 内同名字段是该进程的堆节点。`proc_stride_comp_f()` 先用 `to_struct()` 取得两个 PCB，再计算无符号差值 `stride_a - stride_b`：

- 差值为 0：两者相等，返回 0；
- 差值大于 `0x80000000`：在模 `2^32` 顺序中 a 位于 b 之前，返回 -1；
- 差值小于该值：返回 1；
- 恰好相差 `2^31` 时循环顺序本身存在歧义，使用普通数值顺序作为稳定、反对称的决胜规则。

该实现始终返回精确的 `-1/0/1`，适配 `skew_heap_merge()` 对 `comp(a, b) == -1` 的判断，并避免依赖超范围无符号值转换为有符号值的实现相关行为。

### 5.3 六个接口的实现

- `proc_stride_comp_f()`：只比较 stride，不修改进程状态。
- `stride_init()`：初始化通用链表头，将斜堆根置为 `NULL`、计数清零；若时间片上限无效则恢复为 `MAX_TIME_SLICE`。
- `stride_enqueue()`：断言进程尚未属于队列且堆节点为空，通过 `skew_heap_insert()` 插入；更新时间片、`rq` 和 `proc_num`，但不增加 stride。
- `stride_dequeue()`：通过 `skew_heap_remove()` 删除根或内部节点，更新堆根、清空 `rq`、减少计数，并用 `skew_heap_init()` 恢复节点的安全未入堆状态。
- `stride_pick_next()`：空堆返回 `NULL`；否则取得根进程，在不出队的情况下增加一次 pass 后返回。零优先级按 1 处理，极端高优先级导致整数除法结果为 0 时把 pass 下限设为 1。
- `stride_proc_tick()`：只递减当前进程的时间片；减至零或原本为零时设置 `need_resched`，不增加 stride，也不直接切换上下文。

`stride_sched_class` 以名称 `stride_scheduler` 注册上述五个调度操作，且不覆盖 RR 的 `default_sched_class`。

### 5.4 数据结构一致性与调度流程

实现维护以下不变量：

```text
proc 在 Stride 堆中  <=>  proc->rq == rq
rq->proc_num         ==   堆中实际节点数量
rq->lab6_run_pool == NULL <=> proc_num == 0
非空堆根的 parent   ==   NULL
已出队节点的 parent/left/right 全为 NULL
```

调度流程为：进程唤醒时插入斜堆；时钟耗尽后设置 `need_resched`；`schedule()` 把仍可运行的当前进程重新入堆，再由 `stride_pick_next()` 取得最小根并增加其 stride，随后通用框架调用 `dequeue()` 移除该进程并通过 `proc_run()` 切换。更新 stride 发生在 `pick_next()`，符合官方测试约定。

### 5.5 与 RR 的区别

RR 使用 FIFO 链表，每个进程获得近似相等的 CPU 份额；Stride 使用最小斜堆并通过 pass 表达权重，可以提供确定性的比例份额。RR 入队和选择成本分别为 O(1)；当前斜堆的插入和删除为摊还 O(log n)，读取最小根为 O(1)。Stride 的代价是状态和溢出处理更复杂，还需要保证优先级非零及堆节点一致性。

### 5.6 官方构建与评分

实现后执行：

```bash
make clean
make -j2
make grade
```

默认 RR 内核成功编译链接。第一次官方评分中，两项结构测试和基础输出均通过，但 `priority.c` 在完成前被 `DEBUG_GRADE` 提前终止，结果为 30/60：

```text
-RR Scheduler: OK
-Stride Scheduler: OK
WRONG: missing 'all user-mode processes have quit.'
       missing 'init check memory pass.'
-check output: OK
Total Score: 30/60
```

原始日志显示程序只运行到第 100 个 tick 就由 `print_ticks()` 执行 EOT panic。官方 `priority.c` 明确要求运行超过 2000 ms，而当前时钟每 10 ms 一次，100 ticks 仅约 1000 ms，因此这两个官方框架条件相互冲突。没有修改评分脚本、测试或期望输出，而是在 `trap.c` 中保留每 100 ticks 打印的行为，将 `DEBUG_GRADE` 的兜底 EOT 延后到 300 ticks。正常构建不定义该宏，因此正常内核运行完全不受影响。

修复后再次执行未经修改的官方评分，真实结果为：

```text
lab6 injection complete
priority:                (3.1s)
  -check result:                               -RR Scheduler: OK
  -Stride Scheduler:                         OK
OK
  -check output:                             OK
Total Score: 60/60
```

### 5.7 隔离专项测试与比例验证

专项测试在 `/tmp/lab6-stride-codex-20261214` 的独立代码副本中完成。该副本临时选择 `stride_sched_class`，正式工作树中的 `sched.c` 始终保持默认 RR。测试覆盖：空堆、单节点、根/非根删除、零优先级、时间片耗尽、节点归属和计数恢复、`uint32_t` 回绕以及恰好半范围的歧义策略。

在五个优先级为 1～5 的模拟进程上执行 15000 次“选择—出队—重新入队”，真实输出为：

```text
Stride deterministic counts: 1000 2000 3000 4000 5000
Stride extra tests: PASS
```

随后在同一隔离构建中运行官方 `priority.c`，实际工作量为：

```text
pid 3 / priority 1:  572000
pid 4 / priority 2:  868000
pid 5 / priority 3: 1152000
pid 6 / priority 4: 1432000
pid 7 / priority 5: 1732000
sched result: 1 2 2 3 3
all user-mode processes have quit.
init check memory pass.
```

有限的两秒测试包含创建、系统调用和边界取整开销，因此工作量不是精确的 1:2:3:4:5；但它随优先级单调增加，比例形态与指导书示例的 `sched result: 1 1 2 2 3` 一致。独立的 15000 次纯调度测试则准确验证了长期调度次数与优先级成正比。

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

### 7.1 模块一阶段验证

完成 PCB 初始化和时钟中断更新后，再次实际执行：

```bash
git diff --check
cd /home/fall/oslab/OS/code
make clean
make -j2
```

静态检查确认两处标记均已替换为学号 `2413995`，六个调度字段全部显式初始化，`IRQ_S_TIMER` 分支在 `current` 有效时调用 `sched_class_proc_tick(current)`，且 `SHUTDOWN_AFTER` 分支保持不变。`git diff --check` 无输出并成功结束。

构建过程中 `proc.c` 和 `trap.c` 均成功编译，说明本阶段没有引入新的声明、类型或语法错误。`user/testbss.c` 仍有其故意越界测试对应的编译器警告；最终链接仍停止于：

```text
riscv64-unknown-elf-ld: obj/kern/schedule/sched.o: in function `sched_init':
sched.c:49: undefined reference to `default_sched_class'
```

这与框架整合阶段的结果一致，缺失符号属于尚未完成的模块二 RR 调度类。本阶段没有添加伪符号，也没有修改官方测试来绕过链接错误，因此尚不能运行 QEMU 或声称模块一完成了运行时验证。

## 8. Prompt、AI 协作与问题记录

本实验使用的完整 Prompt 保存在 `prompt.md`。后续每个功能模块将记录 Prompt、实际错误、修复依据和验证结果，不把预期输出写成真实结果。

## 9. 操作系统原理联系与未覆盖内容

后续将比较调度策略与调度机制、时间片与响应时间、优先级与公平性、单核关中断与多核运行队列锁，并说明本实验尚未覆盖的 SMP 负载均衡、CPU 亲和性、实时调度和调度延迟统计。
