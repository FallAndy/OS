set pagination off
set confirm off
set architecture riscv:rv64
set logging file /home/fall/oslab/OS/report/lab5_gdb/guest_gdb.log
set logging overwrite on
set logging enabled on

file /home/fall/oslab/OS/code/bin/kernel
add-symbol-file /home/fall/oslab/OS/code/obj/__user_exit.out
target remote localhost:1234

break *0x800102
continue
printf "\n[GUEST] stopped before user ECALL\n"
info registers pc sp a0 a1 a2 a3 a4 a5
info registers sstatus sepc scause sscratch
x/8i $pc-12

si
printf "\n[GUEST] state immediately after executing ECALL\n"
info registers pc sp
info registers sstatus sepc scause sscratch
x/6i $pc

break *0xffffffffc0200c14
continue
printf "\n[GUEST] entered exception_handler\n"
info registers pc a0 sp
info registers sstatus sepc scause sscratch
p/x tf->cause
p/x tf->epc
p/x tf->gpr.a0
p/x tf->gpr.a1

break *0xffffffffc0205a0e
continue
printf "\n[GUEST] entered kernel syscall dispatcher\n"
info registers pc a0 a1 a2 a3 a4 a5 sp
info registers sstatus sepc scause sscratch
p/x current->tf->epc
p/x current->tf->gpr.a0
p/x current->tf->gpr.a1

break *0xffffffffc0200e38
continue
printf "\n[GUEST] stopped immediately before SRET\n"
info registers pc sp a0 a1 a2 a3 a4 a5
info registers sstatus sepc scause sscratch
x/4i $pc-8

si
printf "\n[GUEST] state immediately after SRET\n"
info registers pc sp a0 a1 a2 a3 a4 a5
info registers sstatus sepc scause sscratch
x/6i $pc

set logging enabled off
detach
quit
