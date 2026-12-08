#include <cuno/test.h>

#include <stdint.h>

#include <allocator/allocator.h>
#include <allocator/arena.h>
#include <allocator/failing.h>
#include <vector/vector.h>

static Allocator failing_heap(FailingAllocator *failing, size_t fail_index) {
    failing_allocator_init(failing, heap_allocator(), fail_index);
    return failing_allocator_interface(failing);
}

cuno_test("init rejects an allocator without a vtable") {
    Vector vec;
    cuno_check_eq(vector_init_with_allocator(&vec, (Allocator){}, sizeof(int), 4),
                  VECTOR_ERR_INVALID);
}

cuno_test("init reports nomem when the first allocation fails") {
    FailingAllocator failing;
    Vector vec;
    cuno_check_eq(vector_init_with_allocator(&vec, failing_heap(&failing, 0), sizeof(int), 4),
                  VECTOR_ERR_NOMEM);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.cap, 0);
    vector_free(&vec);
    cuno_check_eq(failing.alloc_count, failing.free_count);
}

cuno_test("push reports nomem and leaves the vector unchanged") {
    FailingAllocator failing;
    Vector vec;
    cuno_require_eq(vector_init_with_allocator(&vec, failing_heap(&failing, 1), sizeof(int), 4),
                    VECTOR_OK);
    for (int i = 0; i < 4; i++) {
        cuno_require_eq(vector_push(&vec, &i), VECTOR_OK);
    }
    const unsigned char *before = vec.data;

    int value = 99;
    cuno_check_eq(vector_push(&vec, &value), VECTOR_ERR_NOMEM);
    cuno_check_eq(vec.len, 4);
    cuno_check_eq(vec.cap, 4);
    cuno_check_eq(vec.data, before);

    int out = -1;
    cuno_require_eq(vector_get(&vec, 3, &out), VECTOR_OK);
    cuno_check_eq(out, 3);
    vector_free(&vec);
    cuno_check_eq(failing.alloc_count, failing.free_count);
}

cuno_test("insert and reserve report nomem") {
    FailingAllocator failing;
    Vector vec;
    cuno_require_eq(vector_init_with_allocator(&vec, failing_heap(&failing, 1), sizeof(int), 1),
                    VECTOR_OK);
    int value = 7;
    cuno_require_eq(vector_push(&vec, &value), VECTOR_OK);

    cuno_check_eq(vector_insert(&vec, 0, &value), VECTOR_ERR_NOMEM);
    cuno_check_eq(vector_reserve(&vec, 100), VECTOR_ERR_NOMEM);
    cuno_check_eq(vec.len, 1);
    cuno_check_eq(vec.cap, 1);
    vector_free(&vec);
    cuno_check_eq(failing.alloc_count, failing.free_count);
}

static VectorError push_range(Vector *vec, int count) {
    for (int i = 0; i < count; i++) {
        VectorError err = vector_push(vec, &i);
        if (err != VECTOR_OK) {
            return err;
        }
    }
    return VECTOR_OK;
}

cuno_test("every allocation failure point is handled without leaks") {
    size_t fail_index = 0;
    for (;; fail_index++) {
        FailingAllocator failing;
        Vector vec;
        cuno_require_eq(
            vector_init_with_allocator(&vec, failing_heap(&failing, fail_index), sizeof(int), 0),
            VECTOR_OK);

        VectorError err = push_range(&vec, 100);
        if (err == VECTOR_OK) {
            cuno_check_eq(vec.len, 100);
        } else {
            cuno_check_eq(err, VECTOR_ERR_NOMEM);
            for (size_t i = 0; i < vec.len; i++) {
                int out = -1;
                cuno_require_eq(vector_get(&vec, i, &out), VECTOR_OK);
                cuno_require_eq(out, (int)i);
            }
        }
        vector_free(&vec);
        cuno_require_eq(failing.alloc_count, failing.free_count);
        if (err == VECTOR_OK) {
            break;
        }
    }
    cuno_check_eq(fail_index, 6);
}

cuno_test("arena backed vector grows in place") {
    alignas(16) static unsigned char buf[4096];
    Arena arena;
    arena_init(&arena, buf, sizeof buf);

    Vector vec;
    cuno_require_eq(vector_init_with_allocator(&vec, arena_interface(&arena), sizeof(int), 0),
                    VECTOR_OK);
    int first = 0;
    cuno_require_eq(vector_push(&vec, &first), VECTOR_OK);
    const unsigned char *start = vec.data;

    cuno_require_eq(push_range(&vec, 500), VECTOR_OK);
    cuno_check_eq(vec.data, start);
    cuno_check_eq(vec.len, 501);
    vector_free(&vec);
}

cuno_test("arena backed vector reports nomem when the arena is full") {
    alignas(16) unsigned char buf[64];
    Arena arena;
    arena_init(&arena, buf, sizeof buf);

    Vector vec;
    cuno_require_eq(vector_init_with_allocator(&vec, arena_interface(&arena), sizeof(int), 0),
                    VECTOR_OK);
    cuno_check_eq(push_range(&vec, 100), VECTOR_ERR_NOMEM);
    cuno_check_eq(vec.len, 16);
    vector_free(&vec);
}
