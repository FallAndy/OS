# Lab 5 · Prompt 1：官方实验框架整合

## [PROMPT]

**任务：**

在当前操作系统项目中整合 2026 年 riscv64-ucore Lab 5 官方初始框架，为后续实现用户程序、系统调用和用户进程管理做好准备。

当前环境：

- 正式工作目录：`/home/fall/oslab/OS`
- 当前 Git 分支：`lab5`
- 当前基准提交：`cca5ca2`
- 现有实验代码目录：`/home/fall/oslab/OS/code`
- 官方 Lab 5 框架：`/home/fall/oslab/labcode-source/lab5/source/lab5_new`
- Lab 4 完整归档：`/home/fall/oslab/archive/lab4`
- Lab 4 备用 Stash：`3ee4da0872929d1fa78361587b8f975cdfaa19ff`

**操作要求：**

1. 首先检查工作目录、Git 分支和工作区状态，必须确认当前位于 `lab5`。
2. 检查官方 Lab 5 框架的实际文件结构，并将其与当前项目 `code/` 目录进行比较。
3. 分析新增文件、发生变化的文件以及接口变化。
4. 将官方 Lab 5 的必要初始框架整合到 `code/`，包括新增的内核模块、用户程序、头文件和构建配置。
5. 保留此前 Lab 2～Lab 4 已经完成的功能，避免官方框架中的空实现覆盖已有正确代码。
6. 对官方框架中的 `lab2`、`lab3`、`lab4`、`lab5` 和 `YOUR CODE` 标记进行检查，识别哪些属于历史实验代码迁移、哪些是 Lab 5 待实现练习。
7. 本阶段只完成框架整合，暂时不实现 Lab 5 的正式练习、COW Challenge 或双 GDB 调试。
8. 必须修改真实工程文件，不能只输出建议或代码片段。
9. 不修改官方测试，不伪造测试结果，不自动提交或推送 Git。

**输出要求：**

完成后给出文件变更清单、编译结果、未解决问题，以及下一阶段需要实现的功能清单。

## [RELY]

本次任务可以依赖以下工程内容，所有符号和接口均须通过实际源码确认。

**已有内核：**

- `kern/mm/`：物理内存管理、页表、虚拟内存管理
- `kern/trap/`：异常入口、Trap Frame、中断处理
- `kern/process/`：PCB、内核线程、上下文切换
- `kern/schedule/`：线程调度
- 现有 Makefile、链接脚本和测试配置

**Lab 5 官方新增内容：**

- 用户进程创建和装载相关代码
- 系统调用入口及分发代码
- 用户态程序和用户态库
- 用户地址空间复制相关框架
- 进程退出、等待与回收相关框架
- Lab 5 构建和测试配置

**实验指导书：**

优先参考 `/home/fall/oslab/OS/docs/course-guide/lab5/` 中的实际指导书文件；如果该目录不存在，可在 Lab 4 归档的 `docs/course-guide/lab5/` 中查找。

参考 Lab 5《练习》《项目组成》《用户进程管理》等章节，区分框架提供的内容与学生需要完成的练习。

## [GUARANTEE]

本阶段必须完成以下交付。

**1. 完整的 Lab 5 初始工程**

- 现有 `code/` 中包含官方 Lab 5 所需的文件。
- 所需头文件、用户程序和构建规则保持一致。
- 不存在因错误合并造成的文件或接口缺失。

**2. 已有成果保留**

- 保留 Lab 2 的物理内存管理、页表和已实现的扩展功能。
- 保留 Lab 3 的中断与异常处理功能。
- 保留 Lab 4 的内核线程、调度和进程管理功能。
- 不将 Lab 4 中误修改的 `vmm.c` 注释重新带入工程。

**3. Lab 5 练习框架保留**

必须保留官方尚待实现的功能接口和标记。

重点检查：

- `kern/trap/trap.c`
- `kern/trap/trapentry.S`
- `kern/syscall/syscall.c`
- `kern/process/proc.c`
- `kern/mm/vmm.c`
- `kern/mm/pmm.c`

不在本阶段补全正式练习。

**4. 工程整合记录**

创建：

`report/lab5_framework_integration.md`

记录实际修改、文件比较、构建测试及尚待实现的功能。

所有关键代码文件的公开函数接口必须与实际头文件保持一致。对于本阶段没有新增实现的函数，不允许人为更改其签名。

## [SPECIFICATION]

### 功能一：框架识别和差异检查

**Pre-Condition：**

- 当前目录是 `/home/fall/oslab/OS`。
- 当前分支为 `lab5`。
- 官方 Lab 5 初始框架存在。

**Post-Condition：**

- 已识别官方框架的完整文件结构。
- 已识别官方框架和当前工程之间的差异。
- 已确定哪些文件可以直接新增、哪些文件需要合并。

**Case 1：官方新增文件**

如果文件在当前工程中不存在，应根据构建依赖和实验要求添加。

**Case 2：双方均存在的文件**

必须比较实际代码。

保留已有正确实现，补充 Lab 5 必要接口，不得直接覆盖已有成果。

**Case 3：存在接口冲突**

不能确定正确处理方式时，保留代码并记录冲突，不得强制覆盖。

### 功能二：框架整合

**Pre-Condition：**

已经完成差异检查。

**Post-Condition：**

- 完成官方 Lab 5 框架整合。
- 保留此前实验成果。
- Lab 5 新增模块已经正确进入工程。
- 所有待完成练习仍保持可识别状态。

**Requirements：**

- 不删除原有核心功能。
- 不提前完成正式练习。
- 不删除 `lab5` 和 `YOUR CODE` 等实验标记。
- 不引入无关依赖。
- 不修改官方测试。
- 不通过跳过错误来伪造编译成功。

### 功能三：工程验证

**Pre-Condition：**

框架整合已完成。

**Post-Condition：**

- 可以准确判断是否存在文件缺失、接口冲突和构建规则错误。
- 明确区分框架整合问题与未实现练习造成的问题。

**Case 1：编译成功**

记录实际命令、结果和关键输出。

**Case 2：编译失败**

分析错误。

如果由框架整合错误造成，应修复并重新测试。

如果由尚未完成的 Lab 5 练习造成，应记录对应函数和错误，不得提前实现练习来掩盖问题。

### 功能四：记录和检查

**Post-Condition：**

在 `report/lab5_framework_integration.md` 中记录：

1. 工作区和 Git 分支。
2. 官方框架与现有工程的文件差异。
3. 新增及修改文件。
4. Lab 2～Lab 4 功能的保留情况。
5. 编译和静态检查结果。
6. 尚未实现的 Lab 5 函数。
7. 遗留问题和下一步建议。

最终执行并展示：

```bash
git status --short
git diff --stat
git diff --check
```

确保修改范围符合本次任务。

**注意：本次不执行 `git commit` 或 `git push`，也不修改任何 Lab 4 归档文件。**

---


# Lab 5 · Prompt 2：用户态系统调用功能

## [PROMPT]

**任务：**

根据 2026 年 riscv64-ucore Lab 5 实验指导书，完成功能模块一：用户态系统调用功能。

主要修改：

- `code/kern/trap/trap.c`
- `code/kern/syscall/syscall.c`

目标是建立完整的系统调用分发逻辑，使用户程序通过 `ecall` 发起的请求能够被内核正确识别、分发和处理，并将返回结果写回用户态寄存器。

**操作要求：**

1. 确认当前目录为 `/home/fall/oslab/OS`，分支为 `lab5`。
2. 阅读上述两个文件及相关头文件、用户态系统调用封装，确认真实接口。
3. 按照下方行为规格修改工程中的实际代码，不要仅输出代码片段。
4. 保留此前 Lab 2、Lab 3、Lab 4 的已有实现。
5. 只实现功能模块一。不要提前实现 `do_fork()`、`do_execve()`、`do_exit()` 等后续模块的具体逻辑。
6. 不修改官方测试和用户态系统调用编号。
7. 保留代码中的 `lab5` 练习标记。暂时保留 `YOUR CODE` 标记，最终提交前再按老师要求替换为学号。
8. 不执行 Git Commit 或 Push。

**输出要求：**

直接修改文件，完成静态检查和可执行的验证，并记录实际结果与尚未解决的依赖。

## [RELY]

本模块可依赖以下代码和数据结构。使用前必须检查实际定义、签名及权限约束，不得假定它们与其他 ucore 版本完全一致。

**1. 系统调用约定**

根据指导书及用户态封装：

- `a0`：系统调用编号。
- `a1`～`a5`：最多五个系统调用参数。
- `a0`：系统调用返回值。
- `ecall`：触发系统调用异常。

相关文件：

- `code/libs/unistd.h`
- `code/user/libs/syscall.c`
- `code/kern/syscall/syscall.c`

**2. 异常处理与进程现场**

- `struct trapframe`
- `struct pushregs`
- `current`
- `current->tf`
- `sepc`、`scause`、`sstatus`
- `CAUSE_USER_ECALL`
- `exception_handler()`
- `print_trapframe()`

**3. 内核功能入口**

按照真实工程已有接口调用：

- `do_exit()`
- `do_fork()`
- `do_wait()`
- `do_execve()`
- `do_yield()`
- `do_kill()`
- `cputchar()`
- `user_mem_check()`
- 当前进程 PID 与页表查询或输出接口

如果后续练习的函数尚未实现，应保留对其真实接口的调用，并记录依赖，不允许添加虚假实现。

## [GUARANTEE]

必须实现或修改以下指导书指定的函数，签名以当前工程实际声明为准：

```c
// code/kern/trap/trap.c
void exception_handler(struct trapframe *tf);

// code/kern/syscall/syscall.c
void syscall(void);

static int sys_exit(uint64_t arg[]);
static int sys_fork(uint64_t arg[]);
static int sys_wait(uint64_t arg[]);
static int sys_exec(uint64_t arg[]);
static int sys_yield(uint64_t arg[]);
static int sys_kill(uint64_t arg[]);
static int sys_getpid(uint64_t arg[]);
static int sys_putc(uint64_t arg[]);
static int sys_pgdir(uint64_t arg[]);
```

允许根据实际需要添加模块内部 `static` 辅助函数，但不允许随意改变公开接口。

上述函数必须作为一个完整的功能模块实现，不得只补全 `sys_exit()` 等第一个编译报错位置。

## [SPECIFICATION]

### 1. exception_handler()

**Pre-Condition：**

- 内核已经完成 Trap 入口的现场保存。
- 参数 `tf` 指向当前有效的 Trap Frame。
- Trap Frame 包含异常原因及异常发生时的指令地址。

**Post-Condition：**

- 用户态系统调用异常被正确识别和分发。
- 系统调用完成后不会重复执行同一条 `ecall`。
- 其他异常类型的原有处理逻辑不被破坏。

**Case 1：用户态系统调用异常**

当异常原因为 `CAUSE_USER_ECALL` 时，按照 RISC-V 指令长度正确推进保存的异常返回地址，然后调用 `syscall()`。

**Case 2：其他异常**

保留原有异常处理行为，不允许把普通异常误判为系统调用，也不能无条件修改其返回地址。

**Requirements：**

异常处理必须与当前 Trap Frame 和既有 Trap 返回机制兼容。

### 2. syscall()

**Pre-Condition：**

- 当前进程具有有效的系统调用执行现场。
- 系统调用号和参数已经通过用户态调用约定保存。

**Post-Condition：**

- 请求被正确分发到对应的 `sys_*` 函数。
- 能正常返回的系统调用，其返回值正确写入 Trap Frame 中的 `a0`。
- 非法请求不能执行错误的内核函数。

**Case 1：有效且受支持的系统调用号**

读取系统调用号，按照官方编号进行分发，从约定寄存器取得参数并执行处理函数。

**Case 2：非法或不受支持的系统调用号**

不得越界访问分发表，不得调用空函数指针；应按照工程既有错误码约定返回失败。

**Requirements：**

必须核对 `libs/unistd.h` 的系统调用编号，不能自行重新编号。分发表检查应包含数组边界和处理函数是否存在两项条件。

### 3. sys_exit()

**Pre-Condition：**

用户程序请求结束当前进程，并提供退出码。

**Post-Condition：**

退出请求正确转交进程管理层。

**Case 1：正常退出请求**

正确传递退出码并调用现有 `do_exit()` 接口。

**Requirements：**

不得自行释放 PCB 或绕过进程退出状态机。正常的进程退出不应再返回原用户执行流。

### 4. sys_fork()

**Pre-Condition：**

当前进程具有有效 Trap Frame。

**Post-Condition：**

进程复制请求传递到内核的 `do_fork()`。

**Case 1：复制成功**

父进程获得新建子进程的 PID；子进程的返回值为 0。由后续进程管理实现保证子进程的实际上下文。

**Case 2：复制失败**

向用户程序返回内核约定的错误码。

**Requirements：**

不得在系统调用包装层重复实现 PCB 分配或地址空间复制。

### 5. sys_wait()

**Pre-Condition：**

用户程序提供需要等待的进程标识及可选的退出状态保存地址。

**Post-Condition：**

等待请求正确进入 `do_wait()`，并向用户程序返回结果。

**Case 1：参数合法**

调用进程等待接口，遵循现有的等待和回收语义。

**Case 2：用户指针无效**

不得直接访问非法用户地址，必须按照现有用户内存检查机制处理。

**Requirements：**

状态保存指针的验证和实际写入应与 `do_wait()` 的实现约定一致，避免重复检查或错误的直接解引用。

### 6. sys_exec()

**Pre-Condition：**

用户程序请求以新的程序映像替换当前进程映像。

**Post-Condition：**

正确解释系统调用参数，并交由 `do_execve()` 执行程序替换。

**Case 1：参数合法**

根据真实用户态封装确定程序名、长度、程序二进制及其大小等参数的位置，调用对应内核接口。

**Case 2：用户地址无效或长度异常**

不得直接读取非法用户内存，应按照工程现有的检查及错误码约定处理。

**Requirements：**

不能在系统调用包装层重复实现 ELF 加载，也不能将用户地址错误地当作内核可信地址使用。

### 7. sys_yield()

**Pre-Condition：**

当前存在有效运行进程。

**Post-Condition：**

主动让出 CPU 的请求正确传递给调度相关接口。

**Case 1：正常请求**

调用 `do_yield()`，并按照现有接口约定返回执行结果。

**Requirements：**

本函数不直接实现调度算法。

### 8. sys_kill()

**Pre-Condition：**

用户程序提供目标 PID。

**Post-Condition：**

终止指定进程的请求被正确传递给 `do_kill()`。

**Case 1：目标合法**

按照当前进程管理实现请求终止目标进程。

**Case 2：目标不存在或不允许终止**

返回对应错误，不得修改其他进程。

**Requirements：**

不得绕过既有进程状态转换机制。

### 9. sys_getpid()

**Pre-Condition：**

当前进程 PCB 有效。

**Post-Condition：**

返回当前进程的 PID。

**Requirements：**

不得重新分配 PID，也不得修改进程状态。

### 10. sys_putc()

**Pre-Condition：**

用户程序提供一个待输出的字符值。

**Post-Condition：**

通过现有控制台输出接口完成字符输出，并返回符合系统调用约定的结果。

**Case 1：正常字符输出**

正确提取字符参数，并调用 `cputchar()` 或实际工程中的等价接口。

**Requirements：**

不得直接调用用户态控制台函数，也不能自行绕过已有输出路径操作硬件。

### 11. sys_pgdir()

**Pre-Condition：**

当前进程及相关页表信息处于有效状态。

**Post-Condition：**

按照 Lab 5 官方代码约定完成页表查看功能。

**Case 1：存在可供查看的页表**

调用已有的页表检查或输出接口，提供符合当前实验设计的结果。

**Case 2：相关页表不可用**

安全处理，不得解引用空指针或非法地址。

**Requirements：**

实现以官方框架中的 `SYS_pgdir` 语义为准，不自行设计新的页表显示协议。

### 12. 综合验证

**Pre-Condition：**

已实现上述系统调用模块。

**Post-Condition：**

必须完成能够独立进行的编译和检查。

执行：

```bash
git diff --check
make -j2
```

如完整构建失败，继续判断失败来源。

**Case 1：系统调用模块自身编译错误**

必须修复类型、声明、调用约定等错误，并重新编译。

**Case 2：后续 Lab 5 模块尚未实现**

如完整编译或链接因为 `do_execve()`、`do_wait()`、`do_exit()` 等后续功能而失败，应明确列出具体错误和依赖关系。

不得通过临时空实现、修改测试或屏蔽链接错误来制造成功结果。

**Case 3：能够完整构建**

可以执行现有测试，但必须如实记录失败项，不能要求尚未完成的其他模块通过测试。

**Requirements：**

- 对所有系统调用核查参数寄存器、返回值和错误路径。
- 检查用户指针是否被安全处理。
- 检查 `ecall` 返回地址调整是否正确。
- 检查非法系统调用号是否被正确拒绝。
- 确保不存在分发表越界、非法地址访问或错误引用未实现接口的问题。
- 不修改官方测试。

### 13. Prompt 与实验记录

根据课程要求，将本次提示词追加到 `report/prompt.md`，保留已有内容，不得覆盖历史记录。

同时将以下内容记录到 `report/report.md`，或现有 Lab 5 的独立实验记录中：

- 功能模块一的任务与设计。
- 核心函数及调用关系。
- 重要 Pre/Post-Condition。
- 实际修改的文件。
- 编译及测试结果。
- 发现的问题和修复过程。
- 与尚未完成模块的依赖关系。

不要编造不存在的错误修复过程或测试通过结果。

### 14. 最终交付

完成后，请总结：

1. 已实现的全部函数。
2. 修改文件及其主要变化。
3. 系统调用分发和参数传递机制。
4. 编译与测试结果。
5. 仍未完成的后续依赖。
6. 下一阶段工作建议。

不执行 `git commit`，不执行 `git push`。

---


# Lab 5 · Prompt 3：创建并加载第一个用户进程

## [PROMPT]

你是一名熟悉 RISC-V RV64、ucore 内核、ELF 装载、虚拟内存管理及用户态/内核态切换的操作系统开发专家。

### 一、任务目标

根据 2026 年 riscv64-ucore Lab 5 实验指导书，完成**功能模块二：创建并加载第一个用户进程**。

本模块需要在 Lab 4 内核线程管理的基础上，实现从内核线程到第一个用户程序的完整启动流程：

`proc_init() → init_main() → user_main() → kernel_execve() → do_execve() → load_icode() → __trapret → sret → 用户程序`

同时，完善 `do_wait()` 和用户态/内核态 Trap 返回逻辑，确保父进程能够正确等待子进程结束。

### 二、工作环境

- 工作目录：`/home/fall/oslab/OS`
- Git 分支：`lab5`
- 内核代码：`code/`
- 官方 Lab 5 框架：`/home/fall/oslab/labcode-source/lab5/source/lab5_new`
- 实验记录：`report/lab5_report.md`
- Prompt 记录：`report/prompt.md`

开始前必须检查实际工作区和 Git 状态。此前功能模块一已经产生未提交修改，必须保留这些修改，不得要求工作区必须干净。

### 三、修改范围

主要涉及：

- `code/kern/process/proc.c`
- `code/kern/trap/trapentry.S`

如果确实需要修改相关头文件或其他辅助文件，应先分析必要性，并在最终报告中说明。

### 四、总体要求

1. 严格以本课程 Lab 5 指导书和实际源码为依据。
2. 实现整个功能模块，而不是只补全第一个编译错误。
3. 保留 Lab 2～Lab 4 的已有功能，以及刚完成的模块一。
4. 不提前实现模块三的用户进程复制功能，也不提前实现模块四的 `do_exit()`、`do_yield()`、`do_kill()`。
5. 不修改官方评分脚本、测试程序或注入脚本。
6. 保留 `lab5` 和 `YOUR CODE` 等实验标记，最终提交前再处理学号替换。
7. 实际修改工程文件，并进行编译、静态检查和可运行部分的测试。
8. 不执行 `git commit`、`git push` 或破坏性 Git 操作。

## [RELY]

所有依赖均需要通过实际文件确认其定义、调用约定及返回语义。

### 一、进程管理

依赖：

- `struct proc_struct`
- `struct context`
- `struct trapframe`
- `current`
- `idleproc`
- `initproc`
- `proc_init()`
- `do_fork()`
- `setup_kstack()`
- `copy_thread()`
- `set_proc_name()`
- `get_proc_name()`
- `schedule()`
- `wakeup_proc()`

以及进程状态、进程树、链表和等待状态相关结构。

### 二、虚拟内存

依赖：

- `struct mm_struct`
- `struct vma_struct`
- `mm_create()`
- `mm_map()`
- `mm_destroy()`
- `setup_pgdir()`
- `exit_mmap()`
- `put_pgdir()`
- `pgdir_alloc_page()`
- `page_insert()`
- `user_mem_check()`

根据实际代码确认页表激活接口、内存权限转换规则和引用计数操作。

### 三、ELF 与用户空间

依赖实际工程中的 ELF 头、程序头和用户地址空间布局定义。

重点检查：

- `struct elfhdr`
- `struct proghdr`
- ELF 加载段及权限定义
- `USTACKTOP`
- `USTACKSIZE`
- `KSTACKSIZE`
- `PTE_U`
- `PTE_R`、`PTE_W`、`PTE_X`、`PTE_V`

### 四、RISC-V Trap 返回

依赖：

- `SAVE_ALL`
- `RESTORE_ALL`
- `__trapret`
- `forkrets`
- `sret`
- `sscratch`
- `sstatus`
- `sepc`
- `SSTATUS_SPP`
- `SSTATUS_SPIE`

以及 `struct trapframe` 的实际寄存器布局。

### 五、用户程序镜像

依赖：

- `KERNEL_EXECVE`
- `KERNEL_EXECVE2`
- 官方嵌入的用户程序二进制符号
- `code/user/` 中的测试程序和用户态库

不得自定义与官方构建流程不一致的用户程序加载协议。

## [GUARANTEE]

必须按照指导书实现或完善以下函数：

```c
// kern/process/proc.c

static int init_main(void *arg);

static struct proc_struct *alloc_proc(void);

int kernel_thread(int (*fn)(void *),
                  void *arg,
                  uint32_t clone_flags);

int do_wait(int pid, int *code_store);

static int user_main(void *arg);

static int kernel_execve(const char *name,
                         unsigned char *binary,
                         size_t size);

int do_execve(const char *name,
              size_t len,
              unsigned char *binary,
              size_t size);

static int load_icode(unsigned char *binary,
                      size_t size);
```

同时完善：

```asm
# kern/trap/trapentry.S
.macro RESTORE_ALL
    # 按当前实际 Trap Frame 布局实现
.endm
```

如果 `SAVE_ALL` 与新的返回逻辑不兼容，允许进行必要的配套修正。

函数签名、宏和结构体必须以实际项目为准，不得修改已经公开的接口来回避错误。

## [SPECIFICATION]

### 功能一：alloc_proc() 与 kernel_thread()

**Pre-Condition：**

内核已经初始化基本的内存管理和进程管理结构。

**Post-Condition：**

`alloc_proc()` 返回正确初始化的 PCB。

`kernel_thread()` 能够将内核函数及其参数转换为可调度的内核线程，并保持 Lab 4 原有行为。

**Case 1：正常创建**

正确初始化 PCB、内核栈、Trap Frame 和 Context，保证新线程首次被调度时能够从指定函数开始执行。

**Case 2：分配失败**

返回正确错误码，释放已经分配的资源，不留下无效 PCB。

**Requirements：**

尽可能保留 Lab 4 已通过测试的实现，只修改 Lab 5 确实新增的初始化需求。

### 功能二：init_main()

**Pre-Condition：**

`initproc` 已经由内核进程初始化流程创建，并开始运行。

**Post-Condition：**

能够创建执行 `user_main()` 的新内核线程，并等待其完成后续用户程序执行流程。

**Case 1：创建成功**

获得新线程 PID，并按照指导书通过 `do_wait()` 等待。

**Case 2：创建失败**

正确处理错误，不得等待不存在的进程。

**Requirements：**

不能将 `init_main()` 简单替换为直接运行用户 ELF 程序的函数；需要保留指导书规定的启动层次。

### 功能三：user_main()

**Pre-Condition：**

当前线程是由 `init_main()` 创建的内核线程。

**Post-Condition：**

能够通过官方嵌入的用户程序二进制符号调用 `kernel_execve()`，准备将当前内核线程转换为用户进程。

**Case 1：正常程序装载**

按照官方初始测试配置选择用户程序，调用 `KERNEL_EXECVE` 或对应封装。

**Case 2：装载失败**

按照实际接口返回错误，不得继续执行未初始化的用户程序入口。

**Requirements：**

用户程序必须来自官方构建产物，不能通过硬编码任意物理地址模拟执行。

### 功能四：kernel_execve()

**Pre-Condition：**

当前位于内核态，已经获得合法程序名、二进制地址及长度。

**Post-Condition：**

成功装载后，当前执行流能够通过正确的 Trap 返回路径进入用户态执行。

**Case 1：装载成功**

构造或正确使用可恢复的 Trap Frame，通过 `__trapret` 所对应的恢复流程进入新程序。

**Case 2：装载失败**

返回真实错误码，不得在地址空间或 Trap Frame 无效时尝试返回用户态。

**Requirements：**

必须解决指导书特别强调的问题：直接调用 `do_execve()` 并普通返回，并不能让当前内核执行流自动进入用户态。

不能仅在代码中修改 `sepc` 就认为用户态切换已经完成。

### 功能五：do_execve()

**Pre-Condition：**

当前进程具有有效 PCB，参数表示需要加载的新程序。

**Post-Condition：**

成功时，当前进程的程序映像、虚拟地址空间、页表和执行上下文均与新程序一致。

**Case 1：当前进程没有独立用户地址空间**

能够为新程序创建用户地址空间。

**Case 2：当前进程已经具有旧用户地址空间**

正确处理旧地址空间及其引用计数，按照指导书语义完成替换。

**Case 3：程序参数或加载过程不合法**

返回约定错误码，避免资源泄漏、非法页表状态或悬空指针。

**Requirements：**

对程序名、二进制数据、长度以及涉及用户指针的情况进行必要检查。

不得在失败时继续使用已经销毁的执行映像。

### 功能六：load_icode()

**Pre-Condition：**

传入的二进制数据及长度可以用于尝试解析 ELF 文件。

**Post-Condition：**

成功时建立完整用户程序运行环境，包括：

- 新的用户地址空间及页表。
- ELF 可加载段对应的内存映射。
- 代码段和数据段内容。
- 正确清零的 BSS 部分。
- 合法用户栈。
- 指向用户程序入口的 Trap Frame。
- 正确的用户态权限与处理器状态。

**Case 1：合法 ELF**

验证 ELF 头及程序头，根据加载段的虚拟地址、文件大小、内存大小和权限完成映射。

保证 `p_memsz` 大于 `p_filesz` 的部分正确清零。

**Case 2：非法 ELF**

包括错误 ELF 标识、越界程序头、非法段大小、地址溢出或非法用户地址范围等，应安全拒绝。

**Case 3：内存分配失败**

清理已经创建的内存对象和映射，避免物理页泄漏。

**Requirements：**

- 必须正确设置用户 PTE 权限。
- 必须正确设置 `sepc` 为用户程序入口。
- 必须正确设置用户栈指针。
- 必须确保 `sstatus.SPP` 对应返回 U-mode。
- 必须根据课程框架要求设置 `SPIE` 等必要状态位。
- 不能将用户程序放入内核栈中执行。
- 不得让用户页获得不必要的内核访问权限。

### 功能七：RESTORE_ALL

**Pre-Condition：**

当前栈上有按照工程实际布局保存的 Trap Frame。

**Post-Condition：**

能够正确恢复寄存器和处理器状态，并与 `sret` 配合返回正确的特权级。

**Case 1：返回内核态**

保持 Lab 3 原有内核异常返回的正确性，不能破坏内核栈和寄存器。

**Case 2：返回用户态**

正确处理：

- 用户态寄存器恢复。
- 用户栈指针恢复。
- 内核栈指针保存。
- `sscratch` 状态维护。
- `sstatus` 和 `sepc` 恢复。

**Requirements：**

需要与 `SAVE_ALL` 的入栈方式、`struct trapframe` 布局严格一致。

参考指导书中有关 `sscratch` 和内核栈的设计，但应结合实际代码检查，不能直接复制一段可能与当前工程不匹配的汇编。

### 功能八：do_wait()

**Pre-Condition：**

当前进程具有有效的进程控制块和父子进程关系。

**Post-Condition：**

能够等待符合条件的子进程退出，并回收已经处于僵尸态的子进程资源。

**Case 1：指定 PID**

等待指定的、属于当前进程的子进程。

**Case 2：PID 为 0**

按照课程约定等待任意符合条件的子进程。

**Case 3：没有符合条件的子进程**

返回对应错误码，不能永久阻塞。

**Case 4：子进程已经退出**

取得退出状态，正确解除进程关系并回收相应资源。

**Case 5：子进程仍在运行**

按照等待状态机制使父进程睡眠，等待退出通知后重新检查。

**Requirements：**

- 使用真实的进程树和等待状态结构。
- 正确处理 `code_store` 的用户内存合法性。
- 不得重复释放子进程资源。
- 不得回收仍然运行的子进程。
- 必须与后续模块四的 `do_exit()` 设计兼容。

### 功能九：模块边界与集成

本阶段不实现：

- `copy_mm()`、`dup_mmap()`、`copy_range()` 的用户地址空间复制逻辑。
- 模块三要求的完整用户进程 `fork()`。
- 模块四要求的 `do_exit()`、`do_yield()`、`do_kill()`。
- Copy on Write Challenge。

如果当前构建仍然因为这些函数未实现而失败，必须如实说明，不得通过空函数、伪造返回值或修改官方测试绕过错误。

允许为保证本模块正确工作而修复直接相关的接口适配问题，但必须记录修改原因。

### 功能十：编译与验证

完成代码后执行：

```bash
git diff --check
make -j2
```

并针对实际修改文件执行必要的独立编译检查。

**Case 1：本模块出现编译或链接错误**

查明错误并修复。

**Case 2：后续模块缺失导致最终链接失败**

说明具体缺失符号及对应功能模块，保留真实结果。

**Case 3：内核成功构建**

可以执行 `make qemu` 和可运行的官方测试，记录输出及执行状态。

**Requirements：**

需要重点验证：

- Lab 4 内核线程创建与调度是否受到破坏。
- Trap 返回是否正确区分 S-mode 与 U-mode。
- ELF 程序段权限和 BSS 是否正确。
- 地址空间切换后是否使用正确的页表。
- `do_wait()` 是否正确维护父子关系与资源回收。
- 是否存在内存泄漏、重复释放或无效栈指针。

不要声称仅通过编译就证明首次进入用户态成功。

### 功能十一：实验报告和 Prompt 记录

将本次完整提示词追加到：

`report/prompt.md`

将实际实现过程记录到：

`report/lab5_report.md`

至少包括：

1. 模块二的设计目标。
2. 核心函数及其作用。
3. 第一个用户程序从创建到运行的调用流程。
4. ELF 装载和用户地址空间布局。
5. `RESTORE_ALL` 与 `sscratch` 的修改原理。
6. 真实编译和测试结果。
7. 发现的 Bug、原因及解决过程。
8. 尚未完成的模块三、模块四依赖。

不得覆盖此前模块一的记录，不得编造测试或修复过程。

### 功能十二：最终交付

完成后输出：

- 已实现或完善的函数列表。
- 每个函数的核心实现逻辑。
- 修改文件清单。
- 编译与测试结果。
- 首次进入用户态的验证状态。
- 未解析的符号及后续依赖。
- Git Diff 检查结果。

不执行 `git commit`，不执行 `git push`。


# Lab 5 · Prompt 4：复制用户进程功能

## [PROMPT]

你是一名熟悉 RISC-V RV64、ucore 进程管理、Sv39 分页机制、虚拟内存管理与 Git 工程开发的操作系统内核专家。

### 一、任务目标

依据 2026 年 riscv64-ucore Lab 5 实验指导书，完成**功能模块三：复制用户进程功能**。

在已经完成 Lab 2～Lab 4、Lab 5 模块一和模块二的基础上，将原有的内核线程创建功能扩展为支持用户进程 `fork()`。

本模块应当实现以下调用链：

`sys_fork() → do_fork() → copy_mm() → dup_mmap() → copy_range()`

目标是确保父进程能够创建子进程，子进程继承父进程的执行上下文、用户虚拟地址空间和程序数据，同时能够独立运行。

### 二、当前工程状态

- 工作目录：`/home/fall/oslab/OS`
- Git 分支：`lab5`
- 内核代码目录：`code/`
- Lab 5 官方框架：`/home/fall/oslab/labcode-source/lab5/source/lab5_new`
- 实验记录：`report/lab5_report.md`
- Prompt 记录：`report/prompt.md`

目前模块一、模块二已经完成代码实现和独立编译。完整内核链接仍有模块四的 `do_yield()`、`do_kill()` 未解析，`do_exit()` 也尚待完善。

开始之前先检查实际 Git 状态，确认此前修改均被保留。

### 三、修改范围

重点修改以下文件：

- `code/kern/process/proc.c`
- `code/kern/mm/vmm.c`
- `code/kern/mm/pmm.c`

必要时可以修改相关头文件，但不得无故改变已经建立的公开接口。

### 四、实现原则

1. 严格依据实际源码及实验指导书。
2. 完成整个功能模块，不只解决编译错误。
3. 保留 Lab 4 已正确实现的内核线程创建与调度逻辑。
4. 普通用户进程 `fork()` 必须具有独立的用户地址空间和物理页面内容。
5. 正确区分共享地址空间与复制地址空间的两种语义。
6. 不提前实现 Copy on Write Challenge。本阶段使用课程规定的普通页面复制方案。
7. 不提前实现模块四的 `do_exit()`、`do_yield()`、`do_kill()`。
8. 不修改官方测试或评分脚本。
9. 保留实验注释和现有 Prompt、报告记录。
10. 不执行 `git commit`、`git push` 或破坏性 Git 操作。

## [RELY]

必须先通过源码确认以下接口和数据结构的真实定义、参数类型、错误码和使用约定。

### 一、进程管理

- `struct proc_struct`
- `struct trapframe`
- `struct context`
- `current`
- `alloc_proc()`
- `setup_kstack()`
- `put_kstack()`
- `copy_thread()`
- `get_pid()`
- `set_links()`
- `hash_proc()`
- `wakeup_proc()`
- `proc_list`
- `hash_list`

以及当前工程中已有的进程状态、父子关系、进程数量和中断保护机制。

### 二、虚拟内存管理

- `struct mm_struct`
- `struct vma_struct`
- `mm_create()`
- `mm_destroy()`
- `setup_pgdir()`
- `put_pgdir()`
- `mm_map()`
- `find_vma()`
- `insert_vma_struct()`
- `vma_create()`
- `exit_mmap()`
- `dup_mmap()`
- `copy_range()`

检查 `mm_count`、`proc->mm`、进程页表根和页表切换接口之间的关系。

### 三、物理内存与页表

- `get_pte()`
- `page_insert()`
- `page_remove()`
- `page2kva()`
- `pte2page()`
- `alloc_page()`
- `free_page()`
- `pde_t`
- `pte_t`
- `PTE_V`
- `PTE_U`
- `PTE_R`
- `PTE_W`
- `PTE_X`

注意当前工程采用的是 RISC-V Sv39 页表，不得直接照搬 x86 的页表复制逻辑。

### 四、进程复制控制

依据实际代码确认：

- `CLONE_VM` 等克隆标志的含义。
- `copy_thread()` 如何设置子进程 Trap Frame。
- `forkrets` 如何让新进程开始运行。
- 父进程与子进程的返回值如何区分。

所有依赖均以当前工程实现为准，不允许凭记忆编造接口。

## [GUARANTEE]

本模块必须实现或完善以下四个函数：

```c
// kern/process/proc.c

int do_fork(uint32_t clone_flags,
            uintptr_t stack,
            struct trapframe *tf);

static int copy_mm(uint32_t clone_flags,
                   struct proc_struct *proc);

// kern/mm/vmm.c

int dup_mmap(struct mm_struct *to,
             struct mm_struct *from);

// kern/mm/pmm.c

int copy_range(pde_t *to,
               pde_t *from,
               uintptr_t start,
               uintptr_t end,
               bool share);
```

**必须保证：**

- 父进程 `fork()` 成功后得到子进程 PID。
- 子进程从 `fork()` 返回时得到 0。
- 子进程具有正确的 PCB、PID、内核栈及 Trap Frame。
- 普通 `fork()` 的父子进程拥有相同初始用户内存内容，但随后可以独立修改。
- 正确维护 VMA、页表映射、物理页面及引用计数。
- 创建失败时能够回收已经申请的资源，不留下半初始化进程。
- Lab 4 的内核线程创建机制保持可用。

## [SPECIFICATION]

### 功能一：do_fork()

**Pre-Condition：**

- 当前父进程有效。
- 参数 `tf` 对应有效执行现场。
- `clone_flags` 和 `stack` 符合调用约定。

**Post-Condition：**

创建一个具有独立 PCB、内核栈、执行现场及正确进程关系的新进程，并使其能够被调度器运行。

**Case 1：普通用户进程复制**

- 分配新的 PCB 和内核栈。
- 为子进程准备虚拟地址空间。
- 复制父进程的执行现场。
- 设置子进程返回值为 0。
- 分配有效 PID。
- 正确建立父子关系。
- 在所有必要初始化成功后，将子进程加入进程管理结构并置为可运行状态。
- 向父进程返回子进程 PID。

**Case 2：内核线程创建**

必须保留 Lab 4 原有逻辑，支持没有独立用户地址空间的内核线程创建。

**Case 3：资源分配失败**

按照实际错误码约定返回错误。

在任意失败阶段回收已经分配的 PCB、内核栈和用户地址空间资源，不允许泄漏或将未初始化进程加入可运行队列。

**Requirements：**

进程数量、哈希表、链表、PID、父子关系等共享状态必须使用现有适当的临界区机制进行维护。

不得通过直接修改父进程 Trap Frame 来模拟子进程返回值。

### 功能二：copy_mm()

**Pre-Condition：**

已分配子进程 PCB，父进程内存描述符状态有效。

**Post-Condition：**

按照克隆标志正确建立子进程的内存环境。

**Case 1：父进程没有用户地址空间**

正确处理内核线程情形，不分配不必要的用户空间。

**Case 2：要求共享地址空间**

按照实际 `CLONE_VM` 语义共享父进程 `mm_struct`，正确增加引用计数。

**Case 3：普通 fork，独立地址空间**

- 创建新的 `mm_struct`。
- 建立页表根及必要内核映射。
- 调用 `dup_mmap()` 复制用户 VMA 和页面。
- 正确设置子进程的内存描述符及页表信息。
- 确保普通父子进程不会因错误共享可写页面而相互影响。

**Case 4：中途失败**

回收已经建立的 VMA、用户页面、页表和内存描述符。

**Requirements：**

不得把引用计数共享与实际物理页面复制混为一谈。

特别检查 Lab 4 中 `copy_mm()` 已有实现，使用最小必要修改扩展其功能。

### 功能三：dup_mmap()

**Pre-Condition：**

- `to` 和 `from` 是有效的地址空间描述符。
- 目标地址空间已正确初始化。
- 源地址空间的 VMA 结构有效。

**Post-Condition：**

目标地址空间拥有与源地址空间对应的 VMA 区间、访问权限及页面内容。

**Case 1：正常 VMA**

- 为目标地址空间创建相应的 VMA 描述符。
- 保留虚拟地址范围及权限信息。
- 通过页面复制接口建立目标映射。
- 保证目标 VMA 组织结构合法且不重叠。

**Case 2：VMA 中包含尚未分配的虚拟页面**

按照原有内存管理语义处理空洞，不得无条件为所有未映射页面分配物理内存。

**Case 3：复制失败**

返回真实错误码，并保证目标地址空间可以由调用者安全清理。

**Requirements：**

- 不得共享本应独立的 VMA 描述符节点。
- 不得破坏源地址空间。
- 正确处理 VMA 的顺序、边界和权限。
- 检查原有链表操作的正确性。

### 功能四：copy_range()

**Pre-Condition：**

- 源、目标页表根有效。
- 地址范围符合对齐及用户地址空间要求。
- `share` 参数符合当前调用约定。

**Post-Condition：**

目标页表获得与源地址范围相对应的正确页面映射。

**Case 1：普通独立复制**

- 查找源地址对应的有效叶子 PTE。
- 为目标页分配物理页面。
- 复制源物理页的全部内容。
- 使用正确权限建立目标 PTE。
- 维护物理页面引用计数和页表一致性。

**Case 2：源地址没有有效映射**

按照当前工程的 VMA 和页表语义跳过空洞，不得从无效 PTE 获取物理页。

**Case 3：目标页分配或映射失败**

正确释放尚未移交给页表管理的资源，返回错误码，并保证上层能够清理此前已建立的映射。

**Case 4：share 参数为 true**

先检查当前代码中 `share` 的含义和调用路径。仅按现有课程接口处理共享语义，不引入 COW 或新的权限协议。

**Requirements：**

- 遵循 RISC-V Sv39 的叶子 PTE 规则。
- 不得把页表中间节点误当作数据页。
- 不得错误复制物理页号或权限标志。
- 不得对缺失页表直接解引用。
- 不得遗漏页表映射失败后的资源处理。
- 必须确保普通 `fork()` 后父子用户数据页面独立。

### 功能五：跨模块一致性

**Pre-Condition：**

模块一和模块二已经实现。

**Post-Condition：**

- `sys_fork()` 能正确调用 `do_fork()`。
- 新进程的 Trap Frame 与 `RESTORE_ALL` 兼容。
- 子进程用户页表与 `load_icode()` 创建的用户地址空间兼容。
- 子进程可经已有调度入口开始运行。
- 子进程退出和父进程等待所需的数据结构与 `do_wait()`、后续 `do_exit()` 兼容。

**Requirements：**

不得为了让本模块编译而破坏已完成的系统调用、ELF 装载和 Trap 机制。

### 功能六：编译和测试

完成后在 `code/` 目录执行：

```bash
make obj/kern/process/proc.o \
     obj/kern/mm/vmm.o \
     obj/kern/mm/pmm.o

make -j2
```

并在项目根目录执行：

```bash
git diff --check
git status --short
git diff --stat
```

**Case 1：本模块编译失败**

必须修复编译错误并重新验证。

**Case 2：仅剩模块四未解析符号**

如果完整链接仍因 `do_yield()`、`do_kill()` 等后续函数失败，明确记录实际错误，不允许添加空实现绕过。

**Case 3：可以生成内核**

可以运行当前可执行的测试，但必须如实说明哪些测试已经执行，哪些仍需要模块四。

**Requirements：**

检查：

- 父子进程返回值是否符合 `fork()` 语义。
- 普通 `fork()` 后父子内存是否独立。
- 父子进程是否拥有正确的 PID 和进程树关系。
- 复制失败是否泄漏内存。
- 内核线程创建是否仍可正常工作。
- 新增代码是否引入编译警告或页表错误。

不要在尚未能够运行完整内核时声称用户进程复制已经通过 QEMU 测试。

### 功能七：Prompt 与实验报告

将本次完整 Prompt 追加到：

`report/prompt.md`

将实现过程追加到：

`report/lab5_report.md`

记录以下内容：

1. 模块三的任务和总体设计。
2. 四个核心函数的实际实现方式。
3. 父子进程 PCB、内核栈、Trap Frame 和用户地址空间的关系。
4. 共享地址空间和独立地址空间的区别。
5. 物理页面复制及引用计数处理。
6. 实际编译结果。
7. 发现的 Bug、修复过程与验证证据。
8. 与模块四的接口依赖。

不得覆盖已有 Prompt 或报告，不得编造实验结果。

### 功能八：最终交付

完成后输出：

- 四个函数的实现情况。
- 关键代码变更。
- 父子进程执行现场的复制机制。
- 用户虚拟地址和物理页面的复制机制。
- 编译及测试结果。
- 尚未完成的模块四依赖。
- Git Diff 检查结果。

不执行 Git Commit，不执行 Git Push。


# Lab 5 · Prompt 5：进程退出与其余系统调用功能

## [PROMPT]

你是一名熟悉 RISC-V RV64、ucore 内核进程管理、调度器、虚拟内存回收及进程生命周期状态机的操作系统开发专家。

### 一、任务目标

根据 2026 年 riscv64-ucore Lab 5 实验指导书，完成**功能模块四：其余系统调用功能**。

本模块需要实现：

- `do_exit()`：进程退出与资源回收。
- `do_yield()`：进程主动让出 CPU。
- `do_kill()`：请求终止指定进程。

本模块完成后，Lab 5 的四个必做功能模块应当形成完整的调用链：

1. 用户程序通过 `ecall` 发起系统调用。
2. 内核识别并分发系统调用。
3. 进程能够创建、装载用户程序并进行复制。
4. 进程能够退出、让出 CPU、终止其他进程。
5. 父进程能够等待并回收子进程。
6. 内核能够正确调度其他进程继续执行。

### 二、当前工程状态

- 工作目录：`/home/fall/oslab/OS`
- Git 分支：`lab5`
- 内核代码目录：`code/`
- Lab 5 官方框架：`/home/fall/oslab/labcode-source/lab5/source/lab5_new`
- Prompt 记录：`report/prompt.md`
- 实验报告：`report/lab5_report.md`

Lab 5 模块一、模块二和模块三已经完成代码实现和独立编译。

目前完整链接仍然缺少：

- `do_yield`
- `do_kill`

`do_exit()` 虽然已有占位实现，但尚未完成真正的进程退出处理。

此前修改均尚未提交，必须完整保留。

### 三、修改范围

主要修改：

`code/kern/process/proc.c`

如果为了实现正确的进程退出和系统调用，需要修改 `do_wait()`、调度器或其他相关函数，必须先检查实际代码，并仅进行必要的兼容性修改。

不得无故改写此前已完成的三个模块。

### 四、操作要求

1. 确认当前 Git 工作区为 `lab5`。
2. 阅读 Lab 5 官方指导书的功能模块四和“进程退出”章节。
3. 检查实际进程状态、父子关系、等待状态、调度机制及内存管理接口。
4. 按照以下行为规格实现三个函数。
5. 确保实现与现有 `do_wait()`、`do_fork()`、`schedule()` 及系统调用分发接口兼容。
6. 保留 Lab 2～Lab 4 已实现的功能。
7. 不提前实现 Copy on Write Challenge。
8. 不修改官方测试、评分脚本和注入程序。
9. 保留 `lab5` 和 `YOUR CODE` 等课程练习标记。
10. 不执行 Git Commit 或 Push。

## [RELY]

以下为可能依赖的现有接口、结构体和状态常量。使用前必须检查真实源码，不得根据其他版本的 ucore 猜测签名或语义。

### 一、进程管理

- `struct proc_struct`
- `current`
- `idleproc`
- `initproc`
- `proc_list`
- `hash_list`
- `find_proc()`
- `set_links()`
- `remove_links()`
- `unhash_proc()`
- `wakeup_proc()`
- `do_wait()`
- `schedule()`

### 二、进程状态

- `PROC_RUNNING`
- `PROC_SLEEPING`
- `PROC_ZOMBIE`
- `PF_EXITING`
- `WT_CHILD`
- `WT_INTERRUPTED`
- `wait_state`
- `need_resched`
- `exit_code`

检查进程状态标志、等待原因和退出标志的实际定义及其使用位置。

### 三、内存回收

- `struct mm_struct`
- `current->mm`
- `mm_count`
- `exit_mmap()`
- `put_pgdir()`
- `mm_destroy()`
- 内核页表切换接口
- 物理页和页表引用计数管理机制

### 四、并发与调度

- `local_intr_save()`
- `local_intr_restore()`
- `schedule()`
- `wakeup_proc()`
- 进程链表和父子关系维护函数

必须确认哪些操作需要关闭中断或放入临界区，不得在进程状态半更新时发生不安全调度。

## [GUARANTEE]

必须实现以下三个函数：

```c
// code/kern/process/proc.c

int do_exit(int error_code);

int do_yield(void);

int do_kill(int pid);
```

函数签名必须与当前项目头文件一致。

### 一、do_exit() 必须保证

1. 正确释放退出进程不再需要的用户虚拟地址空间。
2. 正确处理 `mm_struct` 引用计数。
3. 保存退出码。
4. 将当前进程设置为 `PROC_ZOMBIE`。
5. 必要时唤醒等待中的父进程。
6. 正确处理当前进程的子进程，避免孤儿进程失去管理。
7. 将控制权交给调度器。
8. 不允许正常退出路径返回原用户程序。
9. 不允许当前进程直接释放自身仍在使用的内核栈和 PCB。

### 二、do_yield() 必须保证

1. 正确设置当前进程需要重新调度的状态。
2. 不破坏当前进程的 PCB 或执行现场。
3. 与现有调度机制兼容。
4. 使其他可运行进程获得被调度的机会。

### 三、do_kill() 必须保证

1. 按 PID 查找目标进程。
2. 正确处理不存在的 PID。
3. 不允许通过终止请求破坏关键内核进程。
4. 正确标记目标进程的退出意图。
5. 必要时唤醒处于可中断等待状态的目标进程。
6. 不能重复释放目标进程资源。
7. 与进程调度和最终退出机制协同工作。

## [SPECIFICATION]

### 功能一：do_exit()

**Pre-Condition：**

- 当前进程存在且 PCB 有效。
- `error_code` 是需要记录的退出状态。
- 当前进程拥有的内存和进程关系处于有效状态。

**Post-Condition：**

- 当前进程不再作为普通可运行进程执行。
- 退出码被正确保存。
- 可由当前进程释放的用户资源已释放。
- 当前进程进入 `PROC_ZOMBIE` 状态。
- 父进程可以通过 `do_wait()` 获取退出码并完成最终回收。
- 当前进程不再返回原用户执行流。

**Case 1：普通用户进程退出**

按照现有内存管理语义处理：

- 切换到安全的内核页表环境。
- 解除或减少当前进程对 `mm_struct` 的引用。
- 在引用计数满足释放条件时清理用户映射和页表。
- 清除已经失效的进程内存引用。
- 记录退出码。
- 修改进程状态。

不得在仍使用用户页表时释放该页表。

**Case 2：当前进程没有独立用户地址空间**

正确处理内核线程情形，不得对空 `mm_struct` 执行非法释放。

**Case 3：父进程正在等待子进程**

检查父进程的等待状态。

如果满足当前工程定义的等待子进程条件，应当正确唤醒父进程，使其后续能够在 `do_wait()` 中回收当前进程。

**Case 4：退出进程还有子进程**

按照课程进程树机制，将子进程重新关联到 `initproc`。

如果其中已有僵尸子进程，需要检查是否应唤醒正在等待的 `initproc`。

必须保持进程树关系和链表结构合法。

**Case 5：关键内核进程尝试退出**

不允许 `idleproc` 或 `initproc` 进入普通退出流程。

按照当前工程的错误处理机制拒绝或报告非法退出，不能破坏内核运行。

**Requirements：**

- 当前进程不能直接释放自己的内核栈及 PCB。
- 内核栈和 PCB 由父进程在 `do_wait()` 中完成最终回收。
- 防止重复释放物理页、页表或内存描述符。
- 必须处理内存引用计数。
- 进程关系与状态修改必须处于合适的临界区。
- 进入僵尸状态后必须交由调度器切换，正常情况下不能再次执行退出进程的用户代码。

### 功能二：do_yield()

**Pre-Condition：**

当前存在有效运行进程。

**Post-Condition：**

当前进程主动提出重新调度请求，并且其他可运行进程有机会获得 CPU。

**Case 1：正常让出 CPU**

按照现有调度器的约定设置 `need_resched` 或调用必要的调度接口。

**Case 2：没有其他可运行进程**

系统仍然保持合法运行状态，不得因主动让出而陷入非法进程状态。

**Requirements：**

- 不得释放当前进程资源。
- 不得将当前进程错误地设置成 `PROC_ZOMBIE`。
- 不得自行实现新的调度算法。
- 不得破坏寄存器、栈和 Trap Frame。
- 返回值遵循当前接口约定。

### 功能三：do_kill()

**Pre-Condition：**

`pid` 指定一个需要请求终止的进程。

**Post-Condition：**

对合法目标设置退出意图，使其能够沿正常进程退出路径结束运行。

**Case 1：目标进程存在并允许终止**

查找目标进程，设置现有退出标志，例如 `PF_EXITING`。

目标实际执行退出操作时，应复用正常退出机制。

**Case 2：目标不存在**

返回当前工程规定的进程不存在错误码，不得访问非法 PCB。

**Case 3：目标已经处于退出流程或僵尸状态**

按照现有状态语义正确处理，不得重复释放资源或破坏状态转换。

**Case 4：目标正在可中断等待**

若目标等待状态允许被终止请求中断，应唤醒目标，使其能够进入正常退出路径。

**Case 5：目标是关键内核进程**

防止终止 `idleproc` 和 `initproc`，不得破坏系统基本调度和进程回收功能。

**Requirements：**

- `do_kill()` 不应直接释放目标的 PCB、内核栈或用户地址空间。
- 不得绕过现有进程状态机。
- 必须检查异常返回或调度路径是否已经处理 `PF_EXITING`；如果尚未处理，应作最小必要修复，并说明原因。
- 目标进程状态修改应受适当的并发保护。

### 功能四：与 do_wait() 的协同

**Pre-Condition：**

模块二已经实现 `do_wait()`。

**Post-Condition：**

`do_exit()` 和 `do_wait()` 构成正确的进程退出与回收闭环。

**Case 1：子进程先退出**

父进程随后执行 `do_wait()`，能够获取退出码并回收子进程。

**Case 2：父进程先等待**

父进程进入等待状态；子进程退出时将父进程唤醒。

**Case 3：不存在符合条件的子进程**

返回正确错误码，不得永久睡眠。

**Case 4：子进程被 kill**

最终退出和回收路径与正常退出保持一致，退出码及状态符合课程约定。

**Requirements：**

检查：

- `PROC_ZOMBIE` 状态转换。
- 父子进程关系。
- `WT_CHILD` 等等待状态。
- 退出码保存及读取。
- 进程链表移除。
- 内核栈与 PCB 最终释放。

发现与模块二实现存在直接冲突时，允许对 `do_wait()` 作必要修复，但必须在报告中记录。

### 功能五：完整内核构建

完成三个函数后，在 `code/` 目录执行：

```bash
make -j2
```

**Case 1：链接成功**

记录内核镜像路径和完整构建结果。

**Case 2：仍有未解析符号**

列出具体符号、调用位置和原因，修复当前模块造成的问题。

**Case 3：其他模块的集成问题暴露**

允许为完成本次整体构建修复必要的兼容性错误，但不得大规模重写已完成模块或修改官方测试。

**Requirements：**

不能只要求 `do_yield()` 和 `do_kill()` 消除链接错误；还必须保证 `do_exit()` 的行为正确。

### 功能六：QEMU 与官方测试

如果完整内核已经构建成功，应继续进行实际运行验证。

按照当前 Makefile 支持的目标，执行：

```bash
make qemu
```

以及：

```bash
make grade
```

如果命令可能持续运行，应采用受控的运行方式，并保存真实输出，不得把测试超时当成通过。

重点验证：

1. 内核能够启动。
2. `init_main()` 能够创建用户程序。
3. 用户程序能够真正进入 U-mode。
4. 用户态 `ecall` 能被正确分发。
5. 用户程序能使用 `fork()`、`yield()`、`wait()` 和 `exit()`。
6. 父进程能够获得子进程退出状态。
7. 子进程能够被正确回收。
8. 没有内核 Panic、非法页表访问或明显的资源泄漏。

如果官方测试失败：

- 定位具体失败项。
- 判断属于哪个功能模块。
- 追踪真实执行路径及错误原因。
- 修复实际源码中的 Bug。
- 保留修复前后测试结果。

不得修改评分规则、测试预期或通过硬编码输出获得分数。

### 功能七：完整性及回归检查

检查此前三个模块的关键功能：

- 系统调用号与参数传递。
- ELF 装载及用户地址空间。
- `SAVE_ALL`、`RESTORE_ALL` 和 `sscratch`。
- 父子进程 Trap Frame。
- VMA 复制、实际物理页复制及权限。
- 内核线程创建与调度。
- 物理页面分配与释放。

如发现历史实现导致集成测试失败，应明确指出模块归属并进行最小必要修复。

对每项关键修复记录根因及验证证据。

本阶段不实现 COW Challenge，也不开展双 GDB 详细调试任务；两者留待完整必做实验通过后单独完成。

### 功能八：Prompt 与报告

将本次完整提示词追加到：

`report/prompt.md`

将实现与测试过程追加到：

`report/lab5_report.md`

至少记录：

1. 模块四设计目标。
2. `do_exit()`、`do_yield()`、`do_kill()` 的核心逻辑。
3. 进程退出与回收的状态变化。
4. `do_exit()` 和 `do_wait()` 的协同机制。
5. 重要数据结构与引用计数。
6. 实际编译及 QEMU 运行结果。
7. `make grade` 的真实结果及分数。
8. 发现的 Bug、原因和修复过程。
9. 遗留问题及后续 Challenge、GDB 调试任务。

不能覆盖此前模块的记录，不能编造测试成绩或问题修复过程。

### 功能九：最终交付

完成后输出：

1. 三个函数是否已完整实现。
2. 修改文件清单。
3. 进程退出和回收流程说明。
4. 内核是否成功链接。
5. QEMU 是否实际进入用户态。
6. `make grade` 得分与各测试项结果。
7. 测试失败项及其根因。
8. 已修复的 Bug。
9. `git diff --check` 结果。
10. 是否已满足 Lab 5 四个必做模块的整体要求。

不执行 `git commit`，不执行 `git push`。


# Lab 5 · Prompt 6：必做功能最终审查

## [PROMPT]

请对当前 Lab 5 四个必做功能模块进行完整的代码审查和测试验证。

当前目录：`/home/fall/oslab/OS`

当前分支：`lab5`

目前 `make grade` 已报告 130/130。

本次任务的重点不是增加功能，而是确认已有实现的正确性、测试可信度、历史功能兼容性及实验提交完整性。

优先进行只读检查。只有发现确凿的错误时，才进行最小必要修复，并记录修复依据。

不得修改官方测试、评分脚本或注入脚本，不得自动 Commit 或 Push。

## [RELY]

参考以下资源：

- 当前 `code/` 完整源码。
- Lab 5 官方初始框架。
- Lab 5 实验指导书。
- `report/prompt.md`
- `report/lab5_report.md`
- `report/lab5_framework_integration.md`
- Lab 4 归档目录，仅用于只读对照。

检查各函数的实际调用关系，而不是仅根据已有实验报告判断正确性。

## [GUARANTEE]

必须完成以下审查：

1. 检查所有 Lab 5 必做函数是否已实现。
2. 检查系统调用的参数传递、返回值和非法参数处理。
3. 检查 ELF 装载、用户地址空间和 S-mode/U-mode 切换。
4. 检查 `fork()` 的页面复制、权限和引用计数。
5. 检查 `exit()`、`wait()`、`kill()` 的进程生命周期和资源回收。
6. 检查 Trap 返回和时钟中断修改是否破坏原有行为。
7. 检查 First-Fit、Best-Fit、Buddy、SLUB 的兼容性；对存在独立可执行测试的模式分别验证，不能把默认模式通过等同于其他模式通过。
8. 检查 `divzero.c` 的 `-O0` 编译选项是否合理，说明其技术原因和影响范围。
9. 检查退出后的 Panic 及 `init check memory pass.` 的真实判定逻辑。
10. 检查实验报告、Prompt 记录、注释标记和 Git 修改范围。

## [SPECIFICATION]

### 一、功能正确性

**Pre-Condition：**

当前工程已完成四个必做模块，官方测试曾达到 130/130。

**Post-Condition：**

所有必做函数的实现与实验指导书要求一致，不存在明显的资源泄漏、重复释放、错误权限或不一致的进程状态转换。

特别检查已有函数之间是否存在调用语义冲突。

### 二、测试真实性

**Pre-Condition：**

官方测试、评分及注入文件应当保持原始内容。

**Post-Condition：**

通过与官方原件比较及重新执行测试，确认评分结果可以复现。

执行：

```bash
cd /home/fall/oslab/OS/code
make clean
make -j2
make grade
```

记录完整输出和实际成绩。

对于 `-O0`、内存分配算法默认值、Panic 等特殊处理，分别解释其必要性及对测试的影响。

不能通过更改官方测试预期、硬编码输出、跳过故障处理或人为制造评分文本来获得通过结果。

### 三、提交规范

**Pre-Condition：**

当前项目保留了此前全部 Prompt 和报告。

**Post-Condition：**

检查课程要求的：

- Lab 5 练习注释及 `YOUR CODE` 标记。
- 所有必做模块及对应接口。
- Prompt 记录完整性。
- Bug 修复记录真实性。
- 实验报告问题回答及测试证据。
- Git 文件修改情况。

不提前替换未知的学号，也不删除老师要求保留的实验标记。

### 四、最终审查结果

生成独立文件：

`report/lab5_final_audit.md`

按以下结构记录：

1. 已实现的必做功能清单。
2. 官方测试结果。
3. 历史功能兼容性检查。
4. 内存与进程管理审查。
5. 特殊兼容性修改的解释。
6. 实验报告及提交要求检查。
7. 发现的问题与实际修复。
8. 尚未完成的扩展任务。
9. 是否建议将当前代码作为 Lab 5 必做部分的稳定基准版本。

最终展示：

```bash
git status --short
git diff --stat
git diff --check
```

不得自动提交或推送。

---


# Lab 5 · Prompt 7：双 GDB 调试 ecall 与 sret

## [PROMPT]

你是一名熟悉 RISC-V、ucore、QEMU 源码、GDB 和 TCG 动态二进制翻译的操作系统开发专家。

### 任务目标

根据本课程 Lab 5《分支任务：gdb 调试系统调用以及返回》的要求，利用**双 GDB 调试**，完整观察一个用户态系统调用从 U-mode 进入 S-mode，再返回 U-mode 的全过程。

本次重点不是修改内核代码，而是通过实际调试、QEMU 源码阅读和执行记录理解：

1. 用户程序如何执行 `ecall`。
2. QEMU 如何模拟 RISC-V 的 `ecall` 指令。
3. ucore 如何保存现场、分发系统调用并恢复现场。
4. `sret` 如何恢复执行状态及特权级。
5. QEMU 的 TCG Translation 在上述过程中发挥什么作用。
6. 这一过程与 Lab 2 的双 GDB 页表调试有何联系。

### 工作范围

- 项目目录：`/home/fall/oslab/OS`
- Git 分支：`lab5`
- 源码目录：`code/`
- Lab 5 指导书：`docs/course-guide/lab5/` 或已归档的相应目录
- 已有 Lab 2 双 GDB 调试记录：从当前报告或 Lab 4 归档中查找
- 当前已完成的 Lab 5 必做功能应作为稳定基线

优先使用现有 QEMU 和调试环境，不重新搭建不必要的工具链。

本次原则上不修改 `code/` 下的核心源码。

## [RELY]

### ucore 侧

以实际源码为准，重点检查：

- `code/user/libs/syscall.c`
- `code/kern/trap/trapentry.S`
- `code/kern/trap/trap.c`
- `code/kern/syscall/syscall.c`
- `code/kern/process/proc.c`
- `code/user/exit.c`

以及：

- `ecall`
- `sret`
- `__alltraps`
- `__trapret`
- `SAVE_ALL`
- `RESTORE_ALL`
- `struct trapframe`
- `sstatus`
- `sepc`
- `scause`
- `sscratch`

### QEMU 侧

首先确认本地 QEMU 的：

- 可执行文件实际路径。
- 版本号。
- 是否包含 GDB 可用的调试符号。
- 对应源码所在目录及版本。
- Guest GDB Stub 的使用方法。
- Host GDB 附加 QEMU 进程的方法。

不能把不同版本的 QEMU 源码函数名称混用。

对于 `ecall`、`sret` 的翻译和执行路径，必须查找当前实际版本中的实现，再决定断点位置。

### 已有实验经验

参考 Lab 2 双 GDB 调试地址翻译的过程，复用已经验证有效的工具和操作方式。

## [GUARANTEE]

本次必须完成以下交付：

1. 一次真实的 Guest GDB 调试，停在用户程序的 `ecall` 指令之前。
2. 一次真实的 Host GDB 调试，观察 QEMU 处理 `ecall` 的关键执行路径。
3. 记录 ucore 从异常入口进入系统调用分发的过程。
4. 一次真实的 Guest GDB 调试，停在返回用户态的 `sret` 指令之前。
5. 一次真实的 Host GDB 调试，观察 QEMU 处理 `sret` 的关键执行路径。
6. 根据实际 QEMU 源码解释 TCG Translation 与运行时处理的关系。
7. 比较本次实验和 Lab 2 页表调试的相同点、不同点。
8. 保存真实调试命令、关键寄存器状态、输出和必要截图。
9. 完成独立 Markdown 调试报告。
10. 保持 Lab 5 130/130 的稳定基线，不修改官方测试。

## [SPECIFICATION]

### 功能一：调试环境确认

**Pre-Condition：**

Lab 5 必做部分已经通过官方测试。

**Post-Condition：**

确定可用的 QEMU、Guest GDB、Host GDB 及源码路径。

**Requirements：**

先检查 Makefile 实际提供的 `debug`、`gdb` 或相关目标，再决定启动命令。

如果 QEMU 缺少调试符号、源码版本不匹配或系统不允许附加进程，应明确说明阻碍及所需操作。

不得未经允许修改全局 `ptrace` 安全设置，或进行有风险的系统级配置变更。

### 功能二：观察用户态 ecall

**Pre-Condition：**

用户程序能够运行，Guest GDB 能够连接 QEMU。

**Post-Condition：**

Guest GDB 停在一条实际执行的用户态 `ecall` 之前。

**Case 1：需要加载用户程序符号**

根据实际构建结果加载对应用户 ELF 文件的调试符号。

指导书使用的参考命令为：

```gdb
add-symbol-file obj/__user_exit.out
```

但必须确认文件实际存在，并且与当前运行的用户程序一致。

**Case 2：定位系统调用入口**

在用户态系统调用封装中设置断点，例如：

```gdb
break user/libs/syscall.c:18
```

行号只是指导书示例，必须根据当前代码实际位置调整。

通过反汇编和 `si` 单步执行，使程序停在 `ecall` 之前。

**Requirements：**

记录当时的：

- PC 和即将执行的指令。
- 系统调用号和参数寄存器。
- 当前特权级。
- 关键 CSR 寄存器状态。

不得仅凭源码推断寄存器数值。

### 功能三：在 Host GDB 中跟踪 QEMU 处理 ecall

**Pre-Condition：**

Guest GDB 已经停在目标 `ecall` 之前。

**Post-Condition：**

Host GDB 能够观察 QEMU 处理该指令时的关键代码路径。

**Requirements：**

1. 根据实际 QEMU 版本找到 `ecall` 的指令翻译代码和异常处理代码。
2. 在相关位置设置能够触发的断点。
3. 通过 Guest GDB 执行 `ecall`。
4. 在 Host GDB 中记录实际命中的函数、关键变量和调用关系。
5. 说明 QEMU 如何形成异常、更新处理器状态，并将执行流转移至 Guest 的 Trap 入口。
6. 清除已不需要的断点，避免影响后续调试。

注意区分 TCG 翻译阶段和翻译块执行阶段。不能将未命中的翻译函数断点直接视为调试失败，应检查翻译块是否已经被缓存。

### 功能四：观察 ucore 系统调用处理

**Pre-Condition：**

`ecall` 已触发 Guest 异常。

**Post-Condition：**

能够解释以下执行路径：

`ecall → __alltraps → trap() → exception_handler() → syscall() → sys_*`

**Requirements：**

根据真实指令与断点结果，说明：

- `SAVE_ALL` 如何保存现场。
- `scause` 和 `sepc` 的变化。
- 内核如何获得系统调用编号与参数。
- 为什么系统调用返回地址需要跳过 `ecall`。
- 返回值保存在哪里。

记录对应的真实调试证据。

### 功能五：观察 sret 与返回用户态

**Pre-Condition：**

系统调用已经完成处理，准备经 Trap 返回路径回到用户程序。

**Post-Condition：**

能够通过双 GDB 观察一条真实执行的 `sret`，并确认它如何完成特权级切换。

**Requirements：**

1. 在 Guest GDB 中定位 `__trapret` 和 `sret`。
2. 停在 `sret` 指令执行之前。
3. 记录 `sstatus`、`sepc`、`sscratch` 和栈指针的相关状态。
4. 在 Host GDB 中根据当前 QEMU 源码定位 `sret` 的翻译及执行路径。
5. 记录实际执行到的函数及处理器状态变化。
6. 确认 Guest 最终返回用户态并继续执行。
7. 说明 `RESTORE_ALL` 与 QEMU 模拟 `sret` 的职责区别。

不能仅通过看到 `sret` 的汇编文本便声称已经完成双 GDB 观察。

### 功能六：TCG Translation 分析

**Pre-Condition：**

已经掌握实际 QEMU 版本的相关源码与调试记录。

**Post-Condition：**

能够准确解释 TCG 在该系统调用过程中的作用。

**Requirements：**

重点分析：

- Guest 指令解码与翻译。
- Translation Block 的生成及复用。
- 与 `ecall`、`sret` 相关的执行或辅助处理代码。
- 模拟异常与特权级状态变化的过程。

结合 Lab 2 双 GDB 页表调试说明：

哪些处理属于 Guest 指令翻译，哪些属于地址转换或异常处理，二者如何在 QEMU 中协同。

如果调试时没有亲自观察到某一条路径，必须把源码分析与实际调试观察分开记录。

### 功能七：记录与报告

创建：

`report/lab5_gdb_ecall_sret.md`

报告至少包括：

1. 调试目标和环境。
2. 双 GDB 的具体连接关系。
3. 用户程序符号加载。
4. `ecall` 调试过程。
5. QEMU 处理 `ecall` 的源码分析。
6. ucore 系统调用路径。
7. `sret` 调试过程。
8. QEMU 处理 `sret` 的源码分析。
9. TCG Translation 原理。
10. 与 Lab 2 双 GDB 调试的比较。
11. 真实遇到的问题、排查与解决过程。
12. 与 AI 协作解决问题的实际记录。

将完整的本次 Prompt 追加至：

`report/prompt.md`

在 `report/lab5_report.md` 中加入该分支任务的简要总结和独立报告链接。

所有截图和日志保存在报告对应的子目录，引用路径必须真实存在。

不得编造终端输出、源码调用链或 GDB 断点命中结果。

### 功能八：稳定基线保护

**Pre-Condition：**

Lab 5 必做代码已经通过 130/130 测试。

**Post-Condition：**

本次调试不影响既有功能。

**Requirements：**

- 不修改官方测试。
- 不修改评分规则。
- 不随意修改内核核心源码。
- 不修改 Lab 4 归档。
- 不实现 COW。
- 不自动 Commit 或 Push。
- 调试结束后清理临时 QEMU、GDB 进程，避免残留端口占用。
- 记录调试引入的全部工作区改动。

### 最终交付

完成后输出：

1. 是否真正完成 Guest/Host 双 GDB 调试。
2. `ecall` 的实际观察结果。
3. `sret` 的实际观察结果。
4. 实际使用的 QEMU 版本及源码位置。
5. TCG Translation 的解释。
6. 与 Lab 2 的比较。
7. 真实调试问题及解决过程。
8. 报告和截图路径。
9. 尚未完成的环节及其具体原因。

如果环境阻碍完整双 GDB 调试，应完成能够进行的部分，并提供可复现的操作步骤；不得把仅有源码分析的结果标记为实际调试完成。

---


# Lab 5 · Prompt 8：Copy on Write（COW）Big Challenge

## [PROMPT]

### 一、任务目标

根据 2026 年 riscv64-ucore Lab 5 指导书，完成扩展练习 Copy on Write（COW）。

在已经实现的普通用户进程 `fork()` 基础上，将原来的立即复制物理页面方式升级为按需复制。

最终实现：

1. 父进程 `fork()` 后，父子进程初始共享符合条件的物理页面。
2. 对原本可写的共享页面，父子双方的页表映射都暂时取消写权限，并标记为 COW。
3. 任一进程尝试写入时，触发 Store Page Fault。
4. 内核识别合法 COW Fault，为写入进程建立正确的可写映射。
5. 其他进程继续看到原有数据，不受本次写入影响。
6. 正确维护物理页引用计数、页表权限与 TLB 一致性。
7. 提供测试用例、状态转换设计和 Dirty COW 分析。

### 二、工作环境

- 工作目录：`/home/fall/oslab/OS`
- 开发分支：`lab5-cow`
- 稳定基线分支：`lab5`
- 内核代码目录：`code/`
- 实验报告目录：`report/`

开始前确认：

- 当前分支为 `lab5-cow`。
- `lab5` 已保留原有 130/130 的稳定版本。
- 本次不修改稳定分支。
- 不修改官方测试及评分脚本。

如果稳定基线尚未提交，或者当前分支不符合预期，停止源码修改并报告，不得冒险直接覆盖已有成果。

### 三、实施顺序

按照以下顺序完成任务：

第一阶段：分析当前用户进程复制、缺页异常和内存管理实现。

第二阶段：设计 COW 的 PTE 标记、引用计数和状态转换。

第三阶段：实现 COW fork 和 COW Page Fault 处理。

第四阶段：编写并运行独立测试。

第五阶段：运行官方全部回归测试。

第六阶段：完成 Dirty COW 的原理分析、安全模拟及设计报告。

每个阶段都应保存真实实现和验证记录。

## [RELY]

所有接口必须从当前实际代码核实，不能照搬其他 ucore 版本或 Linux 内核的实现。

### 一、进程复制

重点检查：

- `code/kern/process/proc.c`
- `do_fork()`
- `copy_mm()`
- `copy_thread()`
- `struct proc_struct`

以及 `CLONE_VM` 的现有含义。

### 二、虚拟内存

重点检查：

- `code/kern/mm/vmm.c`
- `code/kern/mm/vmm.h`
- `dup_mmap()`
- `do_pgfault()`
- `mm_struct`
- `vma_struct`

以及页错误的实际处理路径。

### 三、物理内存与页表

重点检查：

- `code/kern/mm/pmm.c`
- `code/kern/mm/pmm.h`
- `code/kern/mm/memlayout.h`
- `copy_range()`
- `page_insert()`
- `page_remove()`
- `get_pte()`
- `pte2page()`
- `page2kva()`
- `page_ref()`
- `page_ref_inc()`
- `page_ref_dec()`

以上函数是否存在以及具体签名，均以实际源码为准。

### 四、RISC-V 异常和页表权限

重点检查：

- `code/kern/trap/trap.c`
- `code/kern/trap/trapentry.S`
- `CAUSE_STORE_PAGE_FAULT`
- `stval`
- `scause`
- `sepc`
- `PTE_R`
- `PTE_W`
- `PTE_X`
- `PTE_U`
- `PTE_V`
- `sfence.vma`

RISC-V Sv39 PTE 中的 RSW 位可供 Supervisor 软件使用。

如果需要定义 `PTE_COW`，必须先检查现有位分配，确认不会与其他功能冲突，并说明选择依据。

### 五、用户态内存写入

检查用户程序通过系统调用间接写入用户内存的相关函数，例如：

- `copy_to_user()`
- 用户地址合法性检查。
- 内核直接映射访问用户物理页面的路径。

不能只处理用户态 Store Page Fault，而忽略内核代替用户执行写入时可能绕过用户 PTE 写权限的情况。

## [GUARANTEE]

必须完成以下交付：

1. 正确的 COW 页表标记及权限管理。
2. 支持 COW 的用户进程 `fork()`。
3. COW Store Page Fault 处理。
4. 正确的物理页引用计数。
5. 父子进程数据隔离。
6. 正确的 TLB 同步。
7. COW 专项测试程序。
8. 错误路径和资源释放测试。
9. 官方 `make grade` 回归测试。
10. COW 状态转换设计说明。
11. Dirty COW 原理分析及适用于本实验环境的安全模拟。
12. 完整实验报告和 Prompt 记录。

不得为获得测试通过而重新退回普通立即复制方案。

## [SPECIFICATION]

### 功能一：COW 状态标记

**Pre-Condition：**

当前页表映射具有合法 Sv39 PTE。

**Post-Condition：**

系统可以可靠地区分：

- 普通可写页面。
- 原本可写、当前被 COW 保护的只读映射。
- 原本就是只读的页面。

**Case 1：可写页面进入 COW 状态**

保留必要权限，取消 `PTE_W`，设置 COW 标记。

**Case 2：原本只读页面**

保留只读语义，不得将其错误标记为可通过 COW 获取写权限的页面。

**Requirements：**

不得破坏 Sv39 PTE 的合法编码。

### 功能二：COW fork

**Pre-Condition：**

父进程具有合法用户地址空间。

**Post-Condition：**

父子进程共享初始物理页，并拥有各自独立的 VMA 和页表结构。

**Case 1：普通可写用户页**

父子双方的映射均进入 COW 状态，共享同一物理页，引用计数正确增加。

**Case 2：原本只读用户页**

按原权限语义处理，不得借助 COW 使代码段变为可写。

**Case 3：未映射页面**

继续保持未映射状态，不得无条件分配物理页。

**Case 4：CLONE_VM**

保留原来共享整个地址空间的语义，不得将其错误改造成普通 COW fork。

**Case 5：fork 中途失败**

能够恢复或安全保留父进程合法的访问状态，并回收子进程已分配的资源。

**Requirements：**

重点修改现有 `copy_mm()`、`dup_mmap()` 和 `copy_range()` 的必要路径。

必须在改变父进程页表写权限之后处理相应的 TLB 一致性。

### 功能三：COW Page Fault

**Pre-Condition：**

用户程序尝试写入页面，触发 Store Page Fault。

**Post-Condition：**

合法 COW 写入被正确处理，非法写入继续作为访问错误处理。

**Case 1：COW 页面被多个进程共享**

为当前写入者分配新物理页，复制旧页面内容，建立可写映射，正确减少旧页面引用。

**Case 2：COW 页仅剩一个引用**

在保证引用计数正确的条件下，允许直接恢复可写权限，避免不必要的物理页面复制。

**Case 3：写入原本只读的页面**

不得通过 COW 机制赋予写权限。

**Case 4：缺页地址无效**

保留原有非法访问处理，不得将所有 Store Page Fault 当作 COW。

**Case 5：内存分配失败**

保持页表、物理页引用计数和进程状态一致，不能留下半完成的映射。

**Requirements：**

必要时扩展 `do_pgfault()` 或实际异常处理入口。

正确执行映射更新后的 TLB 同步。

不得在复制成功前提前释放最后一个有效物理页引用。

### 功能四：多进程一致性

**Pre-Condition：**

多个进程可能共享同一 COW 页面。

**Post-Condition：**

所有进程均维持正确的数据隔离和物理页生命周期。

**Case 1：父进程先写**

父进程获得可写私有页；子进程继续看到原始数据。

**Case 2：子进程先写**

子进程获得可写私有页；父进程继续看到原始数据。

**Case 3：连续多次 fork**

引用计数与页面共享关系正确，不发生重复释放。

**Case 4：共享进程退出**

物理页引用计数正确变化；仍在使用页面的其他进程不受影响。

**Requirements：**

在当前工程的并发模型下，明确哪些引用计数和页表更新需要原子性或临界区保护。

### 功能五：独立测试

编写 COW 专项测试。

建议至少覆盖：

1. fork 后共享页的物理页号和引用计数检查。
2. 子进程首次写入。
3. 父进程首次写入。
4. 父子进程交替写入。
5. 多次 fork 后的写入隔离。
6. 只读代码段非法写入。
7. 单引用 COW 页恢复可写。
8. 子进程退出后的资源回收。
9. 页面分配失败后的错误处理。
10. COW 页表权限和 TLB 同步。

测试必须包含能够证明真实采用 COW 的证据：例如 fork 后、首次写入前共享同一物理页，写入后映射分离。

不得只依据用户程序最终打印结果来判断 COW 已成功。

新增测试可以放入 `code/user/` 或适当的独立测试目录，但不得修改原有官方测试源文件。

### 功能六：官方回归

完成 COW 后，执行：

```bash
cd /home/fall/oslab/OS/code

make clean
make -j2
make grade
```

要求保留原有全部必做功能。

目标是官方测试仍达到：

`130/130`

如出现回归失败，定位具体测试项和对应代码路径，修复真实根因。

不能修改官方测试或评分规则。

### 功能七：Dirty COW 分析与安全模拟

**Pre-Condition：**

已经理解并实现当前教学内核中的 COW。

**Post-Condition：**

能够说明真实 Dirty COW 漏洞的基本成因，以及本实验中的 COW 正确性如何与其相关。

**Requirements：**

1. 阅读老师要求的 Dirty COW 资料及可信的漏洞技术分析。
2. 说明真实 Linux Dirty COW 的只读私有映射、COW 失效与竞争条件。
3. 对照当前 ucore 的功能，检查是否具有复现真实漏洞所需要的机制。
4. 如果缺少相应接口，明确说明无法直接复现原始 CVE-2016-5195。
5. 可以在隔离的教学测试或纯软件状态模型中构造一个受控的 COW 一致性错误，展示违反只读保护或共享引用约束的后果。
6. 展示错误状态、对应的不变量违反及修正后的测试结果。
7. 不在正式稳定内核中保留故意引入的漏洞。
8. 不在宿主 Linux 系统上运行真实漏洞利用程序。

不得将教学模拟错误直接宣称为成功复现 Linux Dirty COW。

### 功能八：COW 状态机设计

创建清晰的状态转换说明。

至少描述：

- 独占可写。
- 多方共享且 COW 只读。
- COW 写入触发缺页异常。
- 分配私有页并复制。
- 引用计数变化。
- 恢复可写映射。
- 进程退出与物理页面回收。
- 错误处理状态。

对每次转换说明：

- 触发事件。
- 状态前置条件。
- PTE 权限变化。
- 物理页引用计数变化。
- 状态不变量。

可采用 Markdown 表格或 Mermaid 状态图。

### 功能九：报告与提示词归档

创建：

`report/lab5_cow_challenge.md`

报告包括：

1. COW 的设计目标和实现思路。
2. 涉及的关键源码文件及函数。
3. 页表权限与引用计数设计。
4. COW fork 的执行过程。
5. 缺页异常处理过程。
6. COW 状态机。
7. 测试用例及真实结果。
8. 官方回归测试。
9. Dirty COW 机制与安全模拟。
10. 实现过程中出现的问题及解决方法。
11. COW 与普通 fork 的性能和内存占用差异。
12. 老师关于用户程序预先加载时机、加载方式及其与常用操作系统区别的思考题。

将完整 Prompt 追加到：

`report/prompt.md`

并在：

`report/lab5_report.md`

增加 COW Challenge 总结及独立报告链接。

### 功能十：最终检查

执行：

```bash
git diff --check
git status --short
git diff --stat
```

最终报告：

- 是否成功实现 COW。
- 实际修改的源码文件。
- 页表标记和引用计数设计。
- COW 测试结果。
- 官方 `make grade` 分数。
- Dirty COW 分析及模拟情况。
- 是否存在未解决问题。
- 是否保持稳定 `lab5` 分支不变。

不自动执行 Git Commit 或 Push。


# Lab 5 · Prompt 9：COW 最终验收与提交准备

## [PROMPT]

请对已经完成的 Lab 5 COW Big Challenge 进行最终验收，确认代码、测试、报告和 Git 状态符合课程要求。

当前工作目录：

`/home/fall/oslab/OS`

当前开发分支：

`lab5-cow`

稳定分支：

`lab5`，提交 `aba7400`

本阶段主要进行检查和必要的最小修复，不再增加新功能。

不执行 Git Commit 或 Push。

## [RELY]

请检查实际工程中的：

- `code/kern/mm/pmm.c`
- `code/kern/mm/vmm.c`
- `code/kern/trap/trap.c`
- `code/user/cowtest.c`
- COW 构建配置
- `report/lab5_cow_challenge.md`
- `report/lab5_gdb_ecall_sret.md`
- `report/lab5_report.md`
- `report/prompt.md`

以及老师 Lab 5 的实验要求和当前 Git 状态。

## [GUARANTEE]

必须确认：

1. `lab5` 稳定分支仍保持 `aba7400`，没有被修改。
2. COW 实现符合 Sv39 PTE 权限和引用计数要求。
3. COW 专项测试均通过。
4. 启用 COW 时，官方评分保持 130/130。
5. 禁用 COW 时，原有深拷贝实现仍然可用。
6. 所有官方测试和评分脚本均保持原样。
7. Dirty COW 分析准确区分教学模拟与真实漏洞。
8. COW 报告包含状态机、测试结果及必要的实验分析。
9. 实验报告完整回答用户程序预加载时机及与常用操作系统的区别。
10. Git 工作区不包含意外生成文件或敏感信息。

## [SPECIFICATION]

### 功能一：COW 代码审查

**Pre-Condition：**

COW 代码已经实现，专项测试曾通过。

**Post-Condition：**

检查以下关键不变量：

- 原本只读的页面不能被 COW 意外升级为可写。
- 共享页面引用计数与实际映射一致。
- 页面复制失败不会破坏原有映射。
- 父子进程写入后数据保持隔离。
- `CLONE_VM` 语义不变。
- PTE 修改与 TLB 同步正确。
- `copy_to_user()` 不会绕过 COW 保护。

记录实际发现的问题，不得仅根据历史测试报告认定全部正确。

### 功能二：双模式回归测试

**Pre-Condition：**

工程支持 `COW_CHALLENGE=0` 和 COW 默认配置。

**Post-Condition：**

两种构建模式分别得到真实验证。

首先测试关闭 COW：

```bash
cd /home/fall/oslab/OS/code
make clean
make COW_CHALLENGE=0 grade
```

然后恢复并测试启用 COW：

```bash
make clean
make grade
```

确认构建参数实际生效，记录两种模式的测试结果。

随后运行 COW 内核和用户专项测试，保存真实输出。

如果测试失败，应定位和修复代码错误，不允许修改官方测试。

### 功能三：报告完整性

**Pre-Condition：**

相关报告已经存在。

**Post-Condition：**

确认报告包含：

- COW 设计与实现。
- PTE 权限变化。
- 页面引用计数。
- COW 状态转换。
- 专项测试。
- 官方评分。
- Dirty COW 原理及安全模拟。
- 用户程序预加载思考题。
- 实际 Bug 及修复记录。
- 多 Hart 和远程 TLB shootdown 的实现限制。

不得编造测试证据。

### 功能四：Git 检查与最终交付

执行：

```bash
git status --short
git diff --check
git diff --stat
git log -3 --oneline
```

重点检查是否存在误加入的构建产物、临时文件或敏感信息。

在 `report/lab5_cow_challenge.md` 中补充最终验收结果。

最终报告：

1. COW 正确性审查结果。
2. COW 开启和关闭时的测试分数。
3. 专项测试结果。
4. 实验报告是否完整。
5. 实际修复的问题。
6. Git 工作区状态。
7. 是否建议将当前代码提交为 Lab 5 COW 完整版本。

不自动 Commit，不自动 Push。


# Lab 5 · Prompt 10：最终版本提交与分支合并

## [PROMPT]

当前 Lab 5 已经全部完成并通过最终验收。

请安全地完成 Lab 5 最终 Git 提交和分支合并，为后续 Lab 6 的开发做好准备。

当前工程：

- 工作目录：`/home/fall/oslab/OS`
- 当前分支：`lab5-cow`
- 必做稳定版：`lab5`，提交 `aba7400`
- COW 测试：10/10 PASS
- COW 开启与关闭：官方评分均为 130/130

本次只执行版本管理、必要的验证和状态检查，不修改核心功能代码。

**不执行 Git Push，不迁移目录，不提前创建 Lab 6 分支。**

## [RELY]

依赖当前真实 Git 仓库状态：

- `git status`
- `git diff`
- `git log`
- `git branch`
- `git tag`

以及：

- `code/`：全部实验源码和测试。
- `report/`：实验报告、双 GDB 日志、COW 设计文档和 Prompt 记录。

必须保留：

- `code/user/cowtest.c`
- `report/cow_state_model.py`
- `report/lab5_cow_challenge.md`

同时保留所有已经修改的源码和报告。

## [GUARANTEE]

最终必须满足：

1. COW 成果被完整提交到 `lab5-cow`。
2. `aba7400` 被保留为明确的必做稳定版检查点。
3. `lab5` 分支合并 COW 完整成果。
4. 保留完整 Git 历史，不使用 Squash 或强制覆盖。
5. 合并后的 `lab5` 官方评分仍为 130/130。
6. 所有实验代码、报告及调试日志纳入版本控制。
7. 不提交 `bin/`、`obj/` 等构建产物。
8. 不修改 Lab 4 归档。
9. 不自动 Push。
10. 不创建 Lab 6 分支。

## [SPECIFICATION]

### 功能一：提交前检查

**Pre-Condition：**

当前处于 `lab5-cow`，COW 成果尚未提交。

**Post-Condition：**

确认所有预期文件已包含，且无额外文件。

执行：

```css
git status --short
git diff --check
git add -A -- code report
git diff --cached --check
git diff --cached --name-status
```

检查暂存区，确认包含全部 COW 代码、测试与报告。

将本次 Prompt 追加到 `report/prompt.md` 并一同纳入提交。

### 功能二：创建 COW Commit

**Pre-Condition：**

暂存区内容已确认正确。

**Post-Condition：**

在 `lab5-cow` 创建提交：

```sql
git commit -m "lab5: implement and verify COW challenge"
```

记录提交哈希。

不得提交构建产物或无关文件。

### 功能三：保护必做稳定版

**Pre-Condition：**

`lab5` 仍指向 `aba7400`。

**Post-Condition：**

为必做稳定版创建标签：

`lab5-mandatory-130`

必须检查标签是否已存在；如果存在，核对其目标，不得强制覆盖。

### 功能四：合并到 lab5

**Pre-Condition：**

COW Commit 已成功创建，且工作区干净。

**Post-Condition：**

执行：

```css
git switch lab5
git merge --ff-only lab5-cow
```

如果无法 Fast-forward 合并，应停止并说明原因，不得自动执行强制重置、Rebase 或其他危险操作。

### 功能五：最终回归

**Pre-Condition：**

`lab5` 已包含全部 COW 成果。

**Post-Condition：**

在 `code/` 目录重新执行：

```go
make clean
make grade
```

确认最终 `lab5` 分支官方评分为 130/130。

若失败，保留日志并报告，不得通过修改官方测试获得通过。

### 功能六：最终状态检查

执行：

```lua
git branch -vv
git log -5 --oneline --decorate
git status --short
git tag --list
```

最终报告：

1. COW 提交哈希。
2. `lab5` 当前提交哈希。
3. 必做稳定版标签。
4. 是否成功合并。
5. 最终官方评分。
6. 工作区是否干净。
7. 是否已具备归档 Lab 5、开始 Lab 6 的条件。

不执行 Git Push，也不切换到 Lab 6。

# Lab 5 · Prompt 11：最终完整验收、修复、报告整理与 GitHub 推送

你是一名精通 RISC-V、ucore、QEMU、GDB、虚拟内存与进程管理的操作系统工程师。

请对我已经完成的南开大学操作系统 Lab 5 进行一次全面审查和必要修复，要求达到可以正式提交的质量。

**本任务要求你直接执行，不只是提出建议。完成所有修改、测试和审查后，直接 Git Commit 并 Push 到远程 `origin/lab5`。不要把最终成果仅保留在本地。**

## 一、项目位置及基本要求

- 项目根目录：`/home/fall/oslab/OS`
- 代码目录：`/home/fall/oslab/OS/code`
- 目标分支：`lab5`
- GitHub 仓库：`https://github.com/FallAndy/OS`
- 实验报告目录：`report/`
- 学号：`2413995`

最终只提交到远程 `lab5` 分支。

不要创建或推送其他分支，不需要 Pull Request，不要修改远程 `lab1`、`lab2`、`lab3`、`lab4` 分支，不要强制推送。

## 二、首先检查 Git 状态及稳定基线

1. 检查 `git status`、本地分支、远程分支、标签、提交记录及 `git reflog`。
2. 确认本地是否存在名为 `lab5-mandatory-130` 的稳定分支、标签或其他 Git 引用。
3. 已知经过验证的必做基线提交为 `aba74006fd64835a26b2db30a1768ae61452ac5b`，提交说明为 `lab5: mandatory exercises and dual-gdb verified`。
4. 当前远程 `lab5` 已经包含 COW Challenge 的实现，不得因为对照稳定版而覆盖 COW 代码。
5. 如果 `lab5-mandatory-130` 不存在，应如实记录，并使用上述已知提交作为必做基线对照。
6. 检查未提交修改并妥善保留，不得直接丢弃用户已有工作。
7. 最终在 `lab5` 分支完成开发、提交及推送。

## 三、清理所有无关内容

最终 `lab5` 分支应只包含 Lab 5 实验及其运行所必需的文件。

重点检查：

- `report/` 是否还有实验 1～4 的历史报告、图片、临时文件或无关文档。
- `code/verification/` 是否保留了实验 3、实验 4 的专用日志、测试脚本等历史内容。
- `report/prompt.md` 是否混入此前实验无关的 Prompt 记录。
- 是否存在已经过时的 Markdown、调试日志、临时文件及重复文件。
- README、报告路径及 Markdown 链接是否正确。

注意：**Lab 5 依赖 Lab 2、3、4 已实现的物理内存、页表、Trap、进程管理等代码，这些必要源码必须保留。**

清理的是无关报告和历史实验产物，不是删除 Lab 5 正常运行依赖的代码。

不要删除 Lab 5 的 COW 测试、GDB 脚本、原始日志和用于证明实验完成的证据。

## 四、完整审查四个必做模块

严格按照现有 Lab 5 指导书检查：

1. 用户态系统调用、参数传递、`ecall` 处理和系统调用分发表。
2. 第一个用户进程创建、ELF 装载、用户地址空间和用户态返回。
3. `do_fork()`、`copy_mm()`、`dup_mmap()`、`copy_range()`、TrapFrame 与父子进程管理。
4. `do_exit()`、`do_yield()`、`do_kill()`、`do_wait()`、僵尸进程回收和进程调度。

同时检查 `SAVE_ALL`、`RESTORE_ALL`、`sscratch`、`sstatus`、`sepc` 及权限切换的正确性。

重点排查资源泄漏、页表权限、错误处理、异常退出、引用计数和用户指针访问。

发现真实问题才修改核心代码，不要为了重构而破坏已通过测试的实现。

必须保留指导书要求的 `lab5` 注释，并确保原有 `YOUR CODE` 已正确替换为学号 `2413995`。

## 五、完整审查 COW Big Challenge

重点检查：

- `PTE_COW` 标志及只读映射。
- fork 时共享物理页和引用计数变化。
- Store Page Fault 触发后的页面复制。
- 单引用页面直接恢复写权限。
- 原生只读页面不能错误升级为可写。
- 多次 fork、进程退出及引用计数回收。
- `copy_to_user()` 的 COW 处理。
- TLB 刷新。
- 内存分配失败及状态回滚。
- `COW_CHALLENGE=0` 时原有深拷贝逻辑仍可正常运行。

还需要核对指导书的 Dirty COW 扩展要求。

目前项目已有 `report/cow_state_model.py`，它只是 Python 安全状态模型，并非 Linux Dirty COW 的真实漏洞复现。

请判断现有实现是否足以满足课程要求。如果需要增强，优先采用安全、可控的 ucore 内部错误状态或隔离不变量测试，并在报告中明确模拟边界；不得运行真实漏洞利用程序，也不得在正式内核中留下故意设计的权限绕过漏洞。

必须保留或完善 COW 状态机与设计报告。

## 六、复查双 GDB 调试及全部证据

核对：

- `report/lab5_gdb_ecall_sret.md`
- `report/lab5_gdb/host_dual.gdb`
- `report/lab5_gdb/guest_dual.gdb`
- `report/lab5_gdb/host_gdb.log`
- `report/lab5_gdb/guest_gdb.log`

确认 Guest/Host GDB 已记录：

- 用户态 `ecall`。
- QEMU `trans_ecall()`。
- `riscv_cpu_do_interrupt()`。
- 内核系统调用处理。
- `trans_sret()`。
- `helper_sret()`。
- S-mode 返回 U-mode。

报告必须解释 TCG Translation、QEMU 源码以及与 Lab 2 MMU 双 GDB 调试的区别和联系。

补充真实调试中遇到的 `value has been optimized out`、变量作用域消失，以及通过 `RISCVCPU` 指针读取寄存器的解决方法。

不得编造调试日志、寄存器值或实验截图。

## 七、统一完善所有 Lab 5 报告

全面检查并修订：

- `report/lab5_report.md`
- `report/lab5_cow_challenge.md`
- `report/lab5_gdb_ecall_sret.md`
- `report/lab5_final_audit.md`
- `report/lab5_framework_integration.md`
- `report/prompt.md`

要求：

1. 保留必要的真实实现过程和实验记录。
2. 使主报告完整说明四个必做模块、COW Challenge 和双 GDB 分支任务。
3. 详细说明核心函数、调用链、设计思路及结果。
4. 保证 Spec、Prompt、AI 协作及 Bug 修复过程符合指导书要求。
5. 补充与操作系统原理的联系、区别以及未覆盖的内容。
6. 消除不同报告之间的矛盾和重复结论。
7. 将历史阶段的“尚未完成、尚未提交”与现在的最终完成状态明确区分。
8. 当前已经实现的 COW 不应再被笼统描述成未实现。
9. 全部测试结果必须有真实执行记录支持，不能伪造 PASS 或分数。
10. 所有 Markdown 链接都必须有效，报告可直接在 GitHub 阅读。

以准确、清晰、完整为优先，避免无意义的重复文字。

## 八、运行全部测试并解决异常

所有验证必须真正执行，不能仅从已有报告推断通过。

首先进行干净编译：

`make clean`

`make -j2`

然后执行官方：

`make grade`

**要求官方 13 项测试全部通过，最终成绩为 `Total Score: 130/130`。**

之前曾出现 `no $qemu_out`，请重点检查 QEMU 可执行文件、调试端口 1234、残留进程、评分脚本启动命令、OpenSBI、运行环境和输出日志。

必须定位真实原因。不能通过修改官方评分断言、直接打印测试标志或绕过测试来取得成绩。

完成默认模式后，再运行：

`make clean`

`make COW_CHALLENGE=0 grade`

确保关闭 COW 后仍为 130/130。

之后恢复默认 COW，并运行：

`make clean`

`make COW_CHALLENGE=1 grade`

验证 COW 开启时仍为 130/130。

再运行 COW 专项测试：

`make clean`

`make COW_CHALLENGE=1 COW_TEST=1 build-cowtest`

`make COW_CHALLENGE=1 COW_TEST=1 qemu`

要求内核五项测试全部 PASS，用户态五项测试全部 PASS，并且内存检查通过。

最后检查 Dirty COW 安全模型，必要时验证 GDB 脚本可复现性。

上述所有测试都应记录命令、结果、失败原因及必要的修复步骤。

## 九、最终提交前的验收

必须确认：

- 四个必做模块完整。
- COW Challenge 完整。
- 双 GDB 报告与证据完整。
- 实验报告满足指导书要求。
- 没有不属于 Lab 5 的历史报告及无关验证产物。
- 必需的 Lab 2～4 基础源码仍然完整。
- 所有必要测试实际通过。
- 未篡改官方测试文件及评分标准。
- `git diff --check` 通过。
- Git 暂存清单没有构建产物、凭据或无关文件。
- 最终默认构建配置正确。

如果某项测试失败，继续排查并修复，不要把失败描述为成功。

如果存在无法解决的阻塞问题，必须如实报告，不得在没有满足验收条件时宣称全部完成。

## 十、自动 Git Commit 和 Push

这是本任务的强制要求。

**当且仅当上述必要测试全部通过后，直接完成 Git 提交和远程推送，不要停在本地修改阶段，也不要额外等待我手工执行 Git 命令。**

提交到：

`origin/lab5`

建议提交信息：

`lab5: finalize mandatory tasks, COW challenge and reports`

推送成功后执行：

`git status --short`

`git rev-parse HEAD`

`git ls-remote origin refs/heads/lab5`

核对本地 HEAD 与远程分支 SHA 一致，并确认工作区干净。

不要使用 `git push --force`，不要删除或更改其他实验分支。

## 十一、最终向我汇报

完成后简洁报告：

1. `lab5-mandatory-130` 是否存在，以及稳定基线的实际 SHA。
2. 删除了哪些无关文件。
3. 修复了哪些真实代码问题。
4. 完善了哪些报告。
5. 官方默认测试分数。
6. COW 开启、关闭时的官方测试分数。
7. COW 内核与用户态专项测试结果。
8. 双 GDB 和 Dirty COW 扩展要求的核查结果。
9. Git Commit SHA 和远程推送是否成功。
10. 是否还有未完成的指导书要求。

**最终交付必须是远程 GitHub `lab5` 分支中的完整、经过验证的代码和实验报告，而不是一份修复建议或仅存在于本地的修改。**

请现在开始执行。不要在完成审查后停下来询问是否需要继续；在安全、不破坏其他分支的前提下，自主完成修复、测试、文档整理、提交和推送。
