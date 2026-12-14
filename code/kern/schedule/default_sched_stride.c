#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>
#include <stdio.h>

//lab6 function3 2413995

#define BIG_STRIDE 0x7FFFFFFFU
#define STRIDE_HALF_RANGE 0x80000000U

static int
proc_stride_comp_f(void *a, void *b)
{
    struct proc_struct *proc_a =
        to_struct(a, struct proc_struct, lab6_run_pool);
    struct proc_struct *proc_b =
        to_struct(b, struct proc_struct, lab6_run_pool);
    uint32_t stride_a = proc_a->lab6_stride;
    uint32_t stride_b = proc_b->lab6_stride;

    if (stride_a == stride_b) {
        return 0;
    }

    uint32_t diff = stride_a - stride_b;
    if (diff == STRIDE_HALF_RANGE) {
        /* The modular order is ambiguous at exactly half the uint32_t range.
         * Use the ordinary numeric order as a deterministic tie-breaker. */
        return (stride_a < stride_b) ? -1 : 1;
    }
    return (diff > STRIDE_HALF_RANGE) ? -1 : 1;
}

static void
stride_init(struct run_queue *rq)
{
    assert(rq != NULL);
    list_init(&(rq->run_list));
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;
    if (rq->max_time_slice <= 0) {
        rq->max_time_slice = MAX_TIME_SLICE;
    }
}

static void
stride_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == NULL);
    assert(proc->lab6_run_pool.parent == NULL);
    assert(proc->lab6_run_pool.left == NULL);
    assert(proc->lab6_run_pool.right == NULL);

    rq->lab6_run_pool = skew_heap_insert(
        rq->lab6_run_pool, &(proc->lab6_run_pool), proc_stride_comp_f);
    assert(rq->lab6_run_pool != NULL);
    assert(rq->lab6_run_pool->parent == NULL);

    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice) {
        proc->time_slice = rq->max_time_slice;
    }
    proc->rq = rq;
    rq->proc_num++;
}

static void
stride_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(rq->proc_num > 0);

    rq->lab6_run_pool = skew_heap_remove(
        rq->lab6_run_pool, &(proc->lab6_run_pool), proc_stride_comp_f);
    if (rq->lab6_run_pool != NULL) {
        assert(rq->lab6_run_pool->parent == NULL);
    }
    skew_heap_init(&(proc->lab6_run_pool));
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
stride_pick_next(struct run_queue *rq)
{
    assert(rq != NULL);
    if (rq->lab6_run_pool == NULL) {
        return NULL;
    }

    struct proc_struct *proc = to_struct(
        rq->lab6_run_pool, struct proc_struct, lab6_run_pool);
    uint32_t priority = (proc->lab6_priority == 0)
                            ? 1
                            : proc->lab6_priority;
    uint32_t pass = BIG_STRIDE / priority;
    if (pass == 0) {
        pass = 1;
    }
    proc->lab6_stride += pass;
    return proc;
}

static void
stride_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    if (proc->time_slice > 0) {
        proc->time_slice--;
    }
    else {
        proc->time_slice = 0;
    }
    if (proc->time_slice == 0) {
        proc->need_resched = 1;
    }
}

struct sched_class stride_sched_class = {
    .name = "stride_scheduler",
    .init = stride_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};
