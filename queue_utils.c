#include "codexion.h"

static int      req_less(t_req a, t_req b)
{
        if (a.key != b.key) // ??
                return (a.key < b.key);
        return (a.seq < b.seq);
}

void    swap(t_req *a, t_req *b)
{
        t_req   t;

        t = *a;
        *a = *b;
        *b = t;
}

void    sift_up(t_queue *q)
{
        if (q->size == 2 && req_less(q->heap[1], q->heap[0]))
                swap(&q->heap[0], &q->heap[1]);
}

int     push(t_queue *q, int cid, long key, int scheduler)
{
        t_req req;

        if (q->size >= 2)
            return (-1);
        int seq = q->next_seq++;
        req.cid = cid;
        req.key = (scheduler == EDF) ? key : seq;
        req.seq = seq;
        q->heap[q->size++] = req;
        sift_up(q);
        return (0);
}

int     is_first(t_queue *q, int cid)
{
        return (q->size > 0 && q->heap[0].cid == cid);
}

void    sift_down(t_queue *q)
{
        sift_up(q);
}

int    pop(t_queue *q)
{
        if (q->size <= 0)
            return (-1);
        swap(&q->heap[0], &q->heap[--q->size]);
        sift_down(q);
        return (0);
}

int    remove_from_queue(t_queue *q, int cid)
{
        int     i;

        i = 0;
        while (i < q->size && q->heap[i].cid != cid)
                i++;
        if (i == q->size)
                return (-1);
        swap(&q->heap[i], &q->heap[--q->size]);
        return (0);
}
