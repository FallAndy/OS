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

# Lab 6 · Prompt 3

&#x20;  \
[PROMPT]\
\
任务：修改 /home/fall/oslab/OS/code/kern/schedule/default_sched.c，实现 Lab 6 的 Round Robin（RR）时间片轮转调度器，包括运行队列初始化、进程入队、出队、选择下一进程、时间片更新和调度类注册。\
\
操作要求：\
\
1\. 必须直接修改项目中的实际源代码，不要仅展示代码片段。\
2\. 当前开发分支为 lab6，模块一已完成，最近提交为 0bba9e0438bdfce42f52ca5d3dd611e8909518cd。修改前检查 Git 状态，保护已有的未提交修改。\
3\. 阅读官方 Lab 6 指导书和现有调度框架，核对相关数据结构及接口。\
4\. 保留已有代码，主要在 default_sched.c 的官方 lab6 function2 标记位置补全实现，将 YOUR CODE 替换为学号 2413995。\
5\. 不修改通用调度框架中已正确实现的逻辑，不提前实现 Stride Scheduling 或 Challenge。\
6\. 不修改官方测试程序、评分脚本及测试断言。\
7\. 保留 Lab 2～5 的已有功能，不修改 lab5 分支和归档。\
8\. 完成后执行实际编译、运行能够执行的测试，并检查边界情况。发现错误时分析原因并修复。\
\
输出要求：\
\
1\. 直接完成 RR 调度器的代码实现。\
2\. 在 report/report.md 的第四部分补充 RR 调度器的实现原理、关键代码分析、数据结构维护、时间片管理、调度流程、算法优缺点以及实际验证结果。\
3\. 将用户本次提供的完整四段式 Prompt 原样追加至 report/prompt.md，标题为“Lab 6 · Prompt 3”。不需要重新编写、整理、总结或改写四段式结构。\
4\. 不覆盖已有的 Prompt 1 和 Prompt 2。\
5\. 完成阶段性验证后，提交并推送至 origin/lab6。\
6\. 最后报告修改文件、测试结果、未完成内容、Git 提交 SHA 和推送状态。\
\
[RELY]\
\
// 宏定义\
\
\#define MAX_TIME_SLICE 5\
\
// 调度类\
\
struct sched_class {\
&#x20;   const char \*name;\
&#x20;   void (\*init)(struct run_queue \*rq);\
&#x20;   void (\*enqueue)(struct run_queue \*rq,\
&#x20;                   struct proc_struct \*proc);\
&#x20;   void (\*dequeue)(struct run_queue \*rq,\
&#x20;                   struct proc_struct \*proc);\
&#x20;   struct proc_struct \*(\*pick_next)(\
&#x20;                   struct run_queue \*rq);\
&#x20;   void (\*proc_tick)(struct run_queue \*rq,\
&#x20;                     struct proc_struct \*proc);\
};\
\
// 运行队列\
\
struct run_queue {\
&#x20;   list_entry_t run_list;\
&#x20;   unsigned int proc_num;\
&#x20;   int max_time_slice;\
&#x20;   skew_heap_entry_t \*lab6_run_pool;\
};\
\
// PCB 中的相关字段\
\
struct run_queue \*rq;\
list_entry_t run_link;\
int time_slice;\
volatile bool need_resched;\
\
// 已有链表接口\
\
void list_init(list_entry_t \*elm);\
void list_add_before(list_entry_t \*listelm,\
&#x20;                    list_entry_t \*elm);\
void list_del(list_entry_t \*listelm);\
void list_del_init(list_entry_t \*listelm);\
bool list_empty(list_entry_t \*list);\
list_entry_t \*list_next(list_entry_t \*listelm);\
\
// 已有转换宏\
\
le2proc(le, member)\
\
// 已有调度类声明\
\
extern struct sched_class default_sched_class;\
\
// 已有调度机制\
\
sched_init() 负责设置 default_sched_class、\
初始化运行队列并调用调度类的 init 接口。\
\
wakeup_proc() 通过调度类接口将可运行进程入队。\
\
schedule() 负责将仍可运行的当前进程重新入队，\
选择下一进程，将其出队并完成上下文切换。\
\
sched_class_proc_tick() 将普通进程的时钟节拍\
传递给当前调度类的 proc_tick 接口。\
\
以上定义均来自当前 lab6 分支。\
实际执行时应核对本地源码。\
\
[GUARANTEE]\
\
必须实现以下接口：\
\
static void\
RR_init(struct run_queue \*rq);\
\
static void\
RR_enqueue(struct run_queue \*rq,\
&#x20;          struct proc_struct \*proc);\
\
static void\
RR_dequeue(struct run_queue \*rq,\
&#x20;          struct proc_struct \*proc);\
\
static struct proc_struct \*\
RR_pick_next(struct run_queue \*rq);\
\
static void\
RR_proc_tick(struct run_queue \*rq,\
&#x20;            struct proc_struct \*proc);\
\
struct sched_class default_sched_class;\
\
要求：\
\
1\. 函数签名必须与 sched_class 的对应接口一致。\
2\. default_sched_class 必须正确注册全部五个函数。\
3\. 可以增加必要的 static 辅助函数，但不改变公开接口。\
4\. 不引入其他调度算法。\
\
[SPECIFICATION]\
\
\## RR_init\
\
Pre-Condition：\
\
\- rq 指向有效的运行队列。\
\- 调度框架已设置最大时间片。\
\
Post-Condition：\
\
\- RR 运行队列处于合法的空队列状态。\
\- proc_num 为 0。\
\- 最大时间片设置保持不变。\
\
Requirements：\
\
\- 初始化队列头。\
\- 不创建进程，不提前执行入队操作。\
\
\## RR_enqueue\
\
Pre-Condition：\
\
\- rq 和 proc 有效。\
\- proc 是可运行进程。\
\- proc 尚未位于任何运行队列中。\
\
Post-Condition：\
\
\- proc 加入运行队列尾部。\
\- proc->rq 指向所属运行队列。\
\- proc_num 增加 1。\
\- 进程剩余时间片处于有效范围。\
\- 队列中其他进程的相对顺序保持不变。\
\
Case 1：\
\
若剩余时间片大于 0 且不超过最大时间片，\
则保留当前剩余时间片。\
\
Case 2：\
\
若剩余时间片小于等于 0 或超过最大时间片，\
则将其设置为最大时间片。\
\
Requirements：\
\
\- 维护双向链表完整性。\
\- 避免重复入队。\
\- 保证 proc_num 与实际队列节点数量一致。\
\
\## RR_dequeue\
\
Pre-Condition：\
\
\- rq 和 proc 有效。\
\- proc 当前属于 rq。\
\- proc 位于运行队列中。\
\- proc_num 大于 0。\
\
Post-Condition：\
\
\- proc 从运行队列中移除。\
\- proc->rq 被清除。\
\- proc_num 减少 1。\
\- proc 的链表节点恢复为合法的未入队状态。\
\- 其余进程的相对顺序保持不变。\
\
Requirements：\
\
\- 避免重复出队和队列数量下溢。\
\- 不修改进程剩余时间片。\
\
\## RR_pick_next\
\
Pre-Condition：\
\
\- rq 已初始化。\
\- 运行队列结构有效。\
\
Post-Condition：\
\
\- 返回下一次应该获得 CPU 的进程。\
\- 不改变队列结构、进程数量和时间片。\
\
Case 1：\
\
若运行队列为空，则返回 NULL。\
\
Case 2：\
\
若运行队列非空，则返回队首进程。\
\
Requirements：\
\
\- 遵循先进先出的选择顺序。\
\- 不在该函数中直接移除进程。\
\
\## RR_proc_tick\
\
Pre-Condition：\
\
\- rq 和 proc 有效。\
\- proc 是当前正在执行的普通进程。\
\
Post-Condition：\
\
\- 处理当前进程的一个时钟节拍。\
\- 时间片耗尽时标记需要重新调度。\
\- 不直接执行上下文切换。\
\
Case 1：\
\
若剩余时间片大于 0，则递减 1。\
\
Case 2：\
\
若递减后时间片为 0，则设置：\
\
proc->need_resched = 1;\
\
Case 3：\
\
若调用时剩余时间片已经为 0，\
则保持时间片为 0，并设置重新调度标志。\
\
Requirements：\
\
\- 时间片不得被递减为负数。\
\- 不在时钟中断中直接调用 schedule()。\
\- 不修改其他进程的时间片。\
\- 时间片重新分配由入队逻辑完成。\
\
\## default_sched_class\
\
Pre-Condition：\
\
\- 五个 RR 调度接口已经实现。\
\
Post-Condition：\
\
\- 定义可供调度框架引用的 default_sched_class。\
\- name 为 "RR_scheduler"。\
\- init 指向 RR_init。\
\- enqueue 指向 RR_enqueue。\
\- dequeue 指向 RR_dequeue。\
\- pick_next 指向 RR_pick_next。\
\- proc_tick 指向 RR_proc_tick。\
\
Requirements：\
\
\- 不修改通用调度框架已有的调度器选择逻辑。\
\- 保证所有函数指针类型正确。\
\
\## 阶段验证\
\
完成实现后执行：\
\
git diff --check\
\
cd /home/fall/oslab/OS/code\
make clean\
make -j2\
\
如果成功生成内核镜像，则运行 QEMU，\
验证内核启动、进程调度和时间片轮转行为。\
\
同时检查并执行当前适用的官方测试。\
\
由于 Stride Scheduling 尚未实现，\
综合评分可能因缺少 stride_sched_class 而失败。\
\
必须区分 RR 实现错误与后续模块未完成造成的失败。\
不得通过伪造符号或修改官方测试绕过问题。\
\
如实记录全部测试结果。\
\
\## 提交要求\
\
完成实现与阶段验证后：\
\
1\. 检查所有修改。\
2\. 确认未修改官方测试。\
3\. 确认未实现 Stride 或 Challenge。\
4\. 将实现、实验报告和原始 Prompt 一起提交。\
5\. 推送至 origin/lab6。\
\
建议提交信息：\
\
Lab 6: implement Round Robin scheduler\
\
不得强制推送。\
\
最终报告实际修改内容、测试结果、\
Git Commit SHA、推送状态和工作区状态。\

# Lab 6 · Prompt 4：Stride Scheduling 调度器实现

[PROMPT]

任务：

在现有 riscv64-ucore Lab 6 工程中，实现 Stride Scheduling 步长调度算法，并完成编译、官方测试、运行验证、实验报告和 Git 提交。

项目根目录：/home/fall/oslab/OS
目标分支：lab6
学号：2413995

已完成模块：

- 模块一：调度框架准备。
- 模块二：Round Robin 调度器。

上一阶段提交：
bd07f0952aa4a914e6afa3e2a859ff8fcf207eea

本阶段主要修改：

code/kern/schedule/default_sched_stride.c

一、操作要求

1. 直接读取并修改真实工程文件，不要仅展示代码片段。
2. 首先确认当前位于 lab6 分支，检查 Git 状态，不覆盖任何未提交修改。
3. 阅读当前版本的官方 Lab 6 指导书，以及项目中的 sched.c、sched.h、default_sched.h、proc.h、proc.c、skew_heap.h 和相关测试文件。
4. 在 default_sched_stride.c 的官方 lab6 function3 标记位置实现 Stride 调度器。
5. 将 YOUR CODE 替换为学号 2413995，并保留实验标记。
6. 使用项目已有的斜堆接口维护运行队列，不自行替换为其他优先队列。
7. 保留已经完成的 RR 调度器和 Lab 2～5 功能。
8. 不修改官方测试、评分脚本、断言及其预期结果。
9. 不提前实现 FIFO、SJF、CFS 等 Challenge。
10. 遇到编译错误、内核异常或测试失败时，定位并修复真实原因，不使用虚假符号或绕过测试的方式获得通过。

二、输出要求

1. 完成 Stride 调度器全部必需函数。
2. 在 report/report.md 第五部分补充详细的 Stride Scheduling 实现分析。
3. 将本次用户提供的完整四段式 Prompt 原样追加至 report/prompt.md，标题为“Lab 6 · Prompt 4”，不要重新编写或整理 Prompt 内容。
4. 保留已有 Prompt 1～3。
5. 真实执行构建、QEMU 测试和官方评分。
6. 对 Stride 的优先级比例、步长溢出、斜堆操作及时间片管理开展验证。
7. 阶段验收符合要求后独立提交并推送至 origin/lab6。

[RELY]

以下依赖已根据当前 lab6 分支核对。
执行时仍应以本地实际源码为准。

一、调度类接口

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

二、运行队列结构

struct run_queue {
    list_entry_t run_list;
    unsigned int proc_num;
    int max_time_slice;
    skew_heap_entry_t *lab6_run_pool;
};

Stride 主要使用：

- lab6_run_pool：斜堆根节点。
- proc_num：队列进程数量。
- max_time_slice：最大时间片。

三、PCB 中的相关字段

struct run_queue *rq;
int time_slice;
volatile bool need_resched;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;

其中：

lab6_run_pool：进程对应的斜堆节点。
lab6_stride：进程累计步长。
lab6_priority：进程权重或优先级。
time_slice：剩余时间片。
rq：所属运行队列。

四、斜堆节点

struct skew_heap_entry {
    struct skew_heap_entry *parent;
    struct skew_heap_entry *left;
    struct skew_heap_entry *right;
};

typedef struct skew_heap_entry skew_heap_entry_t;

五、斜堆操作

typedef int (*compare_f)(void *a, void *b);

已有接口：

skew_heap_init(...)
skew_heap_merge(...)
skew_heap_insert(...)
skew_heap_remove(...)

其返回类型、参数和行为以 libs/skew_heap.h 为准。

比较函数需要与当前斜堆实现兼容。

当前 skew_heap_merge() 使用：

if (comp(a, b) == -1)

判断第一个节点是否应作为优先根节点。

因此比较函数返回值不能简单假定任意负数都有效，应返回明确的 -1、0 或 1。

六、容器转换

可以使用 to_struct 宏将斜堆节点转换为对应的 proc_struct。

注意区分：

proc->lab6_run_pool：单个进程的斜堆节点。

rq->lab6_run_pool：整个运行队列的斜堆根指针。

七、优先级处理

当前 proc.c 中的 lab6_set_priority() 已实现：

current->lab6_priority =
    (priority == 0) ? 1 : priority;

但新进程的初始 lab6_priority 为 0。

因此 Stride 实现仍须在计算步长时安全处理零优先级，避免除零。

八、调度框架

sched.c 当前默认选择：

sched_class = &default_sched_class;

即 RR 调度器。

default_sched.h 已声明：

extern struct sched_class stride_sched_class;

本阶段应实现该符号。

官方评分会直接调用 stride_sched_class 的接口，因此即使默认调度器仍为 RR，也必须保证 Stride 类可以独立使用。

九、官方测试约束

tools/test_lab6.c 中的 Stride 测试要求：

- stride_sched_class.name 等于 "stride_scheduler"。
- 五个接口函数指针全部非空。
- init 后 proc_num == 0。
- init 后 lab6_run_pool == NULL。
- enqueue 能正确增加队列数量。
- pick_next 选择最小 stride 的进程。
- pick_next 之后，被选中进程的 lab6_stride 必须增加。
- proc_tick 能在时间片耗尽时设置 need_resched。
- dequeue 后队列数量正确。
- 所有进程出队后堆根为 NULL。

特别注意：

本项目的 Stride 测试要求在 pick_next 阶段更新累计 stride，不能把该更新推迟到 dequeue 或 proc_tick。

[GUARANTEE]

必须完成以下函数和对象：

static int
proc_stride_comp_f(void *a, void *b);

static void
stride_init(struct run_queue *rq);

static void
stride_enqueue(struct run_queue *rq,
               struct proc_struct *proc);

static void
stride_dequeue(struct run_queue *rq,
               struct proc_struct *proc);

static struct proc_struct *
stride_pick_next(struct run_queue *rq);

static void
stride_proc_tick(struct run_queue *rq,
                 struct proc_struct *proc);

struct sched_class stride_sched_class;

实现要求：

1. 使用已有斜堆接口完成进程管理。
2. 使用 stride 值作为进程选择依据。
3. 优先级越高，步长增量越小。
4. 正确处理优先级为零的情况。
5. 正确处理 uint32_t 累计 stride 的回绕比较。
6. 保持斜堆结构、进程队列归属和 proc_num 一致。
7. 五个接口必须与 sched_class 兼容。
8. 不破坏已经完成的 RR 调度器。

[SPECIFICATION]

一、proc_stride_comp_f()

Pre-Condition：

- a 和 b 指向有效的进程斜堆节点。
- 节点可以转换为对应的 proc_struct。

Post-Condition：

- 根据两个进程的 lab6_stride 返回比较结果。

Case 1：

若 a 对应进程的 stride 小于 b，则返回 -1。

Case 2：

若两个 stride 相等，则返回 0。

Case 3：

若 a 对应进程的 stride 大于 b，则返回 1。

Requirements：

- 比较应正确考虑 uint32_t 回绕。
- 不得直接依赖普通无符号大小比较处理回绕。
- 对于模 2^32 的差值，可在有效比较距离小于半个取值空间的前提下使用回绕比较。
- 对于恰好相差 2^31 的歧义情况，必须明确处理策略。
- 避免有符号溢出及不必要的实现相关转换。
- 不修改任一进程的 stride。
- 确保返回值适配 skew_heap_merge() 对 -1 的精确判断。

二、stride_init()

Pre-Condition：

- rq 有效。
- 调度器尚未开始管理进程。

Post-Condition：

- rq->lab6_run_pool == NULL。
- rq->proc_num == 0。
- rq 的最大时间片有效。

Requirements：

- 初始化 Stride 使用的运行队列状态。
- 若最大时间片尚未设置，则使用 MAX_TIME_SLICE。
- 不破坏已有 RR 结构。
- 不创建或调度任何进程。

三、stride_enqueue()

Pre-Condition：

- rq 和 proc 有效。
- proc 需要进入运行队列。
- proc 尚未被任何运行队列管理。

Post-Condition：

- proc 的斜堆节点被插入 rq。
- proc->rq 指向 rq。
- rq->proc_num 增加 1。
- 斜堆根指针更新正确。
- 进程拥有合法的时间片。

Case 1：

若 time_slice 位于 (0, max_time_slice]，
则保留剩余时间片。

Case 2：

若 time_slice 小于等于 0 或超过最大值，
则恢复为 max_time_slice。

Requirements：

- 使用 skew_heap_insert。
- 使用 proc_stride_comp_f 比较节点。
- 防止重复入队。
- 确保根节点 parent 指针正确。
- 不在入队时增加累计 stride。
- 保持斜堆最小根性质。

四、stride_dequeue()

Pre-Condition：

- rq 和 proc 有效。
- proc 当前属于 rq。
- proc 的斜堆节点当前位于该队列中。
- proc_num 大于 0。

Post-Condition：

- proc 从斜堆中移除。
- rq->lab6_run_pool 更新正确。
- rq->proc_num 减少 1。
- proc->rq 被清除。
- 被移除节点恢复安全的未入堆状态。

Requirements：

- 使用 skew_heap_remove。
- 正确处理删除根节点、内部节点和最后一个节点。
- 确保删除后斜堆结构合法。
- 防止重复出队及数量下溢。
- 不再次增加进程 stride。
- 不错误清除剩余时间片。

五、stride_pick_next()

Pre-Condition：

- rq 已初始化。
- 斜堆结构合法。

Post-Condition：

- 选取当前累计 stride 最小的进程。
- 对选中的进程增加一次 pass。
- 不直接将该进程移出斜堆。
- 不改变 proc_num。

Case 1：

若斜堆为空，则返回 NULL。

Case 2：

若斜堆非空，则取根节点对应的进程。

步长更新：

pass = BIG_STRIDE / effective_priority

proc->lab6_stride += pass

其中 effective_priority 必须大于零。

Requirements：

- 使用合理的 BIG_STRIDE 常量。
- BIG_STRIDE 的选择应与官方指导书及 uint32_t 的溢出比较方案一致。
- 对零优先级采用安全的有效优先级。
- 避免除零。
- 选择后更新 stride，满足官方测试。
- 不在此函数中直接调用 dequeue。
- 不对其他进程增加 stride。
- 考虑整数除法造成 pass 为零的极端优先级情况，并采取与指导书相容的处理方式。

六、stride_proc_tick()

Pre-Condition：

- rq 和 proc 有效。
- proc 为当前运行的普通进程。

Post-Condition：

- 当前进程消耗一个时钟节拍。
- 时间片耗尽时设置 need_resched。
- 不直接进行上下文切换。

Case 1：

若剩余时间片大于零，则减一。

Case 2：

若减至零，则设置：

proc->need_resched = 1;

Case 3：

若时间片已经为零，则不允许进一步减为负数，并请求重新调度。

Requirements：

- 不修改其他进程时间片。
- 不在 proc_tick 中增加 stride。
- 不在中断处理中直接调用 schedule()。

七、stride_sched_class

Pre-Condition：

- Stride 的五个调度接口已经实现。

Post-Condition：

- 定义全局 stride_sched_class。
- name 为 "stride_scheduler"。
- init、enqueue、dequeue、pick_next、proc_tick 分别绑定对应函数。

Requirements：

- 符号与 default_sched.h 声明一致。
- 不覆盖 RR 的 default_sched_class。
- 支持官方测试直接调用 Stride 调度类。

八、测试与验收

完成实现后执行：

cd /home/fall/oslab/OS

git diff --check

cd code

make clean
make -j2

确认普通内核成功链接。

然后执行：

make grade

记录官方评分的真实输出，包括：

- RR Scheduler 测试
- Stride Scheduler 测试
- priority 程序测试
- 基础内核输出测试
- 最终总分

注意：

官方 grade 测试会注入到临时副本中。
不得修改或规避官方测试。

如果测试失败，定位真实原因并修复。

进一步开展 Stride 专项验证：

1. 空斜堆选择。
2. 单节点插入与删除。
3. 多节点最小 stride 选择。
4. 删除根节点与非根节点。
5. 优先级为零。
6. 时间片耗尽。
7. uint32_t stride 回绕比较。
8. 队列数量和节点归属一致性。
9. 不同优先级的 CPU 时间分配。

对实际调度比例进行验证时，应使用隔离的测试构建或临时工作树启用 Stride。

若修改 sched.c 中的默认调度类用于专项测试，必须在完成测试后恢复原有默认 RR 配置，不得把临时修改意外提交。

不得用 RR 的公平输出冒充 Stride 的比例分配结果。

对于官方 priority.c，五个子进程分别使用优先级 1、2、3、4、5。

在真正启用 Stride 且持续运行的情况下，应检查其 CPU 份额是否大致符合 1:2:3:4:5。

测试结果允许合理波动，但必须报告真实数值。

九、实验报告

在 report/report.md 第五部分补充：

1. Stride Scheduling 的基本原理。
2. pass、priority 和 stride 的关系。
3. 斜堆结构及比较函数。
4. 六个函数的实现分析。
5. 初始化、入队、选择、出队和时钟调度流程。
6. 零优先级、溢出和节点一致性的处理。
7. Stride 与 RR 的差异。
8. 官方评分和专项测试结果。
9. 发现的问题及修复方法。

使用真实测试输出。
不要虚构未运行的结果。

十、提交与推送

完成实现并通过阶段验收后：

- 检查 git diff --check。
- 检查 Git 状态。
- 确认官方测试未被修改。
- 确认临时测试修改已经恢复。
- 确认 RR 功能仍然完整。
- 确认没有无关构建产物。

提交说明：

Lab 6: implement Stride scheduler

推送至：

origin/lab6

不得强制推送。

完成后汇报：

- 修改文件
- Stride 实现情况
- 实际编译结果
- 官方测试结果及分数
- Stride 专项测试结果
- 遗留问题
- Git Commit SHA
- 远程同步状态
- 工作区状态
# Lab 6 · Prompt 5：最终综合验收与实验报告完善

\# Lab 6 · Prompt 5：最终综合验收与实验报告完善\
\
[PROMPT]\
\
任务：\
\
对 /home/fall/oslab/OS 中已完成的 Lab 6 实验进行最终综合验收，检查所有必做练习、官方评分、源码正确性、实验报告与 Prompt 记录。\
\
项目根目录：/home/fall/oslab/OS\
目标分支：lab6\
学号：2413995\
\
当前已完成：\
\
\- 模块一：PCB 调度字段初始化和时钟中断更新。\
\- 模块二：Round Robin 调度器。\
\- 模块三：Stride Scheduling 调度器。\
\
当前模块三本地提交以 git log 实际结果为准，预计以 82ed4bb 开头。\
\
本阶段不再实现新算法，只进行完整检查和必要修复。\
\
操作要求：\
\
1\. 检查 Git 分支、HEAD、工作区状态、本地与远程提交差异。\
2\. 不覆盖任何用户未提交修改。\
3\. 以本地官方 Lab 6 指导书为准，逐项核对全部必做要求。\
4\. 检查模块一、模块二、模块三的真实源码实现。\
5\. 检查时钟中断、调度类接口、RR 队列、Stride 斜堆、系统调用及进程生命周期之间的衔接。\
6\. 检查官方评分和现有专项测试。\
7\. 对发现的真实问题进行最小必要修复，并重新验证。\
8\. 检查 report/report.md 是否覆盖全部必做练习和理解题。\
9\. 检查 report/prompt.md 是否完整保存 Prompt 1～4。\
10\. 不提前实现 FIFO、SJF 或 CFS Challenge。\
\
特别要求：\
\
本阶段禁止执行：\
\
\- git commit\
\- git push\
\- git push --force\
\- git reset --hard\
\- git clean -fd\
\
不得创建新提交、强制覆盖文件、修改远程分支或尝试自动解决 GitHub 网络连接问题。\
\
所有修改保留在本地，最终由用户检查后手动提交和推送。\
\
输出要求：\
\
\- Lab 6 必做要求逐项验收结果。\
\- 各功能模块代码审查结果。\
\- 官方评分和专项验证结果。\
\- 实验报告完整性检查。\
\- Prompt 记录完整性检查。\
\- 遗留问题及修复情况。\
\- 最终 Git 状态。\
\- 建议的手动提交文件和命令。\
\
[RELY]\
\
一、主要源码文件\
\
code/kern/process/proc.c\
code/kern/process/proc.h\
code/kern/trap/trap.c\
code/kern/schedule/sched.c\
code/kern/schedule/sched.h\
code/kern/schedule/default_sched.c\
code/kern/schedule/default_sched_stride.c\
code/kern/schedule/default_sched.h\
code/libs/skew_heap.h\
\
二、实验报告\
\
report/report.md\
report/prompt.md\
\
三、官方测试\
\
code/tools/test_lab6.c\
code/tools/test_lab6.h\
code/tools/grade.sh\
code/tools/inject.py\
code/user/priority.c\
\
四、当前调度框架\
\
struct sched_class 包含：\
\
init\
enqueue\
dequeue\
pick_next\
proc_tick\
\
默认调度类为：\
\
default_sched_class\
\
Stride 调度类为：\
\
stride_sched_class\
\
当前正常构建保持 RR 为默认调度器。\
\
五、重要配置\
\
\#define MAX_TIME_SLICE 5\
\
Stride 的 BIG_STRIDE、比较函数及溢出规则，以已完成源码和官方指导书为准。\
\
六、已报告的验证结果\
\
\- RR 调度器能够正常编译运行。\
\- Stride 调度器能够正常编译运行。\
\- 官方综合评分为 60/60。\
\- Stride 隔离模拟调度 15000 次，计数为\
&#x20; 1000 2000 3000 4000 5000。\
\- 模块三为解决官方 priority 运行时间冲突，\
&#x20; 调整过 DEBUG_GRADE 的终止时钟条件。\
\
上述为历史记录，本阶段必须重新核实，不得直接当作最新测试结果。\
\
[GUARANTEE]\
\
本阶段必须检查和完成：\
\
1\. 全部 Lab 6 必做源码检查。\
2\. RR 和 Stride 调度器接口检查。\
3\. 时间片及 need_resched 行为检查。\
4\. Stride 优先级与回绕比较检查。\
5\. 官方 make grade 回归测试。\
6\. DEBUG_GRADE 终止条件审查。\
7\. 实验报告与指导书逐项对照。\
8\. Prompt 1～4 完整性检查。\
9\. 提交文件和工作区清洁性检查。\
10\. 最终验收结论。\
\
不要求实现 Challenge。\
\
不允许修改官方评分脚本或测试断言。\
\
不允许自动 Git 提交和推送。\
\
[SPECIFICATION]\
\
一、源码完整性\
\
Pre-Condition：\
\
模块一至模块三均已实现。\
\
Post-Condition：\
\
核实所有必做接口均有真实实现，并且与现有调度框架兼容。\
\
检查：\
\
\- PCB 初始化是否完整。\
\- 时钟中断是否正确交给调度类。\
\- RR 入队、出队及时间片行为是否正确。\
\- Stride 斜堆是否保持一致性。\
\- stride 计算及回绕比较是否正确。\
\- 优先级为零时是否安全。\
\- 进程调度和退出流程是否正常。\
\
发现真实错误时允许最小修复，但必须说明原因。\
\
二、DEBUG_GRADE 终止条件\
\
重点检查模块三对评分终止条件的修改。\
\
核对：\
\
1\. 原始官方框架的终止逻辑。\
2\. priority.c 的 MAX_TIME 和实际退出条件。\
3\. 100 ticks 与 300 ticks 对应的真实运行时间。\
4\. 终止条件修改是否仅影响 DEBUG_GRADE。\
5\. 普通 QEMU 启动是否保持原行为。\
6\. 是否存在更小且正确的兼容性修复方案。\
7\. 修改是否影响其他测试或已有功能。\
\
如果现有方案正确，则保留并在实验报告中解释。\
\
如果存在缺陷，则进行最小修复并重新测试。\
\
不得通过修改官方测试或伪造预期输出解决问题。\
\
三、官方综合验证\
\
实际执行：\
\
cd /home/fall/oslab/OS\
git diff --check\
\
cd code\
make clean\
make -j2\
make grade\
\
要求：\
\
\- 确认默认内核能够完整构建。\
\- 确认 RR Scheduler 测试结果。\
\- 确认 Stride Scheduler 测试结果。\
\- 确认 priority 测试结果。\
\- 确认基础内核输出测试结果。\
\- 记录实际评分和完整失败原因。\
\
目标是官方 60/60。\
\
如果未达到满分，必须调查失败原因。\
不得直接修改评分脚本或测试断言。\
\
四、专项验证\
\
复核已有 Stride 专项测试记录：\
\
\- 空队列\
\- 单节点\
\- 多节点\
\- 根节点删除\
\- 非根节点删除\
\- 零优先级\
\- 时间片耗尽\
\- 无符号 stride 回绕\
\- 运行队列数量一致性\
\- 不同优先级的 CPU 份额\
\
如果已有可靠日志，核对日志与源码、测试命令及提交状态的对应关系。\
\
必要时重新运行隔离测试。\
\
临时测试不得进入最终提交。\
\
五、实验报告检查\
\
按照官方 Lab 6 指导书逐项检查：\
\
report/report.md\
\
重点检查：\
\
1\. 实验目标和实现内容。\
2\. 调度框架设计与实现。\
3\. RR 调度算法。\
4\. Stride Scheduling 算法。\
5\. 指导书规定的理解题及其回答。\
6\. 关键数据结构和函数分析。\
7\. 实际编译与运行结果。\
8\. 官方评分和专项测试。\
9\. 错误定位及修复过程。\
10\. 算法对比与总结。\
\
检查是否存在：\
\
\- 必做内容遗漏。\
\- 公式或算法错误。\
\- 与代码不一致的描述。\
\- 已过时的“尚未实现”陈述。\
\- 重复或矛盾的测试记录。\
\- 缺乏证据的满分声明。\
\
允许修正和完善报告，但必须保留真实实验历史。\
\
六、Prompt 完整性\
\
检查：\
\
report/prompt.md\
\
确认 Prompt 1～4 均完整保存。\
\
不需要重新生成或重新组织四段式 Prompt。\
\
不得覆盖原始用户提示词。\
\
本次 Prompt 5 由用户提供，也应原样追加保存，不得自行改写四段式内容。\
\
七、最终 Git 检查\
\
执行：\
\
git status\
git diff --check\
git diff --stat\
git log -5 --oneline\
git fetch origin lab6\
\
如果 git fetch 因网络问题失败，只记录原因，不反复修改网络配置，不影响本地审核。\
\
核实：\
\
\- 所有正式源码修改均已保存。\
\- 官方测试无非法修改。\
\- 临时测试没有进入仓库。\
\- 没有构建产物或无关文件。\
\- 没有误改其他分支。\
\
本阶段不执行 git add、git commit 或 git push。\
\
最后报告用户需要手动提交哪些文件。\
\
八、最终输出\
\
请给出完整验收结果，包括：\
\
1\. Lab 6 必做要求覆盖情况。\
2\. 源码检查结论。\
3\. 实际官方评分。\
4\. 专项测试结论。\
5\. DEBUG_GRADE 修复审查结论。\
6\. 报告完整性与准确性。\
7\. Prompt 记录完整性。\
8\. 是否存在遗留问题。\
9\. 本地和远程 Git 状态。\
10\. 建议的手动提交和推送命令。\
\
所有结论必须基于实际文件和运行结果。\
\
不得自动提交、推送或声称远程同步完成。\
