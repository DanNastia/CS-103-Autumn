#include "allocator.h"
#include <stdlib.h>
#include <stdint.h>

typedef struct Block
{
    _Alignas(max_align_t) size_t size;
    struct Block *next;
    allocator_context owner;
} Block;

typedef struct Manager
{
    _Alignas(max_align_t) size_t capacity;
    Block *first_free;
    allocator_fit_mode mode;
    allocator_context parent;
    deallocate_implementation release;
} Manager;

int allocator_init(
    allocator_context init_context,
    allocator_context *to_init,
    allocate_implementation allocate,
    deallocate_implementation deallocate,
    size_t available_space_size,
    allocator_fit_mode initial_fit_mode
)
{
    if (to_init == NULL ||
        available_space_size == 0 ||
        !valid_mode(initial_fit_mode))
    {
        return 1;
    }

    size_t overhead = sizeof(Manager) + sizeof(Block);

    if (available_space_size > SIZE_MAX - overhead)
    {
        return 1;
    }

    size_t total = overhead + available_space_size;

    Manager *manager;

    if (init_context == NULL)
    {
        manager = malloc(total);
    }
    else
    {
        if (allocate == NULL || deallocate == NULL)
        {
            return 1;
        }

        manager = allocate(init_context, total);
    }

    if (manager == NULL)
    {
        return 1;
    }

    Block *first = (Block *)(manager + 1);

    first->size = available_space_size;
    first->next = NULL;
    first->owner = NULL;

    manager->capacity = available_space_size;
    manager->first_free = first;
    manager->mode = initial_fit_mode;
    manager->parent = init_context;
    manager->release = deallocate;

    *to_init = manager;

    return 0;
}

int allocator_set_fit_mode(
    allocator_context target,
    allocator_fit_mode to_set
)
{
    if (target == NULL || !valid_mode(to_set))
    {
        return 1;
    }

    Manager *manager = target;

    manager->mode = to_set;

    return 0;
}

int allocator_deinit(allocator_context *to_deinit)
{
    if (to_deinit == NULL || *to_deinit == NULL)
    {
        return 1;
    }

    Manager *manager = *to_deinit;

    if (manager->parent == NULL)
    {
        free(manager);
    }
    else
    {
        manager->release(manager->parent, manager);
    }

    *to_deinit = NULL;

    return 0;
}
