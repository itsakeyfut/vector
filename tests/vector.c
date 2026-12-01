/* An integration test: it uses the library as a package that depends on
 * it would, through its public header alone. */
#include <cuno/test.h>

#include <stdint.h>

#include <vector/vector.h>

cuno_test(init_with_zero_capacity_allocates_nothing) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.len, 0);
    cuno_check_eq(vec.cap, 0);
    cuno_check_eq(vec.elem_size, sizeof(int));
    vector_free(&vec);
}

cuno_test(init_with_capacity_allocates) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 8), VECTOR_OK);
    cuno_check_ne(vec.data, nullptr);
    cuno_check_eq(vec.len, 0);
    cuno_check_eq(vec.cap, 8);

    vector_free(&vec);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.cap, 0);
}

cuno_test(init_rejects_invalid_arguments) {
    Vector vec;
    cuno_check_eq(vector_init(&vec, 0, 4), VECTOR_ERR_INVALID);
    cuno_check_eq(vector_init(nullptr, sizeof(int), 4), VECTOR_ERR_INVALID);
}

cuno_test(init_detects_overflow) {
    Vector vec;
    cuno_check_eq(vector_init(&vec, 2, SIZE_MAX), VECTOR_ERR_OVERFLOW);
    cuno_check_eq(vec.data, nullptr); // 失敗しても空の状態
    vector_free(&vec);
}

cuno_test(free_twice_is_safe) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 4), VECTOR_OK);
    vector_free(&vec);
    vector_free(&vec); // 二重解放にならない
}