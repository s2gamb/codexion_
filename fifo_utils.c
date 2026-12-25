#include "codexion.h"

void    push(t_queue *fifo, int cid)
{
    if (fifo->size >= 2)
        return ;
    fifo->data[fifo->tail] = cid;
    fifo->tail ^= 1;
    fifo->size ++;
}

int    pop(t_queue *fifo)
{
    int ret;

    if (fifo->size <= 0)
        return (-1);
    ret = fifo->data[fifo->head];
    fifo->head ^= 1;
    fifo->size --;
    return (ret);
}

int is_first(t_queue *q, int cid)
{
    if (q->size > 0 && q->data[q->head] == cid)
        return (1);
    return (0);
}

void    remove_from_queue(t_queue *queue, int cid)
{
    if (queue->data[queue->head] == cid)
        pop(queue);
}
