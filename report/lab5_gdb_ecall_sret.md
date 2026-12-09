# Lab 5 双 GDB 调试：ecall 与 sret

## 1. 调试目标与结论

本次使用两个不同体系结构的 GDB，真实观察了 `exit` 用户程序第一次字符输出系统调用的完整路径：

```text
U-mode 0x800102: ecall
  -> QEMU TCG 翻译 trans_ecall()
  -> QEMU 运行时 riscv_cpu_do_interrupt()
  -> S-mode __alltraps / SAVE_ALL
  -> trap() / exception_handler() / syscall() / sys_putc()
  -> __trapret / RESTORE_ALL
  -> QEMU TCG 翻译 trans_sret()
  -> QEMU 运行时 helper_sret()
  -> U-mode 0x800106
```

Guest GDB 与 Host GDB 的断点均真实命中。观察到的系统调用号为 `30`（`SYS_putc`），参数为 `0x49`（字符 `I`），返回值为 `0`。`ecall` 前后 PC 从 `0x800102` 转入 `0xffffffffc0200d6c` 所指向的 Trap 入口；`sret` 最终返回 `0x800106`，QEMU 内部特权级从 S-mode 的 `1` 改为 U-mode 的 `0`。

## 2. 实际调试环境

| 项目 | 实际值 |
| --- | --- |
| 宿主系统 | WSL2 Ubuntu 22.04，x86-64 |
| QEMU 运行版本 | QEMU 4.1.1，OpenSBI v0.4 |
| 日常 QEMU | `/home/fall/opt/qemu-4.1.1/bin/qemu-system-riscv64`，已 strip |
| Host GDB 使用的 QEMU | `/home/fall/opt/build/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64`，含 `debug_info`，未 strip |
| QEMU 源码 | `/home/fall/opt/src/qemu-4.1.1` |
| Host GDB | GNU gdb 12.1，调试 x86-64 QEMU 进程 |
| Guest GDB | GNU gdb 16.3.90，`riscv64-unknown-elf-gdb` |
| Guest 内核符号 | `code/bin/kernel` |
| 用户程序符号 | `code/obj/__user_exit.out` |

安装版和构建目录中的 QEMU 具有相同 Build ID `86e71b69caf0f52827f49db91037bd81311faf27`。安装版不含符号，因此 Host GDB 改用同一次构建留下的未剥离二进制；运行参数和固件仍与 `make qemu` 一致。

本地指导书位于 Lab 4 只读归档：

```text
/home/fall/oslab/archive/lab4/docs/course-guide/lab5/lab5_4_gdb_ecall.html
```

## 3. 双 GDB 的连接关系与命令

Host GDB 不连接 1234 端口，而是直接启动并调试 QEMU 的 x86-64 进程；QEMU 自己开放 Guest GDB Stub，RISC-V GDB 再连接该 Stub：

```text
Host GDB (x86-64)
  -> QEMU 4.1.1 进程
       -> TCG 模拟 RISC-V CPU
       -> GDB Stub tcp::1234
            <- Guest RISC-V GDB
```

实际 Host 端命令：

```bash
cd /home/fall/oslab/OS
gdb -q \
  /home/fall/opt/build/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64 \
  -x report/lab5_gdb/host_dual.gdb
```

脚本中的 QEMU 参数为：

```text
-machine virt -nographic -bios default
-kernel /home/fall/oslab/OS/code/bin/ucore.img
-gdb tcp::1234 -S
```

实际 Guest 端命令：

```bash
cd /home/fall/oslab/OS
riscv64-unknown-elf-gdb -q -batch \
  -x report/lab5_gdb/guest_dual.gdb
```

Guest GDB 加载：

```gdb
file /home/fall/oslab/OS/code/bin/kernel
add-symbol-file /home/fall/oslab/OS/code/obj/__user_exit.out
target remote localhost:1234
```

可复现脚本和原始日志：

- `report/lab5_gdb/host_dual.gdb`
- `report/lab5_gdb/guest_dual.gdb`
- `report/lab5_gdb/host_gdb.log`
- `report/lab5_gdb/guest_gdb.log`

本次采用可复现的批处理 GDB 会话，完整原始文本比终端窗口截图包含更多寄存器和调用栈信息。当前环境没有保存 GUI 终端截图；为避免把后期排版图片冒充真实终端截图，本报告只引用未经改写的 `.log` 原始证据。若提交平台额外要求 PNG，可在重新运行两个脚本时对日志中的 `[GUEST]`、`[HOST]` 段落进行终端截图。

## 4. Guest GDB：用户态 ecall

`obj/__user_exit.out` 是带调试信息的 RISC-V ELF64 可执行文件，入口为 `0x800020`。反汇编确认统一用户系统调用封装的 `ecall` 位于 `0x800102`。

Guest GDB 在执行前真实停止：

```text
pc = 0x800102 <syscall+46>
sp = 0x7ffffe40
a0 = 0x1e = 30
a1 = 0x49 = 73
=> 0x800102: ecall
   0x800106: sd a0,28(sp)
```

这次调用是 `SYS_putc('I')`。`a0` 保存系统调用号 30，`a1` 保存字符 `I` 的 ASCII 值 73。由于此时 CPU 在 U-mode，Guest GDB 尝试直接读取 `sstatus`、`sepc`、`scause`、`sscratch` 时收到 QEMU Stub 的 `remote failure reply '14'`；这是真实的特权级访问限制，不是日志缺失。Host GDB 在运行时同时记录到 `env->priv = 0`，确认当时处于 U-mode。

执行一条 `si` 后，Guest GDB 停在 Trap 入口的第一条交换栈指令之后：

```text
pc       = 0xffffffffc0200d70 <__alltraps+4>
sp       = 0xffffffffc04a2000
sstatus  = 0x8000000000046020
sepc     = 0x800102
scause   = 0x8
sscratch = 0x7ffffe40
```

`scause=8` 表示 U-mode environment call；`sepc` 保留触发异常的 `ecall` 地址；`csrrw sp, sscratch, sp` 已把用户栈 `0x7ffffe40` 放入 `sscratch`，并把 `sp` 换成进程内核栈顶。

## 5. Host GDB：QEMU 处理 ecall

### 5.1 TCG 翻译阶段

Host GDB 在 QEMU 4.1.1 源码 `target/riscv/insn_trans/trans_privileged.inc.c:24` 命中：

```text
[HOST] TCG translated a user-program ECALL
ctx->base.pc_next = 0x800102
#0 trans_ecall()
#1 decode_insn32()        insn=115
#2 decode_opc()
#3 riscv_tr_translate_insn()
#4 translator_loop()     max_insns=1
#5 gen_intermediate_code()
```

`insn=115` 即 `0x73`，对应 RISC-V SYSTEM 主操作码。`trans_ecall()` 调用：

```c
generate_exception(ctx, RISCV_EXCP_U_ECALL);
exit_tb(ctx);
ctx->base.is_jmp = DISAS_NORETURN;
```

它在生成 Translation Block 时发出“产生异常并结束 TB”的 TCG 操作，不在翻译阶段直接修改 Guest 的全部 Trap CSR。

### 5.2 TB 执行与异常分派

生成的宿主代码执行后，Host GDB 在 `target/riscv/cpu_helper.c:543` 命中：

```text
[HOST] runtime ECALL exception before delegation
exception_index = 0x8
priv = 0
pc = 0x800102
stvec = 0xffffffffc0200d6c
medeleg = 0xb109
```

真实调用栈为：

```text
riscv_cpu_do_interrupt()
  <- cpu_handle_exception()
  <- cpu_exec()
  <- tcg_cpu_exec()
  <- qemu_tcg_cpu_thread_fn()
```

`riscv_cpu_do_interrupt()` 根据当前 `env->priv` 把统一的 ecall 原因映射到对应特权级。由于 `medeleg` 的第 8 位有效，本次异常委托给 S-mode。QEMU 随后保存 `env->pc` 到 `sepc`，写入 `scause=8`，清除 SIE、设置 SPP/SPIE，把 PC 改为 `stvec`，并将模拟 CPU 特权级改为 S-mode。

## 6. ucore 系统调用处理路径

Guest GDB 真实命中：

```text
ecall
  -> __alltraps / SAVE_ALL
  -> trap()
  -> exception_handler()
  -> syscall()
  -> sys_putc()
```

进入 `exception_handler(tf)` 时：

```text
tf            = 0xffffffffc04a1ee0
tf->cause     = 0x8
tf->epc       = 0x800102
tf->gpr.a0    = 0x1e
tf->gpr.a1    = 0x49
sscratch      = 0
```

`SAVE_ALL` 在内核栈上建立 36 个 64 位槽的 TrapFrame，保存 31 个可写通用寄存器以及原始 `sp`、`sstatus`、`sepc`、`stval`、`scause`。保存 CSR 时使用 `csrrw s0, sscratch, x0` 将 `sscratch` 清零，因此嵌套的内核 Trap 能识别自己已经处于 S-mode。

`exception_handler()` 对 `CAUSE_USER_ECALL` 执行 `tf->epc += 4`，因为 `ecall` 是固定 32 位指令；不推进将导致 `sret` 后再次执行同一条系统调用。到达内核 `syscall()` 时，真实 TrapFrame 值为：

```text
current->tf->epc    = 0x800106
current->tf->gpr.a0 = 0x1e
current->tf->gpr.a1 = 0x49
```

`syscall()` 从 TrapFrame 取出编号和参数，分派到 `sys_putc()`，并把返回值 0 写回 `tf->gpr.a0`。因此返回用户态时 `a0=0`。

## 7. Guest GDB：sret 返回用户态

Guest GDB 在内核 `0xffffffffc0200e38` 的真实 `sret` 前停止：

```text
pc       = 0xffffffffc0200e38
sp       = 0x7ffffe40
a0       = 0
sstatus  = 0x8000000000046020
sepc     = 0x800106
scause   = 0x8
sscratch = 0xffffffffc04a2000
```

此时 `RESTORE_ALL` 已恢复通用寄存器和用户 `sp`，并把进程内核栈顶写入 `sscratch`，供下一次 U-mode Trap 交换栈使用；`sepc` 已指向 `ecall` 后一条指令。

执行一条 `si` 后：

```text
pc = 0x800106 <syscall+50>
sp = 0x7ffffe40
a0 = 0
=> 0x800106: sd a0,28(sp)
```

这证明 Guest 已从 S-mode 返回 U-mode，并继续执行系统调用封装中保存返回值的指令。返回 U-mode 后再次直接读取 S-mode CSR 同样被拒绝。

## 8. Host GDB：QEMU 处理 sret

### 8.1 TCG 翻译阶段

Host GDB 在 `trans_sret()` 的实际源码路径命中：

```text
[HOST] TCG translated kernel SRET
ctx->base.pc_next = 0xffffffffc0200e38
#0 trans_sret()
#1 decode_insn32()
#2 decode_opc()
#3 riscv_tr_translate_insn()
#4 translator_loop()
```

QEMU 4.1.1 的 `trans_sret()` 生成 `gen_helper_sret(cpu_pc, cpu_env, cpu_pc)`，随后结束当前 TB。复杂的 CSR 和特权级修改被放在运行时 helper 中，而不是全部展开为普通 TCG 算术操作。

### 8.2 helper_sret() 前后状态

进入 `helper_sret()` 时 Host GDB 记录：

```text
priv     = 1
pc       = 0xffffffffc0200e38
sepc     = 0x800106
mstatus  = 0x8000000000046020
sscratch = 0xffffffffc04a2000
```

执行到 `helper_sret()` 返回前：

```text
priv       = 0
return pc  = 0x800106
mstatus    = 0x8000000000046002
```

源码读取 `SPP` 决定目标特权级，把 `SIE` 恢复为原 `SPIE`，清理 `SPIE/SPP`，调用 `riscv_cpu_set_mode()` 切换到 U-mode，并返回 `sepc` 作为新 PC。真实调用栈中 `helper_sret()` 的调用者是 QEMU 的 `code_gen_buffer`，证明该 helper 是由已生成 TB 在运行时调用，而不是 Host GDB 只做了静态源码检查。

### 8.3 RESTORE_ALL 与 helper_sret 的职责区别

- ucore 的 `RESTORE_ALL` 从内核栈 TrapFrame 恢复 Guest 通用寄存器、`sstatus`、`sepc`、用户 `sp`，并准备 `sscratch`。这是 Guest 操作系统的软件责任。
- QEMU 的 `helper_sret()` 模拟 RISC-V CPU 执行特权指令的硬件语义，检查执行权限和 TSR，更新 SIE/SPIE/SPP、模拟特权级及下一条 PC。它不会理解 ucore 的 `struct trapframe`。

两者缺一不可：前者准备 CPU 应恢复的数据，后者按照 ISA 对这些 CSR 生效并完成真正的特权级返回。

## 9. TCG Translation 的作用

TCG 把 Guest RISC-V 基本块翻译成宿主 x86-64 代码并缓存为 Translation Block。普通指令通常转换成一组 TCG 中间操作；涉及异常或复杂特权状态的指令可以生成 helper 调用。

本次实测中：

1. `decode_insn32()` 解码 `ecall`/`sret`。
2. `trans_ecall()` 生成异常并强制结束 TB；运行生成代码后，由 `cpu_handle_exception()` 进入 `riscv_cpu_do_interrupt()` 更新 Guest Trap 状态。
3. `trans_sret()` 生成 `helper_sret()` 调用并结束 TB；helper 在运行时修改特权级和状态位，返回 `sepc`。
4. 翻译函数通常只在 TB 首次生成或失效重译时运行。若 TB 已缓存，只在翻译函数设置断点可能不再命中；运行时 helper 和异常分派仍会执行。本次从暂停复位状态启动并配合 Guest 单步，实际命中了翻译与执行两类路径。

## 10. 与 Lab 2 MMU 双 GDB 调试的比较

比较依据为 Git `lab2` 分支中 `report/report.md` 的真实记录。

相同点：

- 都使用 Host GDB 调试 QEMU 进程、Guest RISC-V GDB 调试 ucore。
- 都必须使用与运行二进制完全匹配的 QEMU 源码和调试符号，不能照搬其他版本函数名或行号。
- 都观察到 TCG 主循环、目标架构 helper 与 Guest 内核状态之间的协作。
- 都用条件断点减少无关命中，并保留真实寄存器、变量和调用栈证据。

不同点：

- Lab 2 选择内核虚拟地址 `0xffffffffc02000d6`，跟踪软件 TLB 未命中、`riscv_cpu_tlb_fill()`、`get_physical_address()`、Sv39 页表遍历和 `tlb_set_page()`；核心问题是“某次访存如何找到物理地址”。
- Lab 5 选择用户 `ecall` 和内核 `sret`，跟踪 `trans_ecall()`、`riscv_cpu_do_interrupt()`、`trans_sret()`、`helper_sret()`；核心问题是“某条特权指令如何改变控制流、CSR 和特权级”。
- Lab 2 的 Guest 证据以 `satp`、页表项和虚实地址为主；Lab 5 以 ABI 参数、TrapFrame、`sepc/scause/sscratch/sstatus` 和返回值为主。
- Lab 2 使用当时的 QEMU 7.0.0 调试构建；本次为保持当前 Lab 5 原始评分环境一致，使用 QEMU 4.1.1 + OpenSBI v0.4。

二者在实际执行中相互依赖：QEMU 在取出 `ecall`、Trap 入口和 `sret` 指令时仍需经过 MMU/TLB；而地址转换失败又会形成异常并进入类似的 Trap 分派机制。TCG 指令翻译、软件 TLB、页表遍历和异常处理是同一模拟 CPU 执行循环中的不同层次。

## 11. 真实问题与解决过程

1. **安装版 QEMU 无调试符号。** `file` 显示 `/home/fall/opt/qemu-4.1.1/bin/qemu-system-riscv64` 已 strip。检查后找到同 Build ID 的未剥离构建文件，并用它进行 Host GDB 调试，没有覆盖日常安装。
2. **源码不能使用 QEMU 7 版本代替。** 当前实际执行的是 4.1.1，因此断点均重新定位到 `/home/fall/opt/src/qemu-4.1.1` 的真实函数和行号。
3. **U-mode 无法直接读取 S-mode CSR。** Guest GDB 返回 `remote failure reply '14'`。本报告保留该失败，使用 Host GDB 的 `env->priv=0` 和进入 S-mode 后的 Guest CSR 读数补齐证据，没有伪造用户态 CSR 值。
4. **首轮 Host 日志重复。** 用户字符输出反复执行同一 `SYS_putc` 地址，导致条件仍满足。断点脚本加入一次性 convenience variables 后重跑，最终原始 Host 日志只有一次关键记录。
5. **调试清理。** Guest GDB 完成后显式终止本次 QEMU 和 Host GDB；最终确认没有相关进程，1234 端口未占用。
6. **优化变量与作用域。** QEMU 以优化选项构建，Host 日志中的 `trans_ecall()` 参数 `a`、翻译循环中的 `cpu` 以及部分调用者参数真实显示为 `<optimized out>`；单步越过语句后，局部变量还会因离开词法作用域而不可见。这不是 Guest 状态丢失，不能据此编造变量值。调试时优先在变量仍有效的源码行停下；若局部 `env` 被优化或超出作用域，则从仍可见的 `CPUState *cs` 获取 `RISCVCPU`，再读取其 `env`，等价的 GDB 表达式为 `((RISCVCPU *)cs)->env.pc`、`((RISCVCPU *)cs)->env.priv` 等。该方法只用于恢复可观测入口，报告中的具体数值仍以原始 Host/Guest 日志实际打印内容为准。

AI 协作主要用于核对当前版本真实符号、生成可复现断点脚本、识别重复日志原因和整理证据。所有寄存器值、调用栈和断点命中均来自本次实际 GDB 日志。

## 12. 稳定基线回归

本次没有修改 `code/` 下的核心源码、官方测试或评分规则。双 GDB 会话结束后重新执行：

```bash
cd /home/fall/oslab/OS/code
make grade
```

13 项测试的 result/output 均为 `OK`，最终真实结果：

```text
Total Score: 130/130
```

因此本次调试没有破坏 Lab 5 必做功能基线。
