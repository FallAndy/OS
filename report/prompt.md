# Lab 6 · Prompt 1：归档 Lab 5 并准备官方实验框架

## [PROMPT]

工作目录：`/home/fall/oslab/OS`

GitHub：`FallAndy/OS`

目标分支：`lab6`

请直接执行以下工作，不要仅提供操作建议。

**第一步：归档 Lab 5**

1. 检查 Git 工作区及远程状态，保留全部未提交的用户修改，不允许覆盖。
2. 确认远程 `lab5` 指向 `72df98e690b2c044c6e40316ce7b6fe9ca3ac4d4`。
3. 检查本地标签 `lab5-mandatory-130`，确认指向 `aba74006fd64835a26b2db30a1768ae61452ac5b`。
4. 在 `/home/fall/oslab/archive/lab5/` 建立最终归档。
5. 使用 `git archive` 对 Lab 5 最终提交生成完整源码和报告的 `.tar.gz` 快照，并使用 `sha256sum` 生成校验文件。
6. 保存归档说明，包括最终 Commit、日期、实验完成内容、官方评分和 COW 测试的历史结果。
7. 检验归档可正常列出内容，且包含 `code/`、主报告、COW 报告、双 GDB 报告及原始日志。
8. 不删除或重写 `lab5`，不修改必做稳定标签。

**第二步：准备 Lab 6**

1. 获取远程 `lab6` 分支。该分支已经创建，起始提交与 Lab 5 最终提交相同。
2. 切换到本地 `lab6`，并确认关联 `origin/lab6`。
3. 搜索本地现有的 Lab 6 官方起始源码、2026 年实验指导书和课程相关测试文件，优先检查 `/home/fall/oslab/labcode-source/` 与 `/home/fall/oslab/archive/`。
4. 逐项阅读 Lab 6 指导书，确认必做练习、Challenge、评分要求和框架中标记的待实现位置。
5. 将当前 `lab6` 工作树与教师原始 Lab 6 框架比较，确定应该新增和调整哪些文件。
6. 在 `lab6` 上准备完整的官方实验框架，继承确实需要的 Lab 5 基础功能。必要时使用 `lab5-mandatory-130` 作为基础实现对照；不要盲目把 COW 扩展逻辑与官方调度框架混合。
7. 只在 `lab6` 分支中清理与 Lab 6 无关的历史 Lab 5 报告和专项调试资料；Lab 5 分支及归档不得受到影响。
8. 创建 Lab 6 主报告和 Prompt 记录的初始 Markdown 文件，预先按照指导书要求规划章节，但不要虚构尚未完成的实验结果。
9. 检查 Makefile、编译工具链、QEMU、调度框架、用户测试、官方评分脚本和必要依赖。
10. 运行现阶段能够执行的构建及启动检查，并如实记录成功或失败。

**第三步：提交验收**

检查 `git diff --check` 和暂存文件，确保没有 Lab 5 无关资料、构建产物或个人敏感文件。

如果确认已经正确建立 Lab 6 框架，则提交并推送到 `origin/lab6`，不要只留在本地。

不要修改和推送 `lab5`，不要强制推送，也不要在本阶段提前实现尚未学习的 Lab 6 练习。

如果找不到确切的官方 Lab 6 起始源码或最新指导书，则停止框架替换，保留已有的 `lab6` 分支和 Lab 5 归档，明确报告缺少哪些材料，不能用其他版本随意代替。

完成后汇报：Lab 5 归档位置及校验结果、Lab 6 官方源码位置、指导书要求、框架目录、构建结果、Git 提交 SHA 和推送结果。

# Lab 6 · Prompt 2：调度框架准备、PCB 初始化和时钟中断更新

## [PROMPT]

**任务**

在现有 ucore Lab 6 工程中完成调度框架准备功能，使新创建的进程具有有效的调度初始状态，并使 Supervisor Timer Interrupt 能够将时钟节拍传递给统一调度类。

项目根目录：`/home/fall/oslab/OS`

目标分支：`lab6`

需要修改的主要文件：

- `code/kern/process/proc.c`
- `code/kern/trap/trap.c`

需要阅读的依赖文件：

- `code/kern/process/proc.h`
- `code/kern/schedule/sched.h`
- `code/kern/schedule/sched.c`
- `code/libs/skew_heap.h`
- `code/libs/list.h`

**操作要求**

1. 必须实际读取并修改工程文件，不能只输出代码片段。
2. 首先确认当前工作分支为 `lab6`，检查工作区状态，不得覆盖其他未提交修改。
3. 保留 Lab 2～5 已有功能和初始化逻辑，尽量将改动限制在两处 Lab 6 更新位置。
4. 保留 `lab6` 注释，并将这两处标记中的 `YOUR CODE` 替换为学号 `2413995`。
5. 不提前实现 RR、Stride、FIFO、SJF 或 CFS。
6. 不修改官方评分脚本、测试断言和测试程序。
7. 以工程中实际存在的类型、宏及函数声明为准；若下面的上下文与源码不一致，先核实差异再修改。
8. 完成修改后执行源代码检查和阶段性构建验证，记录真实结果。

**输出要求**

- 修改实际源码。
- 在 `report/report.md` 中补充本阶段实现分析，以及调度框架理解题的六项回答。
- 将本次完整四段式 Prompt 追加到 `report/prompt.md`，标题为 `Lab 6 · Prompt 2`。
- 如果实现过程中发现问题，记录问题原因、修复方案和验证结果。
- 不得编造运行结果。
- 阶段性验证符合预期后，提交并推送到 `origin/lab6`。

## [RELY]

以下信息已根据目前 `lab6` 分支核对，执行时仍须以本地源码为最终依据。

### 1. 进程调度相关字段

`struct proc_struct` 中已经存在：

```cpp
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;
```

其中：

- `rq`：进程所属的运行队列。
- `run_link`：RR 调度器使用的链表节点。
- `time_slice`：进程剩余时间片。
- `lab6_run_pool`：Stride 调度器使用的斜堆节点。
- `lab6_stride`：进程的累计 stride 值。
- `lab6_priority`：进程调度优先级。

### 2. 已有初始化工具

工程中存在：

```cpp
void list_init(list_entry_t *elm);
```

以及：

```cpp
static inline void
skew_heap_init(skew_heap_entry_t *a);
```

后者能够把斜堆节点的 `parent`、`left`、`right` 初始化为 `NULL`。

可以使用已有的 `memset()`、`list_init()` 和 `skew_heap_init()`。

### 3. 调度接口

`kern/schedule/sched.h` 定义了：

```swift
struct sched_class {
    const char *name;
    void (*init)(struct run_queue *rq);
    void (*enqueue)(struct run_queue *rq,
                    struct proc_struct *proc);
    void (*dequeue)(struct run_queue *rq,
                    struct proc_struct *proc);
    struct proc_struct *(*pick_next)(
        struct run_queue *rq);
    void (*proc_tick)(struct run_queue *rq,
                      struct proc_struct *proc);
};
```

并声明了：

```cpp
void sched_class_proc_tick(struct proc_struct *proc);
```

当前 `sched.c` 中，该接口通过当前调度类的 `proc_tick` 操作处理非 idle 进程；对于 `idleproc`，框架会设置其重新调度标志。

### 4. 时钟中断相关资源

目前 `interrupt_handler()` 已能够识别 `IRQ_S_TIMER`，并提供：

- `clock_set_next_event()`
- `ticks`
- `TICK_NUM`
- `print_ticks()`
- `current`
- `sched_class_proc_tick()`

原有的定时器重装、节拍计数和周期打印功能应继续保留。

## [GUARANTEE]

必须修改以下两个已有函数，保持函数签名不变：

```cpp
static struct proc_struct *alloc_proc(void);

void interrupt_handler(struct trapframe *tf);
```

不得改变公开调度接口。

原则上不需要增加新的全局变量、公开函数或数据结构。

## [SPECIFICATION]

### 1. alloc_proc()

**Pre-Condition**

- 进程分配器和相关基础内存管理功能可正常使用。
- `struct proc_struct` 包含上述六个 Lab 6 调度字段。
- 本函数在进程首次进入调度框架之前负责建立确定的初始状态。

**Post-Condition**

成功分配新的 PCB 后：

- 原有的进程状态、PID、内核栈、地址空间、进程关系、TrapFrame、链表等字段仍保持此前实验要求的初始化语义。
- `rq == NULL`，表示尚未加入运行队列。
- `run_link` 为有效的、未加入其他链表的初始化节点。
- `time_slice == 0`，等待调度器入队时按其策略分配时间片。
- `lab6_run_pool` 的父、左、右指针均为 `NULL`。
- `lab6_stride == 0`。
- `lab6_priority == 0`，零优先级的后续处理由调度器实现。
- 新创建的 PCB 不会因为初始化过程而自动进入运行队列。

**Case 1：分配成功**

初始化原有字段和新增调度字段，确保链表与斜堆状态有效，之后返回 PCB。

**Case 2：内存分配失败**

保持原有失败行为，返回 `NULL`，不访问未分配的对象。

**Requirements**

- 不得删除 Lab 4/5 已有初始化。
- 不得把链表节点初始化成无效状态。
- 不得在此阶段赋予进程一个已经加入运行队列的状态。
- 新增字段必须适用于后续 RR 和 Stride 两种调度器。

### 2. interrupt_handler()

**Pre-Condition**

- 函数接收有效的 TrapFrame。
- 内核中已经建立现有中断分发机制。
- 正常运行阶段的调度类由 `sched_init()` 完成初始化。

**Post-Condition**

处理 Supervisor Timer Interrupt 时：

- 下一次时钟事件继续被正确设置。
- 全局时钟节拍计数得到更新。
- 原有的周期性时钟输出行为得到保留。
- 当前进程存在时，将当前节拍交给统一调度类处理。
- 不在中断处理函数中直接实现固定的 RR 或 Stride 时间片算法。
- 不破坏其他中断类型的处理功能。

**Case 1：Supervisor Timer Interrupt，current 有效**

完成下一次定时事件设置和节拍更新，并通过 `sched_class_proc_tick(current)` 将时钟节拍交给当前调度类。

应由调度类决定是否扣减时间片以及是否设置 `need_resched`。

**Case 2：Supervisor Timer Interrupt，current 为空**

仍然正确设置下一次时钟事件并更新计数，但不得解引用 `current` 或调用需要有效进程对象的接口。

**Case 3：其他中断类型**

保持原有行为，不引入与 Lab 6 无关的逻辑修改。

**Requirements**

- 不得直接在中断处理函数中写死某种调度算法。
- 不应每次定时中断都无条件将普通进程的 `need_resched` 设置为 1。
- 保持现有 `SHUTDOWN_AFTER` 测试配置、时钟打印和其他中断处理语义。
- 不修改 TrapFrame 布局。
- 避免重复处理同一个调度节拍。

## 阶段验证与报告任务

完成以上两个函数后：

1. 检查修改范围和 `git diff --check`。
2. 检查所有 Lab 6 新增调度字段是否已初始化。
3. 检查定时器分支是否使用 `sched_class_proc_tick(current)`。
4. 尝试构建项目，保存实际编译与链接结果。
5. 当前 RR 和 Stride 尚未实现，`default_sched_class` 等未定义符号导致的链接失败属于已知阶段性阻塞，不得通过伪造符号或修改官方测试绕过。
6. 如有本阶段新引入的编译错误，应定位并修复。

同时阅读 `proc.h`、`sched.h`、`sched.c`、`proc.c` 和 `trap.c`，在 `report/report.md` 中回答指导书模块一任务三的六项问题：

- `struct sched_class` 各接口的作用与使用函数指针的理由。
- Lab 5 与 Lab 6 的 `run_queue` 结构差异。
- `sched_init()`、`wakeup_proc()`、`schedule()` 的框架变化。
- 从内核启动到调度类初始化完成的流程。
- 完整的调度流程图，以及 `need_resched` 的作用。
- 调度算法切换机制及 Stride 如何接入框架。

要求基于真实源码分析。对尚未实现的调度算法，应区分框架设计与实际已验证行为。

最后：

- 把完整 Prompt 保存到 `report/prompt.md`。
- 将本阶段的代码实现和真实验证结果写入 `report/report.md`。
- 检查 Git 暂存文件。
- 提交到 `lab6` 并推送 `origin/lab6`。
- 不修改 `lab5` 或其他实验分支。
- 汇报修改文件、实现情况、构建结果、Commit SHA 和远程推送结果。

本阶段只完成模块一，不进入模块二或模块三。
