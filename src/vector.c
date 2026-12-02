#include <vector/vector.h>

#include <stdckdint.h>
#include <stdlib.h>

static VectorError set_capacity(Vector *vec, size_t new_cap) {
    size_t bytes;
    if (ckd_mul(&bytes, new_cap, vec->elem_size)) {
        return VECTOR_ERR_OVERFLOW;
    }

    // realloc の結果は一時変数で受ける。失敗時は元のバッファが残っている。
    unsigned char *data = realloc(vec->data, bytes);
    if (data == nullptr) {
        return VECTOR_ERR_NOMEM;
    }
    vec->data = data;
    vec->cap = new_cap;
    return VECTOR_OK;
}

VectorError vector_init(Vector *vec, size_t elem_size, size_t initial_cap) {
    if (vec == nullptr || elem_size == 0) {
        return VECTOR_ERR_INVALID;
    }

    *vec = (Vector){ .elem_size = elem_size };

    if (initial_cap == 0) {
        return VECTOR_OK;
    }

    size_t bytes;
    if (ckd_mul(&bytes, initial_cap, elem_size)) {
        return VECTOR_ERR_OVERFLOW;
    }

    unsigned char *data = malloc(bytes);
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
    free(vec->data);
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