# Lab 5 Copy on Write（COW）Big Challenge

## 1. 目标与总体设计

普通 `fork()` 会立即为子进程复制每个已映射用户页。COW 将复制延迟到首次写入：父子进程先共享物理页；原本可写的映射清除 `PTE_W` 并设置 `PTE_COW`；用户写入触发 Store Page Fault 后，内核再根据引用计数复制或原地恢复写权限。

本实现默认通过 `COW_CHALLENGE=1` 启用。`COW_CHALLENGE=0` 保留原来的深拷贝路径，便于对照和回归。`CLONE_VM` 仍共享同一个 `mm_struct`，不经过普通 `fork()` 的 COW 页表复制。

核心不变量如下：

1. `PTE_COW` 只表示“原本可写、当前因 COW 暂时只读”的叶子映射。
2. 原本只读的代码或只读数据页绝不设置 `PTE_COW`，因此不能通过缺页处理获得写权限。
3. 每个有效用户 PTE 对物理页贡献一个引用；共享、拆分、解除映射必须同步调整 `Page.ref`。
4. 更新当前 Hart 可见的叶子 PTE 后立即执行 `sfence.vma`，不能继续使用旧的可写或只读 TLB 项。
5. 新页复制及映射成功前不减少旧页引用，失败时原映射保持不变。

## 2. 修改文件与关键函数

| 文件 | 修改内容 |
| --- | --- |
| `code/kern/mm/mmu.h` | 在 Sv39 RSW bit 8 定义 `PTE_COW=0x100` |
| `code/kern/mm/pmm.c` | `copy_range()` 将普通 fork 改为共享页并建立 COW/只读映射 |
| `code/kern/mm/vmm.c` | 实现 `do_pgfault()`、COW 拆分/升级、`copy_to_user()` 的 COW 处理和内核专项检查 |
| `code/kern/trap/trap.c` | 分发 `CAUSE_STORE_PAGE_FAULT`，成功后重试原指令，非法用户写入则终止进程 |
| `code/Makefile` | 增加 `COW_CHALLENGE` 与 `COW_TEST` 构建开关 |
| `code/user/cowtest.c` | 增加真实用户态 fork/写故障/隔离/只读保护测试 |
| `report/cow_state_model.py` | 增加不触碰内核和宿主机的安全状态模型 |

## 3. PTE 标记与引用计数

Sv39 叶子 PTE 的 bit 9:8 为 RSW，供 Supervisor 软件使用。工程原先只定义了 `PTE_SOFT=0x300`，未使用其中任一位。本实现选择 bit 8：

```c
#define PTE_COW 0x100
```

它不进入 PPN，`PTE_ADDR()` 会屏蔽低 10 位，因此不会改变物理页号。合法状态为：

| 映射语义 | `PTE_W` | `PTE_COW` | 写入结果 |
| --- | ---: | ---: | --- |
| 普通可写独占页 | 1 | 0 | 直接写 |
| COW 共享页 | 0 | 1 | Store Page Fault，进入 COW 处理 |
| 原生只读页 | 0 | 0 | 非法 Store Page Fault，不能升级 |

`page_insert()` 在子页表建立共享映射时把引用计数加一；COW 拆分时，新映射替换旧映射，`page_insert()` 将新页引用变为 1，并把旧页引用减一；退出时 `page_remove_pte()` 对每个有效映射减一，最后一个映射消失后归还物理页。

## 4. COW fork 流程

`copy_mm()` 对普通 `fork()` 建立独立的 `mm_struct` 和页表，再由 `dup_mmap()` 复制 VMA，并调用 `copy_range()`：

1. 未映射地址保持未映射，不预分配页面。
2. 原本可写的有效叶子：子映射先以 `PTE_COW`、无 `PTE_W` 的权限插入；成功后父 PTE 同样清除 `PTE_W/PTE_D` 并设置 `PTE_COW`，随后刷新父地址的 TLB。
3. 已经处于 COW 的页面（连续 fork）继续共享并增加引用。
4. 原本只读的页面共享同一物理页，但不设置 COW。
5. 子映射建立失败时不修改当前父 PTE；此前已转换的父 PTE 即使在子地址空间清理后只剩一个引用，也仍是合法状态，首次写入会走单引用快速路径恢复可写。

`CLONE_VM` 分支没有被改造成 COW：它仍增加 `mm_count` 并让线程共享整个地址空间。

## 5. Store Page Fault 与内核代写用户内存

`trap.c` 对 `CAUSE_STORE_PAGE_FAULT` 调用：

```c
do_pgfault(current->mm, CAUSE_STORE_PAGE_FAULT, tf->tval)
```

处理函数只有在地址位于 `VM_WRITE` VMA、PTE 有效、`PTE_COW=1` 且 `PTE_W=0` 时才接受故障：

- `ref > 1`：先分配新页并复制 4096 字节，再建立当前进程的可写私有映射；旧页引用由映射替换自动减少。
- `ref == 1`：物理页已经独占，直接清除 `PTE_COW` 并设置 `PTE_W/PTE_A/PTE_D`，不分配和复制页面。
- 分配失败：返回 `-E_NO_MEM`，原 PTE、旧页内容和引用计数均不改变。
- 原生只读页或无效地址：返回 `-E_INVAL`；用户进程以 `-E_KILLED` 退出，内核态非法故障仍 panic。

成功处理后不推进 `sepc`，CPU 返回时重试原 Store 指令。每次映射权限或 PPN 变化后由 `tlb_invalidate()` 执行 `sfence.vma`。

`copy_to_user()` 是容易遗漏的路径：内核在 `waitpid()` 等系统调用中会直接向用户虚拟地址写数据，不能绕过 COW。当前实现先检查 VMA，再逐页检查 PTE；遇到 `PTE_COW` 时调用同一 COW 解析逻辑，确认最终具有 `PTE_W` 后才执行 `memcpy()`。

## 6. COW 状态机

| 当前状态 | 触发事件 | PTE 变化 | 引用计数变化 | 下一状态与不变量 |
| --- | --- | --- | --- | --- |
| 独占可写 | 普通 `fork()` | 父子均 `W:1→0, COW:0→1` | `1→2` | 多方共享 COW；同一 PPN，均不可直接写 |
| 多方共享 COW | 再次 `fork()` | 新子进程同样 `W=0,COW=1` | `n→n+1` | 所有映射仍指向同一只读 PPN |
| 多方共享 COW | 某进程首次写 | 写入者换 PPN，`COW:1→0,W:0→1` | 旧页 `n→n-1`，新页 `0→1` | 写入者私有可写；其他映射内容不变 |
| 单引用 COW | 最后一个其他进程退出或已拆分后写入 | PPN 不变，`COW:1→0,W:0→1` | 保持 1 | 独占可写，不进行无意义复制 |
| 原生只读 | 写入 | 无变化 | 无变化 | 拒绝访问；绝不能进入可写状态 |
| 任意有效映射 | 进程退出/解除映射 | PTE 清零 | `n→n-1`；到 0 时释放 | 仍被引用的页继续有效 |
| 多方共享 COW | 新页分配失败 | 无变化 | 无变化 | 返回错误，旧共享状态完整保留 |

当前 QEMU 默认只启用一个 Hart。PTE 与引用计数的关键转换使用本地关中断临界区，足以防止单 Hart 时钟调度在半更新状态切换进程；这不等价于 SMP 保护。若未来启用多 Hart，需要按物理页或地址空间增加真正的跨 CPU 锁/原子引用计数，并实现远程 TLB shootdown。

## 7. 独立测试与真实结果

### 7.1 内核级结构测试

执行：

```bash
cd /home/fall/oslab/OS/code
make clean
make COW_TEST=1 -j2
timeout 25s make COW_TEST=1 qemu
```

真实输出：

```text
COW kernel test 1 - shared PFN/refcount: PASS (ppn=804ad ref=2)
COW kernel test 2 - read-only protection: PASS
COW kernel test 3 - split and isolation: PASS
COW kernel test 4 - single-owner promotion: PASS
COW kernel test 5 - allocation failure rollback: PASS
COW kernel tests: PASS
```

这里直接读取父子 PTE，证明首次写入前 PFN 相同且引用为 2；写入后 PPN 分离且内容互不影响。分配失败使用仅在 `COW_TEST=1` 构建存在的受控故障注入，不耗尽真实内存；检查失败前后 PTE、引用计数和空闲页数完全相同。测试结束后两个临时地址空间全部销毁，空闲页数恢复。

### 7.2 用户态真实 Trap/TLB 测试

执行：

```bash
make clean
make COW_TEST=1 build-cowtest
timeout 35s make COW_TEST=1 qemu
```

真实输出：

```text
COW user test 1 - child-first isolation: PASS
COW user test 2 - parent-first isolation: PASS
COW user test 3 - repeated fork/refcount: PASS
COW user test 4 - post-exit single owner: PASS
invalid store page fault at 0x0000000000801070
COW user test 5 - read-only write rejected: PASS
COW user tests: PASS
all user-mode processes have quit.
init check memory pass.
```

该测试真实经过用户 `fork()`、活动页表、Store Page Fault、Trap 返回和 TLB 刷新，而不是只调用内部辅助函数。只读测试中的错误信息是预期行为：子进程写只读 ELF 段，被内核拒绝并以 `-E_KILLED` 回收，父进程确认只读值未改变。

### 7.3 深拷贝对照构建

执行 `make clean && make COW_CHALLENGE=0 -j2` 成功，说明保留的普通复制路径仍可构建，用于教学对照。

## 8. 官方回归测试

执行：

```bash
cd /home/fall/oslab/OS/code
make clean
make -j2
make grade
```

13 项官方测试的 result 和 output 均为 OK，真实结果：

```text
Total Score: 130/130
```

官方 `grade.sh`、`inject.py` 和测试源文件未作修改。

## 9. Dirty COW 分析与安全模拟

[Dirty COW 项目说明](https://dirtycow.ninja/)、[NVD CVE-2016-5195](https://nvd.nist.gov/vuln/detail/CVE-2016-5195) 和 [Red Hat CVE 说明](https://access.redhat.com/security/cve/cve-2016-5195) 均把问题归因于 Linux 对私有只读映射执行 COW break 时的竞争：本来不应修改文件后备只读页的强制写路径，在与页面失效/重新建立映射竞争时错误地获得了对原页面的写访问。Linux 修复提交为 [`19be0eaffa3a`](https://git.kernel.org/cgit/linux/kernel/git/torvalds/linux.git/commit/?id=19be0eaffa3ac7d8eb6784ad9bdbc7d67ed8e619)。

本实验不能直接复现原始 CVE，原因是当前 ucore：

- 没有 `mmap(MAP_PRIVATE)` 文件后备映射；
- 没有 Linux `get_user_pages(FOLL_WRITE/FOLL_FORCE)` 路径；
- 没有 `/proc/self/mem`、`madvise(MADV_DONTNEED)` 和相应页缓存失效机制；
- 默认只有一个 Hart，缺少该漏洞所依赖的真实并发窗口。

因此没有在宿主 Linux 运行漏洞程序，也没有在正式内核中故意加入竞态。安全模拟位于 `report/cow_state_model.py`：错误模型直接改写共享后备页，断言检测到父进程内容被污染；修正模型先复制并调整引用，再写私有页，同时拒绝把原生只读映射升级为可写。真实输出：

```text
Broken model detected: shared-page isolation invariant violated
Fixed model: isolation, refcount, and read-only invariants PASS
```

这只是受控的不变量演示，不是 Linux Dirty COW 的成功复现。

## 10. 问题与解决方法

1. 初始工程没有 `do_pgfault()` 实现。解决方法是建立严格的 COW 判定，而不是把所有 Store Page Fault 当作可恢复缺页。
2. 只处理用户 Store 会遗漏 `waitpid()` 的状态回写。解决方法是让 `copy_to_user()` 在写入前逐页解析 COW。
3. fork 中途失败可能让父进程部分页面已经只读化。该状态仍然合法：子地址空间清理后引用回到 1，父进程首次写走原地升级路径。
4. 测试不能只看用户最终输出。解决方法是增加内核级 PTE/PFN/refcount 检查，并与真实用户 Trap 测试组合。
5. 真正耗尽物理内存会干扰运行内核。解决方法是在测试构建中使用一次性分配失败注入，验证回滚后立即关闭，不影响正式构建。

## 11. COW 与普通 fork 的开销差异

若父进程有 `N` 个驻留用户页，普通 fork 初始需要分配并复制 `N×4096` 字节，时间和新增数据页均为 `O(N)`。COW fork 仍需遍历 PTE 并创建子页表，但不立即复制数据页；只读或从未被写的页面始终共享。代价是每个首次写入页面多一次 Trap、一次可能的页面分配/复制和 TLB 刷新。

本次内核测试给出了实际共享证据：fork 后父子 PTE 指向同一 `ppn=804ad`、`ref=2`；首次写后 PPN 分离。对于 fork 后立即 exec/exit 的常见场景，COW 避免了绝大多数无用复制；对于父子随后写遍全部页面的场景，总复制量接近深拷贝，并额外承担缺页异常开销。

## 12. 用户程序何时预加载及与通用 OS 的区别

本工程在构建阶段把所有用户 ELF 先链接为 `obj/__user_*_out`，再以 binary object 形式链接进 `bin/kernel`。因此 QEMU 加载内核镜像时，用户程序字节已经位于内核映像的只读/数据区域。`user_main()` 选择对应的 `_binary_obj___user_*_out_start/_size` 符号，`load_icode()` 随后创建 VMA、立即分配每个 `PT_LOAD` 页面并复制内容，同时预分配四个用户栈页。

常用操作系统通常在 `exec` 时从文件系统读取可执行文件，先建立文件后备 VMA，再通过需求分页按访问装入页，并可由页缓存共享文件内容。本实验尚无完整文件系统、页缓存、磁盘换入和通用需求分页，采用“构建时嵌入 + exec 时立即装页”能降低依赖、便于聚焦特权级、页表和进程生命周期，但会增大内核镜像并提前占用内存。

## 13. 结论与限制

COW fork、Store Page Fault、单引用优化、只读保护、内核 copyout、引用计数、TLB 同步、失败回滚和退出回收均已实现并通过专项测试；官方回归保持 130/130。没有阻塞提交的已知功能错误。

当前限制是仅验证单 Hart 模型，尚未实现 SMP 原子引用计数与远程 TLB shootdown；分配失败采用安全注入而非真实耗尽；Dirty COW 部分是状态模型而非 CVE 复现。这里原先记录的“COW 仅位于 `lab5-cow`、尚未 Commit/Push”是开发阶段状态；后续已提交并快进合并到最终 `lab5`，必做基线仍由 `lab5-mandatory-130` 标签保留。

## 14. 最终验收（2026-12-02）

### 14.1 代码审查结论

最终审查重新沿 `do_fork()`、`copy_mm()`、`dup_mmap()`、`copy_range()`、Store Page Fault、`do_pgfault()`、`copy_to_user()` 和退出回收路径检查实际代码，结论如下：

- 原生只读 PTE 不设置 `PTE_COW`，且故障处理同时要求 `VM_WRITE` 与 `PTE_COW`，不会意外升级只读页。
- 每个新增共享映射由 `page_insert()` 增加引用；拆分和解除映射分别减少旧页引用，专项检查观察到 fork 后同一 PFN 的引用数为 2。
- 多引用拆分先分配并复制新页，成功映射后才减少旧页引用；受控分配失败时 PTE、引用和空闲页数均保持不变。
- 父先写、子先写、多次 fork、子进程退出后的单引用写入均保持数据隔离。
- `CLONE_VM` 仍直接共享 `mm_struct`，没有进入普通 fork 的 COW 复制路径。
- 父映射权限改变、COW 拆分和单引用升级均调用 `tlb_invalidate()`；真实用户测试证明活动页表中的旧 TLB 权限没有残留。
- `copy_to_user()` 在内核执行用户地址写入前逐页解析 COW，不会绕过隔离规则。

本轮没有发现可复现的核心代码缺陷，因此没有修改已通过测试的 COW 实现。

### 14.2 双模式官方回归

关闭 COW：

```bash
make clean
make COW_CHALLENGE=0 grade
```

13 项官方测试全部为 OK，真实结果：

```text
Total Score: 130/130
```

恢复默认 COW：

```bash
make clean
make grade
```

13 项官方测试再次全部为 OK，真实结果：

```text
Total Score: 130/130
```

这证明 `COW_CHALLENGE=0` 的深拷贝路径和默认 `COW_CHALLENGE=1` 的 COW 路径均可用。官方 `grade.sh`、`inject.py`、`test_lab5.c` 和 `test_lab5.h` 与稳定基线相比无差异。

### 14.3 最终专项测试

执行：

```bash
make clean
make COW_TEST=1 build-cowtest
timeout 35s make COW_TEST=1 qemu
```

内核 5 项检查和用户 5 项检查全部 PASS，输出仍包含：

```text
COW kernel tests: PASS
COW user tests: PASS
all user-mode processes have quit.
init check memory pass.
```

进入 Kernel Debug Monitor 后由 `timeout` 终止 QEMU，不属于测试失败。

### 14.4 报告与 Git 交付结论

报告已覆盖设计、PTE 权限、引用计数、状态机、失败路径、专项测试、双模式评分、Dirty COW 安全模型、用户程序预加载思考题，以及单 Hart/远程 TLB shootdown 限制。双 GDB 记录仍保存在 `lab5_gdb_ecall_sret.md`。

本节记录的是 2026-12-02 提交前状态；当时 COW 变更尚在工作区。后续 COW 已提交为 `08e82e8` 并快进合并到 `lab5`，`aba7400` 继续作为 `lab5-mandatory-130` 必做稳定标签保留。构建产物仍由 `.gitignore` 排除。

结论：COW 工作区已通过选择性暂存、提交和合并，不再属于“尚未提交”的状态。

## 15. 最终交付复验（2026-12-09）

最终交付前再次执行关闭 COW 与开启 COW 的原始官方评分，两种模式最终均为 `130/130`。开启 COW 后重新构建并运行专项内核，内核 5 项和用户态 5 项全部 PASS，随后输出 `init check memory pass.`。`cow_state_model.py` 再次检测到错误模型的共享页隔离破坏，并确认修正模型的 isolation、refcount 和 read-only 不变量全部通过。

官方评分曾因固定 1 秒的 QEMU/GDB 启动等待随机漏采单个测试输出；不同重试分别落在不同测试，且重跑均通过。该环境抖动没有通过修改 `grade.sh`、`inject.py` 或测试断言规避，最终分数来自未修改的官方流程。
