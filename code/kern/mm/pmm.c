#include <default_pmm.h>
#include <best_fit_pmm.h>
#include <buddy_pmm.h>
#include <defs.h>
#include <error.h>
#include <kmalloc.h>
#include <memlayout.h>
#include <mmu.h>
#include <pmm.h>
#include <sbi.h>
#include <stdio.h>
#include <string.h>
#include <sync.h>
#include <vmm.h>
#include <riscv.h>
#include <dtb.h>

// virtual address of physical page array
struct Page *pages;
// amount of physical memory (in pages)
size_t npage = 0;
// The kernel image is mapped at VA=KERNBASE and PA=info.base
uint64_t va_pa_offset;
// memory starts at 0x80000000 in RISC-V
const size_t nbase = DRAM_BASE / PGSIZE;

// virtual address of boot-time page directory
pde_t *boot_pgdir_va = NULL;
// physical address of boot-time page directory
uintptr_t boot_pgdir_pa;

// physical memory management
const struct pmm_manager *pmm_manager;

static void check_alloc_page(void);
static void check_pgdir(void);
static void check_boot_pgdir(void);

// init_pmm_manager - initialize a pmm_manager instance
static void init_pmm_manager(void)
{
#ifdef USE_BUDDY_PMM
    pmm_manager = &buddy_pmm_manager;
#elif defined(USE_BEST_FIT_PMM)
    pmm_manager = &best_fit_pmm_manager;
#else
    /* Lab 5's official baseline and grading output use First-Fit. The
     * completed Best-Fit and Buddy implementations remain selectable. */
    pmm_manager = &default_pmm_manager;
#endif
    cprintf("memory management: %s\n", pmm_manager->name);
    pmm_manager->init();
}

// init_memmap - call pmm->init_memmap to build Page struct for free memory
static void init_memmap(struct Page *base, size_t n)
{
    pmm_manager->init_memmap(base, n);
}

// alloc_pages - call pmm->alloc_pages to allocate a continuous n*PAGESIZE
// memory
struct Page *alloc_pages(size_t n)
{
    struct Page *page = NULL;
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        page = pmm_manager->alloc_pages(n);
    }
    local_intr_restore(intr_flag);
    return page;
}

// free_pages - call pmm->free_pages to free a continuous n*PAGESIZE memory
void free_pages(struct Page *base, size_t n)
{
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        pmm_manager->free_pages(base, n);
    }
    local_intr_restore(intr_flag);
}

// nr_free_pages - call pmm->nr_free_pages to get the size (nr*PAGESIZE)
// of current free memory
size_t nr_free_pages(void)
{
    size_t ret;
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        ret = pmm_manager->nr_free_pages();
    }
    local_intr_restore(intr_flag);
    return ret;
}

//lab2 function1 2413995
static void page_init(void)
{
    extern char end[];

    uint64_t mem_base = get_memory_base();
    uint64_t mem_size = get_memory_size();
    if (mem_base == 0 || mem_size == 0 || mem_base + mem_size < mem_base)
    {
        panic("invalid physical memory range from DTB");
    }

    uint64_t mem_end = mem_base + mem_size;
    uint64_t managed_end = mem_end;
    if (managed_end > PHYSICAL_MEMORY_END)
    {
        managed_end = PHYSICAL_MEMORY_END;
    }
    if (mem_base >= managed_end || managed_end <= DRAM_BASE)
    {
        panic("physical memory range is outside the manageable DRAM area");
    }

    va_pa_offset = PHYSICAL_MEMORY_OFFSET;
    npage = PPN(ROUNDDOWN(managed_end, PGSIZE));
    if (npage <= nbase)
    {
        panic("no manageable physical pages");
    }

    uintptr_t kernel_end_pa = PADDR((uintptr_t)end);
    if (kernel_end_pa < mem_base || kernel_end_pa >= managed_end)
    {
        panic("kernel image is outside the detected physical memory");
    }

    pages = (struct Page *)ROUNDUP((uintptr_t)end, PGSIZE);
    size_t page_count = npage - nbase;
    uintptr_t pages_va = (uintptr_t)pages;
    if (page_count > ((uintptr_t)-1 - pages_va) / sizeof(struct Page))
    {
        panic("physical page descriptor array overflows");
    }
    uintptr_t pages_end_va = pages_va + page_count * sizeof(struct Page);
    uintptr_t pages_end_pa = PADDR(pages_end_va);
    if (pages_end_pa > managed_end)
    {
        panic("physical page descriptor array exceeds detected memory");
    }

    for (size_t i = 0; i < page_count; i++)
    {
        pages[i].ref = 0;
        pages[i].flags = 0;
        pages[i].property = 0;
        pages[i].pra_vaddr = 0;
        list_init(&pages[i].page_link);
        list_init(&pages[i].pra_page_link);
        SetPageReserved(&pages[i]);
    }

    uintptr_t free_start = ROUNDUP(pages_end_pa, PGSIZE);
    uintptr_t detected_start = ROUNDUP(mem_base, PGSIZE);
    if (free_start < detected_start)
    {
        free_start = detected_start;
    }
    uintptr_t free_end = ROUNDDOWN(managed_end, PGSIZE);

    cprintf("physical memory map:\n");
    cprintf("  memory: 0x%016lx, [0x%016lx, 0x%016lx].\n",
            mem_size, mem_base, mem_end - 1);

    if (free_start < free_end)
    {
        init_memmap(pa2page(free_start), (free_end - free_start) / PGSIZE);
    }
}

static void enable_paging(void)
{
    write_csr(satp, 0x8000000000000000 | (boot_pgdir_pa >> RISCV_PGSHIFT));
}

// boot_map_segment - setup&enable the paging mechanism
// parameters
//  la:   linear address of this memory need to map (after x86 segment map)
//  size: memory size
//  pa:   physical address of this memory
//  perm: permission of this memory
static void boot_map_segment(pde_t *pgdir, uintptr_t la, size_t size,
                             uintptr_t pa, uint32_t perm)
{
    assert(PGOFF(la) == PGOFF(pa));
    size_t n = ROUNDUP(size + PGOFF(la), PGSIZE) / PGSIZE;
    la = ROUNDDOWN(la, PGSIZE);
    pa = ROUNDDOWN(pa, PGSIZE);
    for (; n > 0; n--, la += PGSIZE, pa += PGSIZE)
    {
        pte_t *ptep = get_pte(pgdir, la, 1);
        assert(ptep != NULL);
        *ptep = pte_create(pa >> PGSHIFT, PTE_V | perm);
    }
}

// boot_alloc_page - allocate one page using pmm->alloc_pages(1)
// return value: the kernel virtual address of this allocated page
// note: this function is used to get the memory for PDT(Page Directory
// Table)&PT(Page Table)
static void *boot_alloc_page(void)
{
    struct Page *p = alloc_page();
    if (p == NULL)
    {
        panic("boot_alloc_page failed.\n");
    }
    return page2kva(p);
}

// pmm_init - setup a pmm to manage physical memory, build PDT&PT to setup
// paging mechanism
//         - check the correctness of pmm & paging mechanism, print PDT&PT
void pmm_init(void)
{
    // We need to alloc/free the physical memory (granularity is 4KB or other
    // size).
    // So a framework of physical memory manager (struct pmm_manager)is defined
    // in pmm.h
    // First we should init a physical memory manager(pmm) based on the
    // framework.
    // Then pmm can alloc/free the physical memory.
    // Now the first_fit/best_fit/worst_fit/buddy_system pmm are available.
    init_pmm_manager();

    // detect physical memory space, reserve already used memory,
    // then use pmm->init_memmap to create free page list
    page_init();

    // use pmm->check to verify the correctness of the alloc/free function in a
    // pmm
    check_alloc_page();
    // create boot_pgdir, an initial page directory(Page Directory Table, PDT)
    extern char boot_page_table_sv39[];
    boot_pgdir_va = (pte_t *)boot_page_table_sv39;
    boot_pgdir_pa = PADDR(boot_pgdir_va);

    check_pgdir();

    static_assert(KERNBASE % PTSIZE == 0 && KERNTOP % PTSIZE == 0);

    // now the basic virtual memory map(see memalyout.h) is established.
    // check the correctness of the basic virtual memory map.
    check_boot_pgdir();

    kmalloc_init();
}

// get_pte - get pte and return the kernel virtual address of this pte for la
//        - if the PT contians this pte didn't exist, alloc a page for PT
// parameter:
//  pgdir:  the kernel virtual base address of PDT
//  la:     the linear address need to map
//  create: a logical value to decide if alloc a page for PT
// return vaule: the kernel virtual address of this pte
pte_t *get_pte(pde_t *pgdir, uintptr_t la, bool create)
{
    pde_t *pdep1 = &pgdir[PDX1(la)];
    struct Page *new_pd0_page = NULL;
    if (!(*pdep1 & PTE_V))
    {
        struct Page *page;
        if (!create || (page = alloc_page()) == NULL)
        {
            return NULL;
        }
        set_page_ref(page, 1);
        uintptr_t pa = page2pa(page);
        memset(KADDR(pa), 0, PGSIZE);
        *pdep1 = pte_create(page2ppn(page), PTE_V);
        new_pd0_page = page;
    }
    pde_t *pdep0 = &((pte_t *)KADDR(PDE_ADDR(*pdep1)))[PDX0(la)];
    if (!(*pdep0 & PTE_V))
    {
        struct Page *page;
        if (!create || (page = alloc_page()) == NULL)
        {
            if (new_pd0_page != NULL)
            {
                *pdep1 = 0;
                set_page_ref(new_pd0_page, 0);
                free_page(new_pd0_page);
            }
            return NULL;
        }
        set_page_ref(page, 1);
        uintptr_t pa = page2pa(page);
        memset(KADDR(pa), 0, PGSIZE);
        *pdep0 = pte_create(page2ppn(page), PTE_V);
    }
    return &((pte_t *)KADDR(PDE_ADDR(*pdep0)))[PTX(la)];
}

// get_page - get related Page struct for linear address la using PDT pgdir
struct Page *get_page(pde_t *pgdir, uintptr_t la, pte_t **ptep_store)
{
    pte_t *ptep = get_pte(pgdir, la, 0);
    if (ptep_store != NULL)
    {
        *ptep_store = ptep;
    }
    if (ptep != NULL && *ptep & PTE_V)
    {
        return pte2page(*ptep);
    }
    return NULL;
}

//LAB4 function1 2413995
static void page_remove_pte(pde_t *pgdir, uintptr_t la, pte_t *ptep)
{
    if (*ptep & PTE_V)
    {
        struct Page *page = pte2page(*ptep);
        *ptep = 0;
        if (page_ref_dec(page) == 0)
        {
            free_page(page);
        }
        tlb_invalidate(pgdir, la);
    }
}

void
unmap_range(pde_t *pgdir, uintptr_t start, uintptr_t end)
{
    assert(start % PGSIZE == 0 && end % PGSIZE == 0);
    assert(USER_ACCESS(start, end));

    do {
        pte_t *ptep = get_pte(pgdir, start, 0);
        if (ptep == NULL) {
            start = ROUNDDOWN(start + PTSIZE, PTSIZE);
            continue;
        }
        if (*ptep != 0) {
            page_remove_pte(pgdir, start, ptep);
        }
        start += PGSIZE;
    } while (start != 0 && start < end);
}

void
exit_range(pde_t *pgdir, uintptr_t start, uintptr_t end)
{
    assert(start % PGSIZE == 0 && end % PGSIZE == 0);
    assert(USER_ACCESS(start, end));

    uintptr_t d1start = ROUNDDOWN(start, PDSIZE);
    while (d1start < end) {
        size_t l2 = PDX1(d1start);
        pde_t pde1 = pgdir[l2];
        if (pde1 & PTE_V) {
            pde_t *pd0 = page2kva(pde2page(pde1));
            uintptr_t range_start = (start > d1start) ? start : d1start;
            uintptr_t range_end = d1start + PDSIZE;
            if (range_end > end) {
                range_end = end;
            }

            uintptr_t d0start = ROUNDDOWN(range_start, PTSIZE);
            while (d0start < range_end) {
                size_t l1 = PDX0(d0start);
                pde_t pde0 = pd0[l1];
                if (pde0 & PTE_V) {
                    pte_t *pt = page2kva(pde2page(pde0));
                    bool empty = 1;
                    for (size_t i = 0; i < NPTEENTRY; i++) {
                        if (pt[i] & PTE_V) {
                            empty = 0;
                            break;
                        }
                    }
                    if (empty) {
                        free_page(pde2page(pde0));
                        pd0[l1] = 0;
                    }
                }
                d0start += PTSIZE;
            }

            bool empty = 1;
            for (size_t i = 0; i < NPDEENTRY; i++) {
                if (pd0[i] & PTE_V) {
                    empty = 0;
                    break;
                }
            }
            if (empty) {
                free_page(pde2page(pde1));
                pgdir[l2] = 0;
            }
        }
        d1start += PDSIZE;
    }
}

// lab5 function3 2413995: copy or share mapped user pages in [start, end).
int
copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end,
           bool share)
{
    assert(to != NULL && from != NULL);
    assert(start % PGSIZE == 0 && end % PGSIZE == 0);
    assert(USER_ACCESS(start, end));

    for (uintptr_t la = start; la < end; la += PGSIZE) {
        pte_t *src_ptep = get_pte(from, la, 0);
        if (src_ptep == NULL || !(*src_ptep & PTE_V)) {
            continue;
        }

        /* A valid level-0 entry must be a leaf mapping, not a page-table
         * pointer.  Preserve the user-visible access permissions; A/D are
         * established by page_insert(). */
        if ((*src_ptep & (PTE_R | PTE_W | PTE_X)) == 0) {
            return -E_INVAL;
        }
        uint32_t perm =
            *src_ptep & (PTE_U | PTE_R | PTE_W | PTE_X | PTE_COW);
        struct Page *src_page = pte2page(*src_ptep);

        if (share) {
            int ret = page_insert(to, src_page, la, perm);
            if (ret != 0) {
                return ret;
            }
            continue;
        }

#ifdef COW_CHALLENGE
        /* lab5 COW challenge 2413995: writable leaves become read-only COW
         * mappings in both address spaces.  A page already marked COW stays
         * COW across a later fork; genuinely read-only pages remain read-only
         * and can never acquire write permission through the COW handler. */
        if ((perm & PTE_W) && (perm & PTE_COW)) {
            return -E_INVAL;
        }

        uint32_t child_perm = perm;
        bool make_cow = (perm & PTE_W) != 0;
        if (make_cow) {
            child_perm = (perm & ~PTE_W) | PTE_COW;
        }

        int ret = page_insert(to, src_page, la, child_perm);
        if (ret != 0) {
            return ret;
        }

        if (make_cow) {
            /* Change the parent only after the child mapping succeeds.  If a
             * later page fails, the parent may safely retain a single-owner
             * COW mapping; its first write promotes it without copying. */
            *src_ptep = (*src_ptep & ~(PTE_W | PTE_D)) | PTE_COW;
            tlb_invalidate(from, la);
        }
#else
        struct Page *dst_page = alloc_page();
        if (dst_page == NULL) {
            return -E_NO_MEM;
        }
        memcpy(page2kva(dst_page), page2kva(src_page), PGSIZE);

        int ret = page_insert(to, dst_page, la, perm);
        if (ret != 0) {
            free_page(dst_page);
            return ret;
        }
#endif
    }
    return 0;
}

int page_insert(pde_t *pgdir, struct Page *page, uintptr_t la, uint32_t perm)
{
    pte_t *ptep = get_pte(pgdir, la, 1);
    if (ptep == NULL)
    {
        return -E_NO_MEM;
    }

    page_ref_inc(page);
    if (*ptep & PTE_V)
    {
        struct Page *old_page = pte2page(*ptep);
        if (old_page == page)
        {
            page_ref_dec(page);
        }
        else if (page_ref_dec(old_page) == 0)
        {
            free_page(old_page);
        }
    }

    uint32_t pte_perm = perm | PTE_A;
    if (perm & PTE_W)
    {
        pte_perm |= PTE_D;
    }
    *ptep = pte_create(page2ppn(page), pte_perm);
    tlb_invalidate(pgdir, la);
    return 0;
}

void page_remove(pde_t *pgdir, uintptr_t la)
{
    pte_t *ptep = get_pte(pgdir, la, 0);
    if (ptep != NULL)
    {
        page_remove_pte(pgdir, la, ptep);
    }
}


// invalidate a TLB entry, but only if the page tables being
// edited are the ones currently in use by the processor.
void tlb_invalidate(pde_t *pgdir, uintptr_t la)
{
    // flush_tlb();
    // The flush_tlb flush the entire TLB, is there any better way?
    asm volatile("sfence.vma %0" : : "r"(la));
}

struct Page *
pgdir_alloc_page(pde_t *pgdir, uintptr_t la, uint32_t perm)
{
    struct Page *page = alloc_page();
    if (page != NULL) {
        if (page_insert(pgdir, page, la, perm) != 0) {
            free_page(page);
            return NULL;
        }
        page->pra_vaddr = la;
        assert(page_ref(page) == 1);
    }
    return page;
}

static void check_alloc_page(void)
{
    pmm_manager->check();
    cprintf("check_alloc_page() succeeded!\n");
}

static void check_pgdir(void)
{
    // assert(npage <= KMEMSIZE / PGSIZE);
    // The memory starts at 2GB in RISC-V
    // so npage is always larger than KMEMSIZE / PGSIZE
    size_t nr_free_store;

    nr_free_store = nr_free_pages();

    assert(npage <= KERNTOP / PGSIZE);
    assert(boot_pgdir_va != NULL && (uint32_t)PGOFF(boot_pgdir_va) == 0);
    assert(get_page(boot_pgdir_va, 0x0, NULL) == NULL);

    struct Page *p1, *p2;
    p1 = alloc_page();
    assert(page_insert(boot_pgdir_va, p1, 0x0, 0) == 0);

    pte_t *ptep;
    assert((ptep = get_pte(boot_pgdir_va, 0x0, 0)) != NULL);
    assert(pte2page(*ptep) == p1);
    assert(page_ref(p1) == 1);

    ptep = (pte_t *)KADDR(PDE_ADDR(boot_pgdir_va[0]));
    ptep = (pte_t *)KADDR(PDE_ADDR(ptep[0])) + 1;
    assert(get_pte(boot_pgdir_va, PGSIZE, 0) == ptep);

    p2 = alloc_page();
    assert(page_insert(boot_pgdir_va, p2, PGSIZE, PTE_U | PTE_W) == 0);
    assert((ptep = get_pte(boot_pgdir_va, PGSIZE, 0)) != NULL);
    assert(*ptep & PTE_U);
    assert(*ptep & PTE_W);
    assert((boot_pgdir_va[0] &
            (PTE_R | PTE_W | PTE_X | PTE_U | PTE_A | PTE_D)) == 0);
    assert(page_ref(p2) == 1);

    assert(page_insert(boot_pgdir_va, p1, PGSIZE, 0) == 0);
    assert(page_ref(p1) == 2);
    assert(page_ref(p2) == 0);
    assert((ptep = get_pte(boot_pgdir_va, PGSIZE, 0)) != NULL);
    assert(pte2page(*ptep) == p1);
    assert((*ptep & PTE_U) == 0);

    page_remove(boot_pgdir_va, 0x0);
    assert(page_ref(p1) == 1);
    assert(page_ref(p2) == 0);

    page_remove(boot_pgdir_va, PGSIZE);
    assert(page_ref(p1) == 0);
    assert(page_ref(p2) == 0);

    assert(page_ref(pde2page(boot_pgdir_va[0])) == 1);

    pde_t *pd1 = boot_pgdir_va, *pd0 = page2kva(pde2page(boot_pgdir_va[0]));
    free_page(pde2page(pd0[0]));
    free_page(pde2page(pd1[0]));
    boot_pgdir_va[0] = 0;
    flush_tlb();

    assert(nr_free_store == nr_free_pages());

    cprintf("check_pgdir() succeeded!\n");
}

static void check_boot_pgdir(void)
{
    size_t nr_free_store;
    pte_t *ptep;
    int i;

    nr_free_store = nr_free_pages();

    for (i = ROUNDDOWN(KERNBASE, PGSIZE); i < npage * PGSIZE; i += PGSIZE)
    {
        assert((ptep = get_pte(boot_pgdir_va, (uintptr_t)KADDR(i), 0)) != NULL);
        assert(PTE_ADDR(*ptep) == i);
    }

    assert(boot_pgdir_va[0] == 0);

    struct Page *p;
    p = alloc_page();
    assert(page_insert(boot_pgdir_va, p, 0x100, PTE_W | PTE_R) == 0);
    assert(page_ref(p) == 1);
    assert(page_insert(boot_pgdir_va, p, 0x100 + PGSIZE, PTE_W | PTE_R) == 0);
    assert(page_ref(p) == 2);

    const char *str = "ucore: Hello world!!";
    strcpy((void *)0x100, str);
    assert(strcmp((void *)0x100, (void *)(0x100 + PGSIZE)) == 0);

    *(char *)(page2kva(p) + 0x100) = '\0';
    assert(strlen((const char *)0x100) == 0);

    pde_t *pd1 = boot_pgdir_va, *pd0 = page2kva(pde2page(boot_pgdir_va[0]));
    free_page(p);
    free_page(pde2page(pd0[0]));
    free_page(pde2page(pd1[0]));
    boot_pgdir_va[0] = 0;
    flush_tlb();

    assert(nr_free_store == nr_free_pages());

    cprintf("check_boot_pgdir() succeeded!\n");
}

// perm2str - use string 'u,r,w,-' to present the permission
static const char *perm2str(int perm)
{
    static char str[4];
    str[0] = (perm & PTE_U) ? 'u' : '-';
    str[1] = 'r';
    str[2] = (perm & PTE_W) ? 'w' : '-';
    str[3] = '\0';
    return str;
}

// get_pgtable_items - In [left, right] range of PDT or PT, find a continuous
// linear addr space
//                  - (left_store*X_SIZE~right_store*X_SIZE) for PDT or PT
//                  - X_SIZE=PTSIZE=4M, if PDT; X_SIZE=PGSIZE=4K, if PT
// paramemters:
//  left:        no use ???
//  right:       the high side of table's range
//  start:       the low side of table's range
//  table:       the beginning addr of table
//  left_store:  the pointer of the high side of table's next range
//  right_store: the pointer of the low side of table's next range
//  return value: 0 - not a invalid item range, perm - a valid item range with
//  perm permission
static int get_pgtable_items(size_t left, size_t right, size_t start,
                             uintptr_t *table, size_t *left_store,
                             size_t *right_store)
{
    if (start >= right)
    {
        return 0;
    }
    while (start < right && !(table[start] & PTE_V))
    {
        start++;
    }
    if (start < right)
    {
        if (left_store != NULL)
        {
            *left_store = start;
        }
        int perm = (table[start++] & PTE_USER);
        while (start < right && (table[start] & PTE_USER) == perm)
        {
            start++;
        }
        if (right_store != NULL)
        {
            *right_store = start;
        }
        return perm;
    }
    return 0;
}

struct pgdir_print_state {
    bool valid;
    uintptr_t va_start, va_end;
    uintptr_t pa_start, pa_end;
    uintptr_t perm;
};

static void
print_pgdir_flush(struct pgdir_print_state *state)
{
    if (!state->valid) {
        return;
    }
    cprintf("  va 0x%016lx-0x%016lx  pa 0x%016lx-0x%016lx  %s%c\n",
            state->va_start, state->va_end, state->pa_start, state->pa_end,
            perm2str((int)state->perm),
            (state->perm & PTE_X) ? 'x' : '-');
    state->valid = 0;
}

static void
print_pgdir_mapping(struct pgdir_print_state *state, uintptr_t va,
                    uintptr_t pa, uintptr_t size, uintptr_t perm)
{
    if (state->valid && state->va_end == va && state->pa_end == pa &&
        state->perm == perm) {
        state->va_end += size;
        state->pa_end += size;
        return;
    }
    print_pgdir_flush(state);
    state->valid = 1;
    state->va_start = va;
    state->va_end = va + size;
    state->pa_start = pa;
    state->pa_end = pa + size;
    state->perm = perm;
}

static inline uintptr_t
sv39_canonical_va(uintptr_t va)
{
    const uintptr_t sv39_mask = ((uintptr_t)1 << 39) - 1;
    if (va & ((uintptr_t)1 << 38)) {
        va |= ~sv39_mask;
    }
    return va;
}

void
print_pgdir(void)
{
    const uintptr_t satp_ppn_mask = ((uintptr_t)1 << 44) - 1;
    uintptr_t satp_value = read_csr(satp);
    pde_t *pgdir = KADDR((satp_value & satp_ppn_mask) << PGSHIFT);
    struct pgdir_print_state state = {0};

    cprintf("-------------------- BEGIN PAGE TABLE --------------------\n");
    for (size_t l2 = 0; l2 < NPDEENTRY; l2++) {
        pte_t pte2 = pgdir[l2];
        if (!(pte2 & PTE_V)) {
            continue;
        }
        uintptr_t va2 = sv39_canonical_va((uintptr_t)l2 << PDX1SHIFT);
        if (pte2 & (PTE_R | PTE_W | PTE_X)) {
            print_pgdir_mapping(&state, va2, PTE_ADDR(pte2), PDSIZE,
                                pte2 & PTE_USER);
            continue;
        }

        pde_t *pd0 = page2kva(pde2page(pte2));
        for (size_t l1 = 0; l1 < NPDEENTRY; l1++) {
            pte_t pte1 = pd0[l1];
            if (!(pte1 & PTE_V)) {
                continue;
            }
            uintptr_t va1 = sv39_canonical_va(
                ((uintptr_t)l2 << PDX1SHIFT) |
                ((uintptr_t)l1 << PDX0SHIFT));
            if (pte1 & (PTE_R | PTE_W | PTE_X)) {
                print_pgdir_mapping(&state, va1, PTE_ADDR(pte1), PTSIZE,
                                    pte1 & PTE_USER);
                continue;
            }

            pte_t *pt = page2kva(pde2page(pte1));
            for (size_t l0 = 0; l0 < NPTEENTRY; l0++) {
                pte_t pte0 = pt[l0];
                if (!(pte0 & PTE_V)) {
                    continue;
                }
                uintptr_t va0 = sv39_canonical_va(
                    ((uintptr_t)l2 << PDX1SHIFT) |
                    ((uintptr_t)l1 << PDX0SHIFT) |
                    ((uintptr_t)l0 << PTXSHIFT));
                print_pgdir_mapping(&state, va0, PTE_ADDR(pte0), PGSIZE,
                                    pte0 & PTE_USER);
            }
        }
    }
    print_pgdir_flush(&state);
    cprintf("--------------------- END PAGE TABLE ---------------------\n");
}
