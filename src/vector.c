#include <vector/vector.h>

#include <stdckdint.h>
#include <stdlib.h>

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
