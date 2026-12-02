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

cuno_test(reserve_grows_to_exact_capacity) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    cuno_require_eq(vector_reserve(&vec, 10), VECTOR_OK);
    cuno_check_eq(vec.cap, 10);
    cuno_check_eq(vec.len, 0);
    cuno_check_ne(vec.data, nullptr);
    vector_free(&vec);
}

cuno_test(reserve_smaller_than_capacity_does_nothing) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 8), VECTOR_OK);
    const unsigned char *before = vec.data;

    cuno_require_eq(vector_reserve(&vec, 4), VECTOR_OK);
    cuno_check_eq(vec.cap, 8);
    cuno_check_eq(vec.data, before);
    vector_free(&vec);
}

cuno_test(reserve_overflow_leaves_vector_unchanged) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(double), 0), VECTOR_OK);
    cuno_check_eq(vector_reserve(&vec, SIZE_MAX), VECTOR_ERR_OVERFLOW);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.cap, 0);
    vector_free(&vec);
}

cuno_test(push_appends_in_order) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);

    for (int i = 0; i < 100; i++) {
        cuno_require_eq(vector_push(&vec, &i), VECTOR_OK);
    }
    cuno_check_eq(vec.len, 100);
    cuno_check_ge(vec.cap, 100);

    // malloc / realloc が返す領域はどの型にも合うよう整列されているので、int* として読める
    const int *ints = (const int *)vec.data;
    for (int i = 0; i < 100; i++) {
        cuno_check_eq(ints[i], i);
    }
    vector_free(&vec);
}

cuno_test(push_grows_capacity_by_doubling) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    int x = 0;

    cuno_require_eq(vector_push(&vec, &x), VECTOR_OK); // len 1
    cuno_check_eq(vec.cap, 4);
    for (int i = 0; i < 4; i++) {
        cuno_require_eq(vector_push(&vec, &x), VECTOR_OK); // len 5
    }
    cuno_check_eq(vec.cap, 8);
    for (int i = 0; i < 4; i++) {
        cuno_require_eq(vector_push(&vec, &x), VECTOR_OK); // len 9
    }
    cuno_check_eq(vec.cap, 16);
    vector_free(&vec);
}

cuno_test(push_within_capacity_keeps_buffer) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 8), VECTOR_OK);
    const unsigned char *before = vec.data;

    for (int i = 0; i < 8; i++) {
        cuno_require_eq(vector_push(&vec, &i), VECTOR_OK);
    }
    cuno_check_eq(vec.data, before); // 容量内なら再確保しない
    vector_free(&vec);
}

cuno_test(push_copies_structs) {
    typedef struct Point {
        int x;
        double y;
    } Point;

    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(Point), 0), VECTOR_OK);

    Point p = { .x = 1, .y = 2.5 };
    cuno_require_eq(vector_push(&vec, &p), VECTOR_OK);
    p.x = 99; // 元を書き換えても、配列の中はコピーなので影響しない

    const Point *points = (const Point *)vec.data;
    cuno_check_eq(points[0].x, 1);
    cuno_check_approx(points[0].y, 2.5, 0.0);
    vector_free(&vec);
}

cuno_test(push_rejects_invalid_arguments) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    int x = 1;
    cuno_check_eq(vector_push(nullptr, &x), VECTOR_ERR_INVALID);
    cuno_check_eq(vector_push(&vec, nullptr), VECTOR_ERR_INVALID);

    vector_free(&vec);
    cuno_check_eq(vector_push(&vec, &x), VECTOR_ERR_INVALID); // 解放後は使えない
}

cuno_test(reserve_keeps_existing_elements) {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    for (int i = 0; i < 3; i++) {
        cuno_require_eq(vector_push(&vec, &i), VECTOR_OK);
    }

    cuno_require_eq(vector_reserve(&vec, 1000), VECTOR_OK);
    const int *ints = (const int *)vec.data;
    cuno_check_eq(ints[0], 0);
    cuno_check_eq(ints[1], 1);
    cuno_check_eq(ints[2], 2);
    vector_free(&vec);
}
