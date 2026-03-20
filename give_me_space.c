#include <unistd.h>
#include <stdio.h>

// this was written that way for the easy compile and run
// on linux
// To compile : clone the repo and just type in the director gcc give_me_space -o a
// To run : just type ./a
// this will be the block label used before each block
typedef struct block_label
{
    size_t size;              // this is the size of the block without the header_label
    int is_free;              // 1 = free 0 = not free
    struct block_label *next; // pointer to the next block_label
} block_label;

#define LABEL_SIZE sizeof(block_label)

block_label *heap_start = NULL;

// this function is just for creation of a new block (node)
void *create_block(size_t size)
{
    block_label *new_block = sbrk(LABEL_SIZE + size);
    new_block->size = size;
    new_block->is_free = 0;
    new_block->next = NULL;

    return new_block;
}

void *give_me_space(size_t _size)
{
    block_label *current = heap_start;

    // looping on the heap to find a free spot
    while (current != NULL)
    {
        if (current->is_free && current->size >= _size)
        {
            current->is_free = 0;
            return (void *)(current + 1); // to return the start of the actual block and skipping the label
        }
        current = current->next;
    }
    // no spot found so we need to extended the heap
    block_label *new_block = create_block(_size);

    if (heap_start == NULL)
    {
        heap_start = new_block;
    }
    else
    {
        block_label *last = heap_start;
        while (last->next != NULL)
        {
            last = last->next;
        }
        last->next = new_block;
    }
    return (void *)(new_block + 1);
}

void free_that_shit(void *ptr)
{
    if (ptr == NULL || heap_start == NULL)
        return;

    // mark as free
    block_label *label = (block_label *)ptr - 1;
    label->is_free = 1;

    // merge adjacent free blocks
    block_label *current = heap_start;
    while (current != NULL && current->next != NULL)
    {
        if (current->is_free && current->next->is_free)
        {
            block_label *next_block = current->next;
            current->size += next_block->size + LABEL_SIZE;
            current->next = next_block->next;
        }
        else
        {
            current = current->next;
        }
    }

    // find last block
    block_label *last = heap_start;
    block_label *prev = NULL;
    while (last->next != NULL)
    {
        prev = last;
        last = last->next;
    }

    // return last block to OS if free
    if (last->is_free)
    {
        sbrk(-(LABEL_SIZE + last->size));
        if (prev != NULL)
            prev->next = NULL;
        else
            heap_start = NULL;
    }
}
void print_heap()
{
    block_label *current = heap_start;
    int i = 1;
    printf("\n===== HEAP STATE =====\n");
    while (current != NULL)
    {
        printf("Block %d | size: %zu | %s\n",
               i,
               current->size,
               current->is_free ? "free" : "used");
        current = current->next;
        i++;
    }
    printf("======================\n\n");
}

int main()
{
    printf("--- allocating 4 blocks of size int ---\n");
    int *a = give_me_space(sizeof(int));
    int *b = give_me_space(sizeof(int));
    int *c = give_me_space(sizeof(int));
    int *d = give_me_space(sizeof(int));
    printf("addresses: a=%p, b=%p, c=%p, d=%p\n", (void *)a, (void *)b, (void *)c, (void *)d);
    printf("===================================================\n");
    printf("size of the label is %d\n", (int)LABEL_SIZE);
    print_heap();

    printf("--- freeing block 2  ---\n");
    free_that_shit(b);
    print_heap();

    printf("--- freeing block 3 (it should merge with block 2) ---\n");
    free_that_shit(c);
    print_heap();

    printf("--- freeing block 1  ---\n");
    free_that_shit(a);
    print_heap();

    return 0;
}
