#include "allocator/allocator.h"
#include <vector/vector.h>

#include <stdckdint.h>
#include <stdint.h>
#include <string.h>

// 最初に確保するときの最小容量
static constexpr size_t MIN_CAPACITY = 4;

// バッファのアラインメント。malloc と同じく、どの基本型にも合う境界にそろえる
static constexpr size_t BUFFER_ALIGN = alignof(max_align_t);

// i 番目の要素の先頭アドレスを返す。呼び出し側が i < cap を保証すること。
static unsigned char *element_ptr(const Vector *vec, size_t i) {
    return vec->data + i * vec->elem_size;
}

// 少なくとも required 要素が入る次の要領を返す。
// 基本は現在の2倍。2倍が足りなければ required、小さすぎれば MIN_CAPACITY。
static size_t next_capacity(size_t cap, size_t required) {
    size_t doubled;
    if (ckd_mul(&doubled, cap, (size_t)2)) {
        doubled = SIZE_MAX; // 2倍が溢れるなら上限で頭打ち
    }
    size_t next = doubled > required ? doubled : required;
    return next < MIN_CAPACITY ? MIN_CAPACITY : next;
}

static VectorError set_capacity(Vector *vec, size_t new_cap) {
    size_t bytes;
    if (ckd_mul(&bytes, new_cap, vec->elem_size)) {
        return VECTOR_ERR_OVERFLOW;
    }

    // realloc の結果は一時変数で受ける。失敗時は元のバッファが残っている。
    unsigned char *data = allocator_realloc(vec->allocator, vec->data, vec->cap * vec->elem_size,
                                            bytes, BUFFER_ALIGN);
    if (data == nullptr) {
        return VECTOR_ERR_NOMEM;
    }
    vec->data = data;
    vec->cap = new_cap;
    return VECTOR_OK;
}

// 少なくとも1要素を追加できるようにする。すでに空きがあれば何もしない。
// 失敗した場合、*vec は変更されない。
static VectorError grow_for_one(Vector *vec) {
    if (vec->len < vec->cap) {
        return VECTOR_OK;
    }
    size_t required;
    if (ckd_add(&required, vec->len, (size_t)1)) {
        return VECTOR_ERR_OVERFLOW;
    }
    return set_capacity(vec, next_capacity(vec->cap, required));
}

VectorError vector_init(Vector *vec, size_t elem_size, size_t initial_cap) {
    return vector_init_with_allocator(vec, heap_allocator(), elem_size, initial_cap);
}

VectorError vector_init_with_allocator(Vector *vec, Allocator allocator, size_t elem_size,
                                       size_t initial_cap) {
    if (vec == nullptr || allocator.vtable == nullptr || elem_size == 0) {
        return VECTOR_ERR_INVALID;
    }

    *vec = (Vector){.elem_size = elem_size, .allocator = allocator};

    if (initial_cap == 0) {
        return VECTOR_OK;
    }

    size_t bytes;
    if (ckd_mul(&bytes, initial_cap, elem_size)) {
        return VECTOR_ERR_OVERFLOW;
    }

    unsigned char *data = allocator_alloc(allocator, bytes, BUFFER_ALIGN);
    if (data == nullptr) {
        return VECTOR_ERR_NOMEM;
    }

    vec->data = data;
    vec->cap = initial_cap;
    return VECTOR_OK;
}

void vector_free(Vector *vec) {
    if (vec == nullptr) {
        return;
    }
    if (vec->data != nullptr) {
        allocator_free(vec->allocator, vec->data, vec->cap * vec->elem_size, BUFFER_ALIGN);
    }
    *vec = (Vector){};
}

VectorError vector_reserve(Vector *vec, size_t min_cap) {
    if (vec == nullptr || vec->elem_size == 0) {
        return VECTOR_ERR_INVALID;
    }
    if (min_cap <= vec->cap) {
        return VECTOR_OK;
    }
    return set_capacity(vec, min_cap);
}

VectorError vector_push(Vector *vec, const void *elem) {
    if (vec == nullptr || vec->elem_size == 0 || elem == nullptr) {
        return VECTOR_ERR_INVALID;
    }

    VectorError err = grow_for_one(vec);
    if (err != VECTOR_OK) {
        return err;
    }

    // len < cap なので、len * elem_size は確保済みのバイト数より小さく溢れない。
    memcpy(element_ptr(vec, vec->len), elem, vec->elem_size);
    vec->len++;
    return VECTOR_OK;
}

VectorError vector_get(const Vector *vec, size_t i, void *out) {
    if (vec == nullptr || out == nullptr) {
        return VECTOR_ERR_INVALID;
    }
    if (i >= vec->len) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }
    memcpy(out, element_ptr(vec, i), vec->elem_size);
    return VECTOR_OK;
}

VectorError vector_set(Vector *vec, size_t i, const void *elem) {
    if (vec == nullptr || elem == nullptr) {
        return VECTOR_ERR_INVALID;
    }
    if (i >= vec->len) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }
    memcpy(element_ptr(vec, i), elem, vec->elem_size);
    return VECTOR_OK;
}

void *vector_at(Vector *vec, size_t i) {
    if (vec == nullptr || i >= vec->len) {
        return nullptr;
    }
    return element_ptr(vec, i);
}

VectorError vector_pop(Vector *vec, void *out) {
    if (vec == nullptr) {
        return VECTOR_ERR_INVALID;
    }
    if (vec->len == 0) {
        return VECTOR_ERR_EMPTY;
    }
    vec->len--;
    if (out != nullptr) {
        memcpy(out, element_ptr(vec, vec->len), vec->elem_size);
    }
    return VECTOR_OK;
}

VectorError vector_insert(Vector *vec, size_t i, const void *elem) {
    if (vec == nullptr || vec->elem_size == 0 || elem == nullptr) {
        return VECTOR_ERR_INVALID;
    }
    if (i > vec->len) { // i == len は末尾への追加として許す
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }

    VectorError err = grow_for_one(vec);
    if (err != VECTOR_OK) {
        return err;
    }

    // [i, len) を [i + 1, len + 1) へずらす。移動元と移動先が重なるので memmove。
    memmove(element_ptr(vec, i + 1), element_ptr(vec, i), (vec->len - i) * vec->elem_size);
    memcpy(element_ptr(vec, i), elem, vec->elem_size);
    vec->len++;
    return VECTOR_OK;
}

VectorError vector_remove(Vector *vec, size_t i, void *out) {
    if (vec == nullptr) {
        return VECTOR_ERR_INVALID;
    }
    if (i >= vec->len) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }

    if (out != nullptr) {
        memcpy(out, element_ptr(vec, i), vec->elem_size);
    }
    // [i + 1, len) を [i, len - 1) へ詰める。こちらも重なるので memmove。
    memmove(element_ptr(vec, i), element_ptr(vec, i + 1), (vec->len - i - 1) * vec->elem_size);
    vec->len--;
    return VECTOR_OK;
}

VectorError vector_swap_remove(Vector *vec, size_t i, void *out) {
    if (vec == nullptr) {
        return VECTOR_ERR_INVALID;
    }
    if (i >= vec->len) {
        return VECTOR_ERR_OUT_OF_BOUNDS;
    }

    if (out != nullptr) {
        memcpy(out, element_ptr(vec, i), vec->elem_size);
    }
    size_t last = vec->len - 1;
    if (i != last) { // i == last のとき memcpy の移動元と移動先が同じになり未定義動作
        memcpy(element_ptr(vec, i), element_ptr(vec, last), vec->elem_size);
    }
    vec->len--;
    return VECTOR_OK;
}

void vector_clear(Vector *vec) {
    if (vec == nullptr) {
        return;
    }
    vec->len = 0;
}

VectorError vector_shrink_to_fit(Vector *vec) {
    if (vec == nullptr || vec->elem_size == 0) {
        return VECTOR_ERR_INVALID;
    }
    if (vec->len == vec->cap) {
        return VECTOR_OK;
    }
    if (vec->len == 0) {
        // 大きさ 0 への realloc はできないので、明示的に解放する
        allocator_free(vec->allocator, vec->data, vec->cap * vec->elem_size, BUFFER_ALIGN);
        vec->data = nullptr;
        vec->cap = 0;
        return VECTOR_OK;
    }
    return set_capacity(vec, vec->len);
}

#ifdef CUNO_TEST
#include <cuno/test.h>

cuno_test("next capacity starts at minimum") {
    cuno_check_eq(next_capacity(0, 1), MIN_CAPACITY);
    cuno_check_eq(next_capacity(1, 2), MIN_CAPACITY);
}

cuno_test("next capacity doubles") {
    cuno_check_eq(next_capacity(4, 5), 8);
    cuno_check_eq(next_capacity(8, 9), 16);
}

cuno_test("next capacity uses required when doubling is not enough") {
    cuno_check_eq(next_capacity(4, 100), 100);
}

cuno_test("next capacity saturates instead of overflowing") {
    size_t half = SIZE_MAX / 2 + 1;
    cuno_check_eq(next_capacity(half, half + 1), SIZE_MAX);
}
#endif
