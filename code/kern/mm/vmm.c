#include <vmm.h>
#include <sync.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <error.h>
#include <pmm.h>
#include <riscv.h>
#include <kmalloc.h>

/*
  vmm design include two parts: mm_struct (mm) & vma_struct (vma)
  mm is the memory manager for the set of continuous virtual memory
  area which have the same PDT. vma is a continuous virtual memory area.
  There a linear link list for vma & a redblack link list for vma in mm.
---------------
  mm related functions:
   golbal functions
     struct mm_struct * mm_create(void)
     void mm_destroy(struct mm_struct *mm)
     int do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr)
--------------
  vma related functions:
   global functions
     struct vma_struct * vma_create (uintptr_t vm_start, uintptr_t vm_end,...)
     void insert_vma_struct(struct mm_struct *mm, struct vma_struct *vma)
     struct vma_struct * find_vma(struct mm_struct *mm, uintptr_t addr)
   local functions
     inline void check_vma_overlap(struct vma_struct *prev, struct vma_struct *next)
---------------
   check correctness functions
     void check_vmm(void);
     void check_vma_struct(void);
     void check_pgfault(void);
*/

// szx func : print_vma and print_mm
void print_vma(char *name, struct vma_struct *vma)
{
    cprintf("-- %s print_vma --\n", name);
    cprintf("   mm_struct: %p\n", vma->vm_mm);
    cprintf("   vm_start,vm_end: %x,%x\n", vma->vm_start, vma->vm_end);
    cprintf("   vm_flags: %x\n", vma->vm_flags);
    cprintf("   list_entry_t: %p\n", &vma->list_link);
}

void print_mm(char *name, struct mm_struct *mm)
{
    cprintf("-- %s print_mm --\n", name);
    cprintf("   mmap_list: %p\n", &mm->mmap_list);
    cprintf("   map_count: %d\n", mm->map_count);
    list_entry_t *list = &mm->mmap_list;
    for (int i = 0; i < mm->map_count; i++)
    {
        list = list_next(list);
        print_vma(name, le2vma(list, list_link));
    }
}

static void check_vmm(void);
static void check_vma_struct(void);
static void check_pgfault(void);
#ifdef COW_TEST
static void check_cow(void);
static bool cow_test_force_alloc_failure;
#endif

// mm_create -  alloc a mm_struct & initialize it.
struct mm_struct *
mm_create(void)
{
    struct mm_struct *mm = kmalloc(sizeof(struct mm_struct));

    if (mm != NULL)
    {
        list_init(&(mm->mmap_list));
        mm->mmap_cache = NULL;
        mm->pgdir = NULL;
        mm->map_count = 0;
        mm->sm_priv = NULL;
        set_mm_count(mm, 0);
        lock_init(&(mm->mm_lock));
    }
    return mm;
}

// vma_create - alloc a vma_struct & initialize it. (addr range: vm_start~vm_end)
struct vma_struct *
vma_create(uintptr_t vm_start, uintptr_t vm_end, uint32_t vm_flags)
{
    struct vma_struct *vma = kmalloc(sizeof(struct vma_struct));

    if (vma != NULL)
    {
        vma->vm_start = vm_start;
        vma->vm_end = vm_end;
        vma->vm_flags = vm_flags;
    }
    return vma;
}

// find_vma - find a vma  (vma->vm_start <= addr <= vma_vm_end)
struct vma_struct *
find_vma(struct mm_struct *mm, uintptr_t addr)
{
    struct vma_struct *vma = NULL;
    if (mm != NULL)
    {
        vma = mm->mmap_cache;
        if (!(vma != NULL && vma->vm_start <= addr && vma->vm_end > addr))
        {
            bool found = 0;
            list_entry_t *list = &(mm->mmap_list), *le = list;
            while ((le = list_next(le)) != list)
            {
                vma = le2vma(le, list_link);
                if (vma->vm_start <= addr && addr < vma->vm_end)
                {
                    found = 1;
                    break;
                }
            }
            if (!found)
            {
                vma = NULL;
            }
        }
        if (vma != NULL)
        {
            mm->mmap_cache = vma;
        }
    }
    return vma;
}

// check_vma_overlap - check if vma1 overlaps vma2 ?
static inline void
check_vma_overlap(struct vma_struct *prev, struct vma_struct *next)
{
    assert(prev->vm_start < prev->vm_end);
    assert(prev->vm_end <= next->vm_start);
    assert(next->vm_start < next->vm_end);
}

// insert_vma_struct -insert vma in mm's list link
void insert_vma_struct(struct mm_struct *mm, struct vma_struct *vma)
{
    assert(vma->vm_start < vma->vm_end);
    list_entry_t *list = &(mm->mmap_list);
    list_entry_t *le_prev = list, *le_next;

    list_entry_t *le = list;
    while ((le = list_next(le)) != list)
    {
        struct vma_struct *mmap_prev = le2vma(le, list_link);
        if (mmap_prev->vm_start > vma->vm_start)
        {
            break;
        }
        le_prev = le;
    }

    le_next = list_next(le_prev);

    /* check overlap */
    if (le_prev != list)
    {
        check_vma_overlap(le2vma(le_prev, list_link), vma);
    }
    if (le_next != list)
    {
        check_vma_overlap(vma, le2vma(le_next, list_link));
    }

    vma->vm_mm = mm;
    list_add_after(le_prev, &(vma->list_link));

    mm->map_count++;
}

// mm_destroy - free mm and mm internal fields
void mm_destroy(struct mm_struct *mm)
{
    assert(mm_count(mm) == 0);

    list_entry_t *list = &(mm->mmap_list), *le;
    while ((le = list_next(list)) != list)
    {
        list_del(le);
        kfree(le2vma(le, list_link)); // kfree vma
    }
    kfree(mm); // kfree mm
    mm = NULL;
}

int
mm_map(struct mm_struct *mm, uintptr_t addr, size_t len, uint32_t vm_flags,
       struct vma_struct **vma_store)
{
    uintptr_t start = ROUNDDOWN(addr, PGSIZE), end = ROUNDUP(addr + len, PGSIZE);
    if (!USER_ACCESS(start, end)) {
        return -E_INVAL;
    }

    assert(mm != NULL);
    int ret = -E_INVAL;
    struct vma_struct *vma;
    if ((vma = find_vma(mm, start)) != NULL && end > vma->vm_start) {
        goto out;
    }
    ret = -E_NO_MEM;
    if ((vma = vma_create(start, end, vm_flags)) == NULL) {
        goto out;
    }
    insert_vma_struct(mm, vma);
    if (vma_store != NULL) {
        *vma_store = vma;
    }
    ret = 0;
out:
    return ret;
}

/* lab5 COW challenge 2413995: make one COW-protected user page writable.
 * This helper is shared by user Store Page Fault handling and copy_to_user(),
 * because a supervisor write through a user virtual address must obey the
 * same COW isolation rule. */
static int
cow_resolve_page(struct mm_struct *mm, uintptr_t addr)
{
#ifndef COW_CHALLENGE
    (void)mm;
    (void)addr;
    return -E_INVAL;
#else
    if (mm == NULL) {
        return -E_INVAL;
    }

    struct vma_struct *vma = find_vma(mm, addr);
    if (vma == NULL || addr < vma->vm_start ||
        !(vma->vm_flags & VM_WRITE)) {
        return -E_INVAL;
    }

    uintptr_t la = ROUNDDOWN(addr, PGSIZE);
    pte_t *ptep = get_pte(mm->pgdir, la, 0);
    if (ptep == NULL || !(*ptep & PTE_V) || (*ptep & PTE_W) ||
        !(*ptep & PTE_COW)) {
        return -E_INVAL;
    }

    struct Page *old_page = pte2page(*ptep);
    bool intr_flag;
    local_intr_save(intr_flag);

    int refs = page_ref(old_page);
    if (refs <= 0) {
        local_intr_restore(intr_flag);
        return -E_INVAL;
    }

    if (refs == 1) {
        /* The last owner no longer needs a copy.  Keep the PPN, restore the
         * original write permission, and invalidate the stale TLB entry. */
        *ptep = (*ptep & ~PTE_COW) | PTE_W | PTE_A | PTE_D;
        tlb_invalidate(mm->pgdir, la);
        local_intr_restore(intr_flag);
        return 0;
    }

    struct Page *new_page = NULL;
#ifdef COW_TEST
    if (!cow_test_force_alloc_failure)
#endif
    {
        new_page = alloc_page();
    }
    if (new_page == NULL) {
        local_intr_restore(intr_flag);
        return -E_NO_MEM;
    }

    memcpy(page2kva(new_page), page2kva(old_page), PGSIZE);
    uint32_t perm =
        (*ptep & (PTE_U | PTE_R | PTE_X)) | PTE_W;
    int ret = page_insert(mm->pgdir, new_page, la, perm);
    if (ret != 0) {
        free_page(new_page);
        local_intr_restore(intr_flag);
        return ret;
    }

    local_intr_restore(intr_flag);
    return 0;
#endif
}

int
do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr)
{
    if (error_code != CAUSE_STORE_PAGE_FAULT) {
        return -E_INVAL;
    }
    return cow_resolve_page(mm, addr);
}

// lab5 function3 2413995: duplicate VMA metadata and mapped page contents.
int
dup_mmap(struct mm_struct *to, struct mm_struct *from)
{
    assert(to != NULL && from != NULL && to != from);
    assert(to->pgdir != NULL && from->pgdir != NULL);

    list_entry_t *list = &(from->mmap_list), *le = list;
    while ((le = list_next(le)) != list) {
        struct vma_struct *src_vma = le2vma(le, list_link);
        struct vma_struct *dst_vma = vma_create(
            src_vma->vm_start, src_vma->vm_end, src_vma->vm_flags);
        if (dst_vma == NULL) {
            return -E_NO_MEM;
        }
        insert_vma_struct(to, dst_vma);

        int ret = copy_range(to->pgdir, from->pgdir,
                             src_vma->vm_start, src_vma->vm_end, 0);
        if (ret != 0) {
            return ret;
        }
    }
    return 0;
}

void
exit_mmap(struct mm_struct *mm)
{
    assert(mm != NULL && mm_count(mm) == 0);
    pde_t *pgdir = mm->pgdir;
    list_entry_t *list = &(mm->mmap_list), *le = list;
    while ((le = list_next(le)) != list) {
        struct vma_struct *vma = le2vma(le, list_link);
        unmap_range(pgdir, vma->vm_start, vma->vm_end);
    }
    while ((le = list_next(le)) != list) {
        struct vma_struct *vma = le2vma(le, list_link);
        exit_range(pgdir, vma->vm_start, vma->vm_end);
    }
}

bool
copy_from_user(struct mm_struct *mm, void *dst, const void *src, size_t len,
               bool writable)
{
    if (!user_mem_check(mm, (uintptr_t)src, len, writable)) {
        return 0;
    }
    memcpy(dst, src, len);
    return 1;
}

bool
copy_to_user(struct mm_struct *mm, void *dst, const void *src, size_t len)
{
    if (!user_mem_check(mm, (uintptr_t)dst, len, 1)) {
        return 0;
    }
#ifdef COW_CHALLENGE
    /* Kernel-assisted writes (for example waitpid's status copyout) use the
     * user virtual mapping directly.  Resolve each COW page first so these
     * writes preserve exactly the same isolation as a user-mode store. */
    uintptr_t start = ROUNDDOWN((uintptr_t)dst, PGSIZE);
    uintptr_t end = ROUNDUP((uintptr_t)dst + len, PGSIZE);
    for (uintptr_t la = start; la < end; la += PGSIZE) {
        pte_t *ptep = get_pte(mm->pgdir, la, 0);
        if (ptep == NULL || !(*ptep & PTE_V)) {
            return 0;
        }
        if (*ptep & PTE_COW) {
            if (cow_resolve_page(mm, la) != 0) {
                return 0;
            }
            ptep = get_pte(mm->pgdir, la, 0);
        }
        if (ptep == NULL || !(*ptep & PTE_W)) {
            return 0;
        }
    }
#endif
    memcpy(dst, src, len);
    return 1;
}

// vmm_init - initialize virtual memory management
//          - now just call check_vmm to check correctness of vmm
void vmm_init(void)
{
    check_vmm();
}

// check_vmm - check correctness of vmm
static void
check_vmm(void)
{
    check_vma_struct();
    // check_pgfault();
#ifdef COW_TEST
    check_cow();
#endif

    cprintf("check_vmm() succeeded.\n");
}

#ifdef COW_TEST
static int
cow_test_setup_pgdir(struct mm_struct *mm)
{
    struct Page *root = alloc_page();
    if (root == NULL) {
        return -E_NO_MEM;
    }
    mm->pgdir = page2kva(root);
    memcpy(mm->pgdir, boot_pgdir_va, PGSIZE);
    return 0;
}

static void
cow_test_destroy_mm(struct mm_struct *mm)
{
    exit_mmap(mm);
    free_page(kva2page(mm->pgdir));
    mm_destroy(mm);
}

/* The user test proves that the active TLB and trap path work.  This kernel
 * check supplies the evidence that cannot be observed from U-mode: identical
 * PFNs before the first store, exact reference counts, PTE state transitions,
 * the single-owner fast path, and allocation-failure rollback. */
static void
check_cow(void)
{
    const uintptr_t rw = 0x00400000;
    const uintptr_t ro = 0x00402000;
    const uintptr_t fail = 0x00404000;
    size_t free_before = nr_free_pages();

    struct mm_struct *parent = mm_create();
    struct mm_struct *child = mm_create();
    assert(parent != NULL && child != NULL);
    assert(cow_test_setup_pgdir(parent) == 0);
    assert(cow_test_setup_pgdir(child) == 0);

    assert(mm_map(parent, rw, PGSIZE, VM_READ | VM_WRITE, NULL) == 0);
    assert(mm_map(parent, ro, PGSIZE, VM_READ, NULL) == 0);
    assert(mm_map(parent, fail, PGSIZE, VM_READ | VM_WRITE, NULL) == 0);

    struct Page *rw_page =
        pgdir_alloc_page(parent->pgdir, rw, PTE_U | PTE_R | PTE_W);
    struct Page *ro_page =
        pgdir_alloc_page(parent->pgdir, ro, PTE_U | PTE_R);
    struct Page *fail_page =
        pgdir_alloc_page(parent->pgdir, fail, PTE_U | PTE_R | PTE_W);
    assert(rw_page != NULL && ro_page != NULL && fail_page != NULL);
    memset(page2kva(rw_page), 0x5A, PGSIZE);
    memset(page2kva(ro_page), 0x33, PGSIZE);
    memset(page2kva(fail_page), 0x7C, PGSIZE);

    assert(dup_mmap(child, parent) == 0);

    pte_t *parent_rw = get_pte(parent->pgdir, rw, 0);
    pte_t *child_rw = get_pte(child->pgdir, rw, 0);
    pte_t *parent_ro = get_pte(parent->pgdir, ro, 0);
    pte_t *child_ro = get_pte(child->pgdir, ro, 0);
    pte_t *parent_fail = get_pte(parent->pgdir, fail, 0);
    pte_t *child_fail = get_pte(child->pgdir, fail, 0);

    assert(PTE_ADDR(*parent_rw) == PTE_ADDR(*child_rw));
    assert((*parent_rw & (PTE_COW | PTE_W)) == PTE_COW);
    assert((*child_rw & (PTE_COW | PTE_W)) == PTE_COW);
    assert(page_ref(rw_page) == 2);
    cprintf("COW kernel test 1 - shared PFN/refcount: PASS "
            "(ppn=%lx ref=%d)\n", page2ppn(rw_page), page_ref(rw_page));

    assert(PTE_ADDR(*parent_ro) == PTE_ADDR(*child_ro));
    assert((*parent_ro & (PTE_COW | PTE_W)) == 0);
    assert((*child_ro & (PTE_COW | PTE_W)) == 0);
    assert(page_ref(ro_page) == 2);
    assert(do_pgfault(child, CAUSE_STORE_PAGE_FAULT, ro) == -E_INVAL);
    cprintf("COW kernel test 2 - read-only protection: PASS\n");

    assert(do_pgfault(child, CAUSE_STORE_PAGE_FAULT, rw) == 0);
    child_rw = get_pte(child->pgdir, rw, 0);
    assert(PTE_ADDR(*parent_rw) != PTE_ADDR(*child_rw));
    assert((*child_rw & PTE_W) && !(*child_rw & PTE_COW));
    assert(page_ref(rw_page) == 1);
    struct Page *child_private = pte2page(*child_rw);
    assert(page_ref(child_private) == 1);
    assert(((unsigned char *)page2kva(child_private))[0] == 0x5A);
    ((unsigned char *)page2kva(child_private))[0] = 0xA5;
    assert(((unsigned char *)page2kva(rw_page))[0] == 0x5A);
    cprintf("COW kernel test 3 - split and isolation: PASS\n");

    size_t before_promote = nr_free_pages();
    assert(do_pgfault(parent, CAUSE_STORE_PAGE_FAULT, rw) == 0);
    parent_rw = get_pte(parent->pgdir, rw, 0);
    assert(pte2page(*parent_rw) == rw_page);
    assert((*parent_rw & PTE_W) && !(*parent_rw & PTE_COW));
    assert(nr_free_pages() == before_promote);
    cprintf("COW kernel test 4 - single-owner promotion: PASS\n");

    pte_t saved_child_fail = *child_fail;
    size_t free_before_fail = nr_free_pages();
    cow_test_force_alloc_failure = 1;
    assert(do_pgfault(child, CAUSE_STORE_PAGE_FAULT, fail) == -E_NO_MEM);
    cow_test_force_alloc_failure = 0;
    assert(*child_fail == saved_child_fail);
    assert(PTE_ADDR(*parent_fail) == PTE_ADDR(*child_fail));
    assert(page_ref(fail_page) == 2);
    assert(nr_free_pages() == free_before_fail);
    cprintf("COW kernel test 5 - allocation failure rollback: PASS\n");

    cow_test_destroy_mm(child);
    cow_test_destroy_mm(parent);
    assert(nr_free_pages() == free_before);
    cprintf("COW kernel tests: PASS\n");
}
#endif

static void
check_vma_struct(void)
{
    struct mm_struct *mm = mm_create();
    assert(mm != NULL);

    int step1 = 10, step2 = step1 * 10;

    int i;
    for (i = step1; i >= 1; i--)
    {
        struct vma_struct *vma = vma_create(i * 5, i * 5 + 2, 0);
        assert(vma != NULL);
        insert_vma_struct(mm, vma);
    }

    for (i = step1 + 1; i <= step2; i++)
    {
        struct vma_struct *vma = vma_create(i * 5, i * 5 + 2, 0);
        assert(vma != NULL);
        insert_vma_struct(mm, vma);
    }

    list_entry_t *le = list_next(&(mm->mmap_list));

    for (i = 1; i <= step2; i++)
    {
        assert(le != &(mm->mmap_list));
        struct vma_struct *mmap = le2vma(le, list_link);
        assert(mmap->vm_start == i * 5 && mmap->vm_end == i * 5 + 2);
        le = list_next(le);
    }

    for (i = 5; i <= 5 * step2; i += 5)
    {
        struct vma_struct *vma1 = find_vma(mm, i);
        assert(vma1 != NULL);
        struct vma_struct *vma2 = find_vma(mm, i + 1);
        assert(vma2 != NULL);
        struct vma_struct *vma3 = find_vma(mm, i + 2);
        assert(vma3 == NULL);
        struct vma_struct *vma4 = find_vma(mm, i + 3);
        assert(vma4 == NULL);
        struct vma_struct *vma5 = find_vma(mm, i + 4);
        assert(vma5 == NULL);

        assert(vma1->vm_start == i && vma1->vm_end == i + 2);
        assert(vma2->vm_start == i && vma2->vm_end == i + 2);
    }

    for (i = 4; i >= 0; i--)
    {
        struct vma_struct *vma_below_5 = find_vma(mm, i);
        if (vma_below_5 != NULL)
        {
            cprintf("vma_below_5: i %x, start %x, end %x\n", i, vma_below_5->vm_start, vma_below_5->vm_end);
        }
        assert(vma_below_5 == NULL);
    }

    mm_destroy(mm);

    cprintf("check_vma_struct() succeeded!\n");
}

bool
user_mem_check(struct mm_struct *mm, uintptr_t addr, size_t len, bool write)
{
    if (mm != NULL) {
        if (!USER_ACCESS(addr, addr + len)) {
            return 0;
        }
        struct vma_struct *vma;
        uintptr_t start = addr, end = addr + len;
        while (start < end) {
            if ((vma = find_vma(mm, start)) == NULL || start < vma->vm_start) {
                return 0;
            }
            if (!(vma->vm_flags & (write ? VM_WRITE : VM_READ))) {
                return 0;
            }
            if (write && (vma->vm_flags & VM_STACK) &&
                start < vma->vm_start + PGSIZE) {
                return 0;
            }
            start = vma->vm_end;
        }
        return 1;
    }
    return KERN_ACCESS(addr, addr + len);
}
