set pagination off
set confirm off
set print pretty on
set logging file /home/fall/oslab/OS/report/lab5_gdb/host_gdb.log
set logging overwrite on
set logging enabled on

set $ecall_translation_seen = 0
set $ecall_runtime_seen = 0
set $sret_translation_seen = 0
set $sret_entry_seen = 0
set $sret_post_seen = 0

set args -machine virt -nographic -bios default -kernel /home/fall/oslab/OS/code/bin/ucore.img -gdb tcp::1234 -S

break /home/fall/opt/src/qemu-4.1.1/target/riscv/insn_trans/trans_privileged.inc.c:24
commands
  silent
  if ctx->base.pc_next >= 0x800000 && ctx->base.pc_next < 0x900000 && $ecall_translation_seen == 0
    set $ecall_translation_seen = 1
    printf "\n[HOST] TCG translated a user-program ECALL\n"
    printf "ctx->base.pc_next = 0x%lx\n", ctx->base.pc_next
    bt 6
  end
  continue
end

break /home/fall/opt/src/qemu-4.1.1/target/riscv/cpu_helper.c:543
commands
  silent
  if env->priv == 0 && env->pc == 0x800102 && $ecall_runtime_seen == 0
    set $ecall_runtime_seen = 1
    printf "\n[HOST] runtime ECALL exception before delegation\n"
    printf "exception_index = 0x%x\n", cs->exception_index
    printf "priv = %lu, pc = 0x%lx, stvec = 0x%lx, medeleg = 0x%lx\n", env->priv, env->pc, env->stvec, env->medeleg
    bt 8
  end
  continue
end

break /home/fall/opt/src/qemu-4.1.1/target/riscv/insn_trans/trans_privileged.inc.c:49
commands
  silent
  if ctx->base.pc_next >= 0xffffffffc0200000 && $ecall_runtime_seen == 1 && $sret_translation_seen == 0
    set $sret_translation_seen = 1
    printf "\n[HOST] TCG translated kernel SRET\n"
    printf "ctx->base.pc_next = 0x%lx\n", ctx->base.pc_next
    bt 6
  end
  continue
end

break helper_sret
commands
  silent
  if env->sepc == 0x800106 && $sret_entry_seen == 0
    set $sret_entry_seen = 1
    printf "\n[HOST] helper_sret entry for the observed system call\n"
    printf "priv = %lu, pc = 0x%lx, sepc = 0x%lx, mstatus = 0x%lx, sscratch = 0x%lx\n", env->priv, env->pc, env->sepc, env->mstatus, env->sscratch
    bt 8
  end
  continue
end

break /home/fall/opt/src/qemu-4.1.1/target/riscv/op_helper.c:101
commands
  silent
  if retpc == 0x800106 && $sret_post_seen == 0
    set $sret_post_seen = 1
    printf "\n[HOST] helper_sret state after privilege restoration\n"
    printf "priv = %lu, return pc = 0x%lx, mstatus = 0x%lx\n", env->priv, retpc, env->mstatus
    bt 6
  end
  continue
end

run
set logging enabled off
quit
