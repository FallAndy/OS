#include <error.h>
#include <stdio.h>
#include <ulib.h>

/* lab5 COW challenge 2413995: these objects occupy writable and read-only
 * ELF segments respectively. */
static volatile int shared_value = 0x1357;
static const volatile int readonly_value = 0x2468;

static void
test_child_first(void)
{
    shared_value = 0x1357;
    int pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        assert(shared_value == 0x1357);
        shared_value = 0xAAAA;
        assert(shared_value == 0xAAAA);
        exit(0);
    }
    int status = -1;
    assert(waitpid(pid, &status) == 0 && status == 0);
    assert(shared_value == 0x1357);
    cprintf("COW user test 1 - child-first isolation: PASS\n");
}

static void
test_parent_first(void)
{
    shared_value = 0x2222;
    int pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        yield();
        assert(shared_value == 0x2222);
        shared_value = 0x3333;
        assert(shared_value == 0x3333);
        exit(0);
    }
    shared_value = 0x4444;
    assert(shared_value == 0x4444);
    int status = -1;
    assert(waitpid(pid, &status) == 0 && status == 0);
    assert(shared_value == 0x4444);
    cprintf("COW user test 2 - parent-first isolation: PASS\n");
}

static void
test_multiple_forks(void)
{
    shared_value = 100;
    int children[3];
    for (int i = 0; i < 3; i++) {
        children[i] = fork();
        assert(children[i] >= 0);
        if (children[i] == 0) {
            assert(shared_value == 100);
            shared_value = 200 + i;
            assert(shared_value == 200 + i);
            exit(i);
        }
    }
    for (int i = 0; i < 3; i++) {
        int status = -1;
        assert(waitpid(children[i], &status) == 0 && status == i);
    }
    assert(shared_value == 100);
    cprintf("COW user test 3 - repeated fork/refcount: PASS\n");
}

static void
test_single_owner_after_exit(void)
{
    shared_value = 7;
    int pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        exit(0);
    }
    assert(waitpid(pid, NULL) == 0);
    /* The child has dropped its mapping.  The parent's still-COW PTE should
     * be promoted in place without allocating a replacement page. */
    shared_value = 8;
    assert(shared_value == 8);
    cprintf("COW user test 4 - post-exit single owner: PASS\n");
}

static void
test_readonly_rejected(void)
{
    int pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        volatile int *illegal = (volatile int *)(uintptr_t)&readonly_value;
        *illegal = 0x7777;
        exit(99);
    }
    int status = 0;
    assert(waitpid(pid, &status) == 0);
    assert(status == -E_KILLED);
    assert(readonly_value == 0x2468);
    cprintf("COW user test 5 - read-only write rejected: PASS\n");
}

int
main(void)
{
    test_child_first();
    test_parent_first();
    test_multiple_forks();
    test_single_owner_after_exit();
    test_readonly_rejected();
    cprintf("COW user tests: PASS\n");
    return 0;
}
