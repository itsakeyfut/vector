#ifndef VECTOR_VECTOR_H
#define VECTOR_VECTOR_H

#include <stddef.h>

#include <allocator/allocator.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum VectorError {
    VECTOR_OK = 0,
    // malloc / realloc が失敗したとき
    VECTOR_ERR_NOMEM,
    // サイズ計算が size_t に収まらないとき
    VECTOR_ERR_OVERFLOW,
    // 引数が不正（nullptr、elem_size == 0 など）
    VECTOR_ERR_INVALID,
    // 添字が範囲外のとき（i >= len）
    VECTOR_ERR_OUT_OF_BOUNDS,
    // 空の配列から取り出そうとしたとき
    VECTOR_ERR_EMPTY,
} VectorError;

typedef struct Vector {
    // 要素の格納領域（バイト単位で扱う）
    unsigned char *data;
    // 使用中の要素数
    size_t len;
    // 確保済みの要素数
    size_t cap;
    // 1要素あたりのバイト数
    size_t elem_size;
    // バッファの確保に使うアロケータ
    Allocator allocator;
} Vector;

// 配列を初期化する。initial_cap == 0 ならメモリは確保しない。
// 失敗した場合も *vec は空の状態になっているので、vector_free() で解放できる。
[[nodiscard]] VECTOR_API VectorError vector_init(Vector *vec, size_t elem_size, size_t initial_cap);

// vector_init と同じだが、バッファの確保に allocator を使う。vector_init は heap_allocator()
// を使う。
[[nodiscard]] VECTOR_API VectorError vector_init_with_allocator(Vector *vec, Allocator allocator,
                                                                size_t elem_size,
                                                                size_t initial_cap);

// 容量を少なくとも min_cap 要素分にする。すでに足りていれば何もしない。
// 失敗した場合、*vec は変更されない。
[[nodiscard]] VECTOR_API VectorError vector_reserve(Vector *vec, size_t min_cap);

// elem が指す elem_size バイトを末尾にコピーする。容量が足りなければ拡張する。
// elem は vec 自身のバッファ内を指してはならない（拡張で無効になりうるため）。
// 失敗した場合、*vec は変更されない。
[[nodiscard]] VECTOR_API VectorError vector_push(Vector *vec, const void *elem);

// i 番目の要素を out にコピーする。i >= len なら VECTOR_ERR_OUT_OF_BOUNDS。
// 失敗した場合、*out は変更されない。
[[nodiscard]] VECTOR_API VectorError vector_get(const Vector *vec, size_t i, void *out);

// i 番目の要素を elem の内容で上書きする。i >= len なら VECTOR_ERR_OUT_OF_BOUNDS。
// elem は vec 自身のバッファ内を指してはならない。
[[nodiscard]] VECTOR_API VectorError vector_set(Vector *vec, size_t i, const void *elem);

// i 番目の要素のポインタを返す。i >= len なら nullptr。
// 返したポインタは、容量が変わる操作（push / reserve など）で無効になる。
[[nodiscard]] VECTOR_API void *vector_at(Vector *vec, size_t i);

// 末尾の要素を取り除き、out が nullptr でなければそこにコピーする。
// 空なら VECTOR_ERR_EMPTY。容量は変えない。
[[nodiscard]] VECTOR_API VectorError vector_pop(Vector *vec, void *out);

// i 番目の位置に elem を挿入し、i 以降の要素を 1 つ後ろずらす。O(len - i)。
// i == len なら末尾への追加と同じ。i > len なら VECTOR_ERR_OUT_OF_BOUNDS。
// elem は vec 自身のバッファ内を指してはならない。
// 失敗した場合、*vec は変更されない。
[[nodiscard]] VECTOR_API VectorError vector_insert(Vector *vec, size_t i, const void *elem);

// i 番目の要素を取り除き、後ろの要素を 1 つ前へ詰める。O(len - i)。
// out が nullptr でなければ、取り除いた要素をそこにコピーする。
// i >= len なら VECTOR_ERR_OUT_OF_BOUNDS。
[[nodiscard]] VECTOR_API VectorError vector_remove(Vector *vec, size_t i, void *out);

// i 番目の要素を取り除き、空いた位置に末尾の要素を返す。O(1) だが順序は保たれない。
// out と範囲外の扱いは vector_remove と同じ。
[[nodiscard]] VECTOR_API VectorError vector_swap_remove(Vector *vec, size_t i, void *out);

// 容量を len まで縮め、使っていないメモリを解放する。len == 0 ならバッファごと解放する。
// 失敗した場合、*vec は変更されない。
[[nodiscard]] VECTOR_API VectorError vector_shrink_to_fit(Vector *vec);

// すべての要素を取り除く（len = 0）。容量は保持し、メモリは解放しない。
VECTOR_API void vector_clear(Vector *vec);

// 確保したメモリを解放し、*vec を空の状態に戻す。何度呼んでも安全。
VECTOR_API void vector_free(Vector *vec);

#ifdef __cplusplus
}
#endif

#endif
