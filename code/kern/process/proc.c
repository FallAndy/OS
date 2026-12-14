#include <proc.h>
#include <kmalloc.h>
#include <string.h>
#include <sync.h>
#include <pmm.h>
#include <error.h>
#include <sched.h>
#include <elf.h>
#include <vmm.h>
#include <trap.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>

/* ------------- process/thread mechanism design&implementation -------------
(an simplified Linux process/thread mechanism )
introduction:
  ucore implements a simple process/thread mechanism. process contains the independent memory sapce, at least one threads
for execution, the kernel data(for management), processor state (for context switch), files(in lab6), etc. ucore needs to
manage all these details efficiently. In ucore, a thread is just a special kind of process(share process's memory).
------------------------------
process state       :     meaning               -- reason
    PROC_UNINIT     :   uninitialized           -- alloc_proc
    PROC_SLEEPING   :   sleeping                -- try_free_pages, do_wait, do_sleep
    PROC_RUNNABLE   :   runnable(maybe running) -- proc_init, wakeup_proc,
    PROC_ZOMBIE     :   almost dead             -- do_exit

-----------------------------
process state changing:

  alloc_proc                                 RUNNING
      +                                   +--<----<--+
      +                                   + proc_run +
      V                                   +-->---->--+
PROC_UNINIT -- proc_init/wakeup_proc --> PROC_RUNNABLE -- try_free_pages/do_wait/do_sleep --> PROC_SLEEPING --
                                           A      +                                                           +
                                           |      +--- do_exit --> PROC_ZOMBIE                                +
                                           +                                                                  +
                                           -----------------------wakeup_proc----------------------------------
-----------------------------
process relations
parent:           proc->parent  (proc is children)
children:         proc->cptr    (proc is parent)
older sibling:    proc->optr    (proc is younger sibling)
younger sibling:  proc->yptr    (proc is older sibling)
-----------------------------
related syscall for process:
SYS_exit        : process exit,                           -->do_exit
SYS_fork        : create child process, dup mm            -->do_fork-->wakeup_proc
SYS_wait        : wait process                            -->do_wait
SYS_exec        : after fork, process execute a program   -->load a program and refresh the mm
SYS_clone       : create child thread                     -->do_fork-->wakeup_proc
SYS_yield       : process flag itself need resecheduling, -- proc->need_sched=1, then scheduler will rescheule this process
SYS_sleep       : process sleep                           -->do_sleep
SYS_kill        : kill process                            -->do_kill-->proc->flags |= PF_EXITING
                                                                 -->wakeup_proc-->do_wait-->do_exit
SYS_getpid      : get the process's pid

*/

// the process set's list
list_entry_t proc_list;

#define HASH_SHIFT 10
#define HASH_LIST_SIZE (1 << HASH_SHIFT)
#define pid_hashfn(x) (hash32(x, HASH_SHIFT))

// has list for process set based on pid
static list_entry_t hash_list[HASH_LIST_SIZE];

// idle proc
struct proc_struct *idleproc = NULL;
// init proc
struct proc_struct *initproc = NULL;
// current proc
struct proc_struct *current = NULL;

static int nr_process = 0;

void kernel_thread_entry(void);
void forkrets(struct trapframe *tf);
void switch_to(struct context *from, struct context *to);

static int user_main(void *arg);
static int kernel_execve(const char *name, unsigned char *binary, size_t size);
static int load_icode(unsigned char *binary, size_t size);

// set_proc_name - set the name of proc
char *
set_proc_name(struct proc_struct *proc, const char *name)
{
    memset(proc->name, 0, sizeof(proc->name));
    return memcpy(proc->name, name, PROC_NAME_LEN);
}

// get_proc_name - get the name of proc
char *
get_proc_name(struct proc_struct *proc)
{
    static char name[PROC_NAME_LEN + 1];
    memset(name, 0, sizeof(name));
    return memcpy(name, proc->name, PROC_NAME_LEN);
}

// Lab 5 framework: maintain parent/child and sibling relations.
static void
set_links(struct proc_struct *proc)
{
    list_add(&proc_list, &(proc->list_link));
    proc->yptr = NULL;
    if ((proc->optr = proc->parent->cptr) != NULL) {
        proc->optr->yptr = proc;
    }
    proc->parent->cptr = proc;
    nr_process++;
}

static void
remove_links(struct proc_struct *proc)
{
    list_del(&(proc->list_link));
    if (proc->optr != NULL) {
        proc->optr->yptr = proc->yptr;
    }
    if (proc->yptr != NULL) {
        proc->yptr->optr = proc->optr;
    }
    else {
        proc->parent->cptr = proc->optr;
    }
    nr_process--;
}

// get_pid - alloc a unique pid for process
static int
get_pid(void)
{
    static_assert(MAX_PID > MAX_PROCESS);
    struct proc_struct *proc;
    list_entry_t *list = &proc_list, *le;
    static int next_safe = MAX_PID, last_pid = MAX_PID;
    if (++last_pid >= MAX_PID)
    {
        last_pid = 1;
        goto inside;
    }
    if (last_pid >= next_safe)
    {
    inside:
        next_safe = MAX_PID;
    repeat:
        le = list;
        while ((le = list_next(le)) != list)
        {
            proc = le2proc(le, list_link);
            if (proc->pid == last_pid)
            {
                if (++last_pid >= next_safe)
                {
                    if (last_pid >= MAX_PID)
                    {
                        last_pid = 1;
                    }
                    next_safe = MAX_PID;
                    goto repeat;
                }
            }
            else if (proc->pid > last_pid && next_safe > proc->pid)
            {
                next_safe = proc->pid;
            }
        }
    }
    return last_pid;
}


// forkret -- the first kernel entry point of a new thread/process
// NOTE: the addr of forkret is setted in copy_thread function
//       after switch_to, the current proc will execute here.
static void
forkret(void)
{
    forkrets(current->tf);
}

// hash_proc - add proc into proc hash_list
static void
hash_proc(struct proc_struct *proc)
{
    list_add(hash_list + pid_hashfn(proc->pid), &(proc->hash_link));
}

static void
unhash_proc(struct proc_struct *proc)
{
    list_del(&(proc->hash_link));
}

// find_proc - find proc frome proc hash_list according to pid
struct proc_struct *
find_proc(int pid)
{
    if (0 < pid && pid < MAX_PID)
    {
        list_entry_t *list = hash_list + pid_hashfn(pid), *le = list;
        while ((le = list_next(le)) != list)
        {
            struct proc_struct *proc = le2proc(le, hash_link);
            if (proc->pid == pid)
            {
                return proc;
            }
        }
    }
    return NULL;
}


// setup_kstack - alloc pages with size KSTACKPAGE as process kernel stack
static int
setup_kstack(struct proc_struct *proc)
{
    struct Page *page = alloc_pages(KSTACKPAGE);
    if (page != NULL)
    {
        proc->kstack = (uintptr_t)page2kva(page);
        return 0;
    }
    return -E_NO_MEM;
}

// put_kstack - free the memory space of process kernel stack
static void
put_kstack(struct proc_struct *proc)
{
    free_pages(kva2page((void *)(proc->kstack)), KSTACKPAGE);
}

static int
setup_pgdir(struct mm_struct *mm)
{
    struct Page *page;
    if ((page = alloc_page()) == NULL) {
        return -E_NO_MEM;
    }
    pde_t *pgdir = page2kva(page);
    memcpy(pgdir, boot_pgdir_va, PGSIZE);
    mm->pgdir = pgdir;
    return 0;
}

static void
put_pgdir(struct mm_struct *mm)
{
    free_page(kva2page(mm->pgdir));
}


// do_exit - called by sys_exit
//   1. call exit_mmap & put_pgdir & mm_destroy to free the almost all memory space of process
//   2. set process' state as PROC_ZOMBIE, then call wakeup_proc(parent) to ask parent reclaim itself.
//   3. call scheduler to switch to other process
// lab5 function4 2413995: release user resources and become a zombie.
int
do_exit(int error_code)
{
    if (current == idleproc || current == initproc) {
        panic("idleproc or initproc cannot exit.\n");
    }

    struct mm_struct *mm = current->mm;
    if (mm != NULL) {
        /* The current address space cannot be freed while satp still points
         * at it. Switch to the permanent kernel page table first. */
        current->mm = NULL;
        current->pgdir = boot_pgdir_pa;
        write_csr(satp, ((uintptr_t)SATP_MODE_SV39 << 60) |
                        (boot_pgdir_pa >> RISCV_PGSHIFT));
        flush_tlb();

        if (mm_count_dec(mm) == 0) {
            exit_mmap(mm);
            put_pgdir(mm);
            mm_destroy(mm);
        }
    }

    bool intr_flag;
    local_intr_save(intr_flag);
    {
        current->state = PROC_ZOMBIE;
        current->exit_code = error_code;

        struct proc_struct *parent = current->parent;
        if (parent != NULL && parent->state == PROC_SLEEPING &&
            parent->wait_state == WT_CHILD) {
            wakeup_proc(parent);
        }

        /* Keep this PCB and kernel stack until wait(), but reparent every
         * child to initproc so no process-tree branch becomes unreachable. */
        while (current->cptr != NULL) {
            struct proc_struct *child = current->cptr;
            current->cptr = child->optr;

            child->yptr = NULL;
            child->optr = initproc->cptr;
            if (initproc->cptr != NULL) {
                initproc->cptr->yptr = child;
            }
            child->parent = initproc;
            initproc->cptr = child;

            if (child->state == PROC_ZOMBIE &&
                initproc->state == PROC_SLEEPING &&
                initproc->wait_state == WT_CHILD) {
                wakeup_proc(initproc);
            }
        }
    }
    local_intr_restore(intr_flag);

    schedule();
    panic("zombie process resumed after do_exit.\n");
}

int
do_yield(void)
{
    // lab5 function4 2413995: request rescheduling at the trap return path.
    current->need_resched = 1;
    return 0;
}

int
do_kill(int pid)
{
    // lab5 function4 2413995: request termination without freeing remotely.
    bool intr_flag;
    int ret = -E_INVAL;

    local_intr_save(intr_flag);
    {
        struct proc_struct *proc = find_proc(pid);
        if (proc != NULL && proc != idleproc && proc != initproc) {
            if (proc->state == PROC_ZOMBIE ||
                (proc->flags & PF_EXITING)) {
                ret = -E_KILLED;
            }
            else {
                proc->flags |= PF_EXITING;
                if (proc->state == PROC_SLEEPING &&
                    (proc->wait_state & WT_INTERRUPTED)) {
                    wakeup_proc(proc);
                }
                ret = 0;
            }
        }
    }
    local_intr_restore(intr_flag);
    return ret;
}

#define __KERNEL_EXECVE(name, binary, size) ({           \
    cprintf("kernel_execve: pid = %d, name = \"%s\".\n", \
            current->pid, name);                         \
    kernel_execve(name, binary, (size_t)(size));         \
})

#define KERNEL_EXECVE(x) ({                                    \
    extern unsigned char _binary_obj___user_##x##_out_start[], \
        _binary_obj___user_##x##_out_size[];                   \
    __KERNEL_EXECVE(#x, _binary_obj___user_##x##_out_start,    \
                    _binary_obj___user_##x##_out_size);        \
})

#define __KERNEL_EXECVE2(x, xstart, xsize) ({   \
    extern unsigned char xstart[], xsize[];     \
    __KERNEL_EXECVE(#x, xstart, (size_t)xsize); \
})

#define KERNEL_EXECVE2(x, xstart, xsize) \
    __KERNEL_EXECVE2(x, xstart, xsize)

// init_main - the second kernel thread used to create user_main kernel threads
static int
init_main(void *arg)
{
    // lab5 function2 2413995: create and execute the first user process.
    (void)arg;
    size_t nr_free_pages_store = nr_free_pages();
    size_t kernel_mem_store = kallocated();
    int pid = kernel_thread(user_main, NULL, 0);
    if (pid <= 0) {
        panic("create user_main failed.\n");
    }

    while (do_wait(0, NULL) == 0) {
        /* Reap all children created by init_main. */
    }
    cprintf("all user-mode processes have quit.\n");

    assert(initproc->cptr == NULL);
    assert(nr_process == 2);
    assert(list_next(&proc_list) == &(initproc->list_link));
    assert(list_prev(&proc_list) == &(initproc->list_link));
    assert(nr_free_pages_store == nr_free_pages());
    assert(kernel_mem_store == kallocated());
    cprintf("init check memory pass.\n");
    return 0;
}

static int
user_main(void *arg)
{
    (void)arg;
#ifdef TEST
    return KERNEL_EXECVE2(TEST, TESTSTART, TESTSIZE);
#else
    return KERNEL_EXECVE(exit);
#endif
}

static int
kernel_execve(const char *name, unsigned char *binary, size_t size)
{
    int ret = do_execve(name, strlen(name), binary, size);
    if (ret != 0) {
        return ret;
    }

    /* A kernel thread has no pending user trap return. Reuse the trapframe at
     * the top of its kernel stack and enter the common return path directly. */
    asm volatile(
        "mv sp, %0\n"
        "j __trapret\n"
        :
        : "r"(current->tf)
        : "memory");
    __builtin_unreachable();
}

static bool
elf_file_range_valid(size_t offset, size_t length, size_t file_size)
{
    return offset <= file_size && length <= file_size - offset;
}

static int
load_icode(unsigned char *binary, size_t size)
{
    int ret = -E_INVAL_ELF;
    if (binary == NULL || size < sizeof(struct elfhdr)) {
        return ret;
    }

    struct elfhdr *elf = (struct elfhdr *)binary;
    if (elf->e_magic != ELF_MAGIC || elf->e_type != ELF_ET_EXEC ||
        elf->e_machine != ELF_EM_RISCV || elf->e_version != ELF_EV_CURRENT ||
        elf->e_ehsize != sizeof(struct elfhdr) ||
        elf->e_phentsize != sizeof(struct proghdr) || elf->e_phnum == 0 ||
        !elf_file_range_valid((size_t)elf->e_phoff,
                              (size_t)elf->e_phnum * sizeof(struct proghdr),
                              size)) {
        return ret;
    }

    bool entry_valid = 0;
    for (size_t i = 0; i < elf->e_phnum; i++) {
        struct proghdr *ph = (struct proghdr *)(
            binary + elf->e_phoff + i * sizeof(struct proghdr));
        if (ph->p_type != ELF_PT_LOAD) {
            continue;
        }
        if (ph->p_filesz > ph->p_memsz || ph->p_memsz == 0 ||
            !elf_file_range_valid((size_t)ph->p_offset,
                                  (size_t)ph->p_filesz, size) ||
            ph->p_va + ph->p_memsz < ph->p_va ||
            PGOFF(ph->p_va) != PGOFF(ph->p_offset) ||
            ((ph->p_flags & ELF_PF_W) && !(ph->p_flags & ELF_PF_R)) ||
            !(ph->p_flags & (ELF_PF_R | ELF_PF_W | ELF_PF_X))) {
            return ret;
        }
        uintptr_t map_start = ROUNDDOWN(ph->p_va, PGSIZE);
        uintptr_t map_end = ROUNDUP(ph->p_va + ph->p_memsz, PGSIZE);
        if (!USER_ACCESS(map_start, map_end)) {
            return ret;
        }
        if ((ph->p_flags & ELF_PF_X) && elf->e_entry >= ph->p_va &&
            elf->e_entry < ph->p_va + ph->p_memsz) {
            entry_valid = 1;
        }
    }
    if (!entry_valid || elf->e_entry + 1 < elf->e_entry ||
        !USER_ACCESS(elf->e_entry, elf->e_entry + 1)) {
        return ret;
    }

    struct mm_struct *mm = mm_create();
    if (mm == NULL) {
        return -E_NO_MEM;
    }
    if ((ret = setup_pgdir(mm)) != 0) {
        mm_destroy(mm);
        return ret;
    }

    for (size_t i = 0; i < elf->e_phnum; i++) {
        struct proghdr *ph = (struct proghdr *)(
            binary + elf->e_phoff + i * sizeof(struct proghdr));
        if (ph->p_type != ELF_PT_LOAD) {
            continue;
        }

        uint32_t vm_flags = 0, perm = PTE_U;
        if (ph->p_flags & ELF_PF_R) {
            vm_flags |= VM_READ;
            perm |= PTE_R;
        }
        if (ph->p_flags & ELF_PF_W) {
            vm_flags |= VM_WRITE;
            perm |= PTE_W;
        }
        if (ph->p_flags & ELF_PF_X) {
            vm_flags |= VM_EXEC;
            perm |= PTE_X;
        }

        if ((ret = mm_map(mm, ph->p_va, ph->p_memsz, vm_flags, NULL)) != 0) {
            goto bad_cleanup;
        }

        uintptr_t map_start = ROUNDDOWN(ph->p_va, PGSIZE);
        uintptr_t map_end = ROUNDUP(ph->p_va + ph->p_memsz, PGSIZE);
        uintptr_t file_end = ph->p_va + ph->p_filesz;
        for (uintptr_t la = map_start; la < map_end; la += PGSIZE) {
            struct Page *page = pgdir_alloc_page(mm->pgdir, la, perm);
            if (page == NULL) {
                ret = -E_NO_MEM;
                goto bad_cleanup;
            }
            unsigned char *kva = page2kva(page);
            memset(kva, 0, PGSIZE);

            uintptr_t copy_start = (la > ph->p_va) ? la : ph->p_va;
            uintptr_t page_end = la + PGSIZE;
            uintptr_t copy_end = (page_end < file_end) ? page_end : file_end;
            if (copy_start < copy_end) {
                memcpy(kva + copy_start - la,
                       binary + ph->p_offset + copy_start - ph->p_va,
                       copy_end - copy_start);
            }
        }
    }

    uintptr_t stack_bottom = USTACKTOP - USTACKSIZE;
    if ((ret = mm_map(mm, stack_bottom, USTACKSIZE,
                      VM_READ | VM_WRITE | VM_STACK, NULL)) != 0) {
        goto bad_cleanup;
    }
    for (size_t i = 1; i <= 4; i++) {
        if (pgdir_alloc_page(mm->pgdir, USTACKTOP - i * PGSIZE,
                             PTE_U | PTE_R | PTE_W) == NULL) {
            ret = -E_NO_MEM;
            goto bad_cleanup;
        }
    }

    assert(current->tf != NULL);
    memset(current->tf, 0, sizeof(struct trapframe));
    current->tf->gpr.sp = USTACKTOP;
    current->tf->epc = elf->e_entry;
    current->tf->status =
        (read_csr(sstatus) & ~(SSTATUS_SPP | SSTATUS_SIE)) | SSTATUS_SPIE;

    mm_count_inc(mm);
    current->mm = mm;
    current->pgdir = PADDR(mm->pgdir);
    uintptr_t satp = ((uintptr_t)SATP_MODE_SV39 << 60) |
                     (current->pgdir >> RISCV_PGSHIFT);
    write_csr(satp, satp);
    flush_tlb();
    return 0;

bad_cleanup:
    exit_mmap(mm);
    put_pgdir(mm);
    mm_destroy(mm);
    return ret;
}

int
do_execve(const char *name, size_t len, unsigned char *binary, size_t size)
{
    if (name == NULL || binary == NULL || len == 0 || len > PROC_NAME_LEN ||
        size < sizeof(struct elfhdr) ||
        (uintptr_t)name + len < (uintptr_t)name ||
        (uintptr_t)binary + size < (uintptr_t)binary) {
        return -E_INVAL;
    }

    struct mm_struct *old_mm = current->mm;
    char local_name[PROC_NAME_LEN + 1];
    if (!copy_from_user(old_mm, local_name, name, len, 0) ||
        !user_mem_check(old_mm, (uintptr_t)binary, size, 0)) {
        return -E_INVAL;
    }
    local_name[len] = '\0';

    int ret = load_icode(binary, size);
    if (ret != 0) {
        return ret;
    }

    if (old_mm != NULL && mm_count_dec(old_mm) == 0) {
        exit_mmap(old_mm);
        put_pgdir(old_mm);
        mm_destroy(old_mm);
    }
    set_proc_name(current, local_name);
    return 0;
}

int
do_wait(int pid, int *code_store)
{
    if (code_store != NULL &&
        !user_mem_check(current->mm, (uintptr_t)code_store,
                        sizeof(int), 1)) {
        return -E_INVAL;
    }

    struct proc_struct *proc;
    bool has_child;
repeat:
    has_child = 0;
    if (pid != 0) {
        proc = find_proc(pid);
        if (proc != NULL && proc->parent == current) {
            has_child = 1;
            if (proc->state == PROC_ZOMBIE) {
                goto found;
            }
        }
    }
    else {
        proc = current->cptr;
        while (proc != NULL) {
            has_child = 1;
            if (proc->state == PROC_ZOMBIE) {
                goto found;
            }
            proc = proc->optr;
        }
    }

    if (has_child) {
        current->state = PROC_SLEEPING;
        current->wait_state = WT_CHILD;
        schedule();
        current->wait_state = 0;
        if (current->flags & PF_EXITING) {
            return -E_KILLED;
        }
        goto repeat;
    }
    return -E_BAD_PROC;

found:
    if (proc == idleproc || proc == initproc) {
        panic("do_wait attempted to reap a kernel root process.\n");
    }
    if (code_store != NULL) {
        int exit_code = proc->exit_code;
        if (!copy_to_user(current->mm, code_store, &exit_code,
                          sizeof(exit_code))) {
            return -E_INVAL;
        }
    }

    bool intr_flag;
    local_intr_save(intr_flag);
    {
        unhash_proc(proc);
        remove_links(proc);
    }
    local_intr_restore(intr_flag);
    put_kstack(proc);
    kfree(proc);
    return 0;
}

// lab6 function1-1 2413995 update alloc_proc
// LAB4 function2 2413995
// lab5 function2 2413995: update alloc_proc for Lab 5 lifecycle fields.
static struct proc_struct *
alloc_proc(void)
{
    struct proc_struct *proc = kmalloc(sizeof(struct proc_struct));
    if (proc != NULL)
    {
        memset(proc, 0, sizeof(struct proc_struct));
        proc->state = PROC_UNINIT;
        proc->pid = -1;
        proc->runs = 0;
        proc->kstack = 0;
        proc->need_resched = 0;
        proc->parent = NULL;
        proc->mm = NULL;
        proc->tf = NULL;
        proc->pgdir = boot_pgdir_pa;
        proc->flags = 0;
        proc->exit_code = 0;
        proc->wait_state = 0;
        proc->cptr = proc->yptr = proc->optr = NULL;
        list_init(&(proc->list_link));
        list_init(&(proc->hash_link));
        proc->rq = NULL;
        list_init(&(proc->run_link));
        proc->time_slice = 0;
        skew_heap_init(&(proc->lab6_run_pool));
        proc->lab6_stride = 0;
        proc->lab6_priority = 0;
    }
    return proc;
}

// Framework support for the Lab 6 priority system call. The scheduling
// exercises decide how this value affects process selection.
void
lab6_set_priority(uint32_t priority)
{
    cprintf("set priority to %d\n", priority);
    current->lab6_priority = (priority == 0) ? 1 : priority;
}

static int
copy_mm(uint32_t clone_flags, struct proc_struct *proc)
{
    // lab5 function3 2413995: duplicate or share a user address space.
    struct mm_struct *old_mm = current->mm;
    if (old_mm == NULL) {
        proc->mm = NULL;
        proc->pgdir = boot_pgdir_pa;
        return 0;
    }

    if (clone_flags & CLONE_VM) {
        mm_count_inc(old_mm);
        proc->mm = old_mm;
        proc->pgdir = current->pgdir;
        return 0;
    }

    struct mm_struct *mm = mm_create();
    if (mm == NULL) {
        return -E_NO_MEM;
    }

    int ret = setup_pgdir(mm);
    if (ret != 0) {
        mm_destroy(mm);
        return ret;
    }

    lock_mm(old_mm);
    ret = dup_mmap(mm, old_mm);
    unlock_mm(old_mm);
    if (ret != 0) {
        exit_mmap(mm);
        put_pgdir(mm);
        mm_destroy(mm);
        return ret;
    }

    mm_count_inc(mm);
    proc->mm = mm;
    proc->pgdir = PADDR(mm->pgdir);
    return 0;
}

static void
copy_thread(struct proc_struct *proc, uintptr_t esp, struct trapframe *tf)
{
    proc->tf = (struct trapframe *)(proc->kstack + KSTACKSIZE) - 1;
    memcpy(proc->tf, tf, sizeof(struct trapframe));
    proc->tf->gpr.a0 = 0;
    proc->tf->gpr.sp = (esp == 0) ? (uintptr_t)proc->tf : esp;

    proc->context.ra = (uintptr_t)forkret;
    proc->context.sp = (uintptr_t)proc->tf;
}

int
do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf)
{
    // lab5 function3 2413995: complete user-process fork semantics.
    int ret = -E_NO_FREE_PROC;
    struct proc_struct *proc;

    if (nr_process >= MAX_PROCESS)
    {
        return ret;
    }
    ret = -E_NO_MEM;
    if ((proc = alloc_proc()) == NULL)
    {
        return ret;
    }
    proc->parent = current;

    if ((ret = setup_kstack(proc)) != 0)
    {
        goto bad_fork_cleanup_proc;
    }
    if ((ret = copy_mm(clone_flags, proc)) != 0)
    {
        goto bad_fork_cleanup_kstack;
    }
    copy_thread(proc, stack, tf);

    bool intr_flag;
    local_intr_save(intr_flag);
    {
        proc->pid = get_pid();
        hash_proc(proc);
        set_links(proc);
        wakeup_proc(proc);
    }
    local_intr_restore(intr_flag);

    return proc->pid;

bad_fork_cleanup_kstack:
    put_kstack(proc);
bad_fork_cleanup_proc:
    kfree(proc);
    return ret;
}

int
kernel_thread(int (*fn)(void *), void *arg, uint32_t clone_flags)
{
    // lab5 function2 2413995: update the initial trapframe for Lab 5.
    struct trapframe tf;
    memset(&tf, 0, sizeof(struct trapframe));
    tf.gpr.s0 = (uintptr_t)fn;
    tf.gpr.s1 = (uintptr_t)arg;
    tf.status = (read_csr(sstatus) | SSTATUS_SPP | SSTATUS_SPIE) & ~SSTATUS_SIE;
    tf.epc = (uintptr_t)kernel_thread_entry;
    return do_fork(clone_flags | CLONE_VM, 0, &tf);
}

void
proc_init(void)
{
    list_init(&proc_list);
    for (int i = 0; i < HASH_LIST_SIZE; i++)
    {
        list_init(hash_list + i);
    }

    if ((idleproc = alloc_proc()) == NULL)
    {
        panic("cannot alloc idleproc.\n");
    }
    idleproc->pid = 0;
    idleproc->state = PROC_RUNNABLE;
    idleproc->kstack = (uintptr_t)bootstack;
    idleproc->need_resched = 1;
    set_proc_name(idleproc, "idle");
    nr_process = 1;
    current = idleproc;

    int pid = kernel_thread(init_main, NULL, 0);
    if (pid <= 0)
    {
        panic("create init_main failed.\n");
    }
    initproc = find_proc(pid);
    assert(initproc != NULL && initproc->pid == 1);
    set_proc_name(initproc, "init");

    assert(idleproc != NULL && idleproc->pid == 0);
    assert(current == idleproc && nr_process == 2);
}


//LAB4 function3 2413995
void
proc_run(struct proc_struct *proc)
{
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        if (proc != current)
        {
            struct proc_struct *prev = current;
            current = proc;

            uintptr_t satp = ((uintptr_t)SATP_MODE_SV39 << 60) |
                             (proc->pgdir >> RISCV_PGSHIFT);
            write_csr(satp, satp);
            flush_tlb();

            switch_to(&(prev->context), &(proc->context));
        }
    }
    local_intr_restore(intr_flag);
}

void
cpu_idle(void)
{
    while (1)
    {
        if (current->need_resched)
        {
            schedule();
        }
    }
}
