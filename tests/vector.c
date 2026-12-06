/* An integration test: it uses the library as a package that depends on
 * it would, through its public header alone. */
#include <cuno/test.h>

#include <stdint.h>
#include <string.h>

#include <vector/vector.h>

cuno_test("init with zero capacity allocates nothing") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.len, 0);
    cuno_check_eq(vec.cap, 0);
    cuno_check_eq(vec.elem_size, sizeof(int));
    vector_free(&vec);
}

cuno_test("init with capacity allocates") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 8), VECTOR_OK);
    cuno_check_ne(vec.data, nullptr);
    cuno_check_eq(vec.len, 0);
    cuno_check_eq(vec.cap, 8);

    vector_free(&vec);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.cap, 0);
}

cuno_test("init rejects invalid arguments") {
    Vector vec;
    cuno_check_eq(vector_init(&vec, 0, 4), VECTOR_ERR_INVALID);
    cuno_check_eq(vector_init(nullptr, sizeof(int), 4), VECTOR_ERR_INVALID);
}

cuno_test("init detects overflow") {
    Vector vec;
    cuno_check_eq(vector_init(&vec, 2, SIZE_MAX), VECTOR_ERR_OVERFLOW);
    cuno_check_eq(vec.data, nullptr); // 失敗しても空の状態
    vector_free(&vec);
}

cuno_test("free twice is safe") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 4), VECTOR_OK);
    vector_free(&vec);
    vector_free(&vec); // 二重解放にならない
}

cuno_test("reserve grows to exact capacity") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    cuno_require_eq(vector_reserve(&vec, 10), VECTOR_OK);
    cuno_check_eq(vec.cap, 10);
    cuno_check_eq(vec.len, 0);
    cuno_check_ne(vec.data, nullptr);
    vector_free(&vec);
}

cuno_test("reserve smaller than capacity does nothing") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 8), VECTOR_OK);
    const unsigned char *before = vec.data;

    cuno_require_eq(vector_reserve(&vec, 4), VECTOR_OK);
    cuno_check_eq(vec.cap, 8);
    cuno_check_eq(vec.data, before);
    vector_free(&vec);
}

cuno_test("reserve overflow leaves vector unchanged") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(double), 0), VECTOR_OK);
    cuno_check_eq(vector_reserve(&vec, SIZE_MAX), VECTOR_ERR_OVERFLOW);
    cuno_check_eq(vec.data, nullptr);
    cuno_check_eq(vec.cap, 0);
    vector_free(&vec);
}

cuno_test("push appends in order") {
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

cuno_test("push grows capacity by doubling") {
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

cuno_test("push within capacity keeps buffer") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 8), VECTOR_OK);
    const unsigned char *before = vec.data;

    for (int i = 0; i < 8; i++) {
        cuno_require_eq(vector_push(&vec, &i), VECTOR_OK);
    }
    cuno_check_eq(vec.data, before); // 容量内なら再確保しない
    vector_free(&vec);
}

cuno_test("push copies structs") {
    typedef struct Point {
        int x;
        double y;
    } Point;

    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(Point), 0), VECTOR_OK);

    Point p = {.x = 1, .y = 2.5};
    cuno_require_eq(vector_push(&vec, &p), VECTOR_OK);
    p.x = 99; // 元を書き換えても、配列の中はコピーなので影響しない

    const Point *points = (const Point *)vec.data;
    cuno_check_eq(points[0].x, 1);
    cuno_check_approx(points[0].y, 2.5, 0.0);
    vector_free(&vec);
}

cuno_test("push rejects invalid arguments") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    int x = 1;
    cuno_check_eq(vector_push(nullptr, &x), VECTOR_ERR_INVALID);
    cuno_check_eq(vector_push(&vec, nullptr), VECTOR_ERR_INVALID);

    vector_free(&vec);
    cuno_check_eq(vector_push(&vec, &x), VECTOR_ERR_INVALID); // 解放後は使えない
}

cuno_test("reserve keeps existing elements") {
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

// 0, 1, ..., n-1 の int を持つ配列を作る
static void make_ints(Vector *vec, int n) {
    cuno_require_eq(vector_init(vec, sizeof(int), 0), VECTOR_OK);
    for (int i = 0; i < n; i++) {
        cuno_require_eq(vector_push(vec, &i), VECTOR_OK);
    }
}

cuno_test("get copies element") {
    Vector vec;
    make_ints(&vec, 3);

    int out = -1;
    cuno_require_eq(vector_get(&vec, 0, &out), VECTOR_OK);
    cuno_check_eq(out, 0);
    cuno_require_eq(vector_get(&vec, 2, &out), VECTOR_OK);
    cuno_check_eq(out, 2);
    vector_free(&vec);
}

cuno_test("get rejects index at len") {
    Vector vec;
    make_ints(&vec, 3);
    cuno_require_eq(vector_reserve(&vec, 10), VECTOR_OK); // cap は 10 でも

    int out = -1;
    cuno_check_eq(vector_get(&vec, 3, &out), VECTOR_ERR_OUT_OF_BOUNDS); // 境界は len で判定する
    cuno_check_eq(vector_get(&vec, SIZE_MAX, &out), VECTOR_ERR_OUT_OF_BOUNDS);
    cuno_check_eq(out, -1); // 失敗時は書き換えない
    vector_free(&vec);
}

cuno_test("get rejects invalid arguments") {
    Vector vec;
    make_ints(&vec, 1);
    int out;
    cuno_check_eq(vector_get(nullptr, 0, &out), VECTOR_ERR_INVALID);
    cuno_check_eq(vector_get(&vec, 0, nullptr), VECTOR_ERR_INVALID);
    vector_free(&vec);
}

cuno_test("set overwrites element") {
    Vector vec;
    make_ints(&vec, 3);

    int value = 42;
    cuno_require_eq(vector_set(&vec, 1, &value), VECTOR_OK);

    int out = -1;
    cuno_require_eq(vector_get(&vec, 1, &out), VECTOR_OK);
    cuno_check_eq(out, 42);
    cuno_check_eq(vec.len, 3); // 要素数は変わらない
    vector_free(&vec);
}

cuno_test("set rejects index at len") {
    Vector vec;
    make_ints(&vec, 3);
    int value = 42;
    cuno_check_eq(vector_set(&vec, 3, &value), VECTOR_ERR_OUT_OF_BOUNDS);
    cuno_check_eq(vector_set(&vec, 0, nullptr), VECTOR_ERR_INVALID);
    vector_free(&vec);
}

cuno_test("at points into the buffer") {
    Vector vec;
    make_ints(&vec, 3);

    int *p = vector_at(&vec, 2);
    cuno_require_ne(p, nullptr);
    cuno_check_eq(*p, 2);

    *p = 99; // ポインタ経由の書き込みは配列の中身を変える
    int out = -1;
    cuno_require_eq(vector_get(&vec, 2, &out), VECTOR_OK);
    cuno_check_eq(out, 99);
    vector_free(&vec);
}

cuno_test("at returns null out of bounds") {
    Vector vec;
    make_ints(&vec, 3);
    cuno_check_eq(vector_at(&vec, 3), nullptr);
    cuno_check_eq(vector_at(nullptr, 0), nullptr);
    vector_free(&vec);

    cuno_check_eq(vector_at(&vec, 0), nullptr); // 解放後は len == 0
}

cuno_test("pop removes last element") {
    Vector vec;
    make_ints(&vec, 3);
    size_t cap = vec.cap;

    int out = -1;
    cuno_require_eq(vector_pop(&vec, &out), VECTOR_OK);
    cuno_check_eq(out, 2);
    cuno_check_eq(vec.len, 2);
    cuno_check_eq(vec.cap, cap); // 容量は変えない

    cuno_require_eq(vector_pop(&vec, &out), VECTOR_OK);
    cuno_check_eq(out, 1);
    vector_free(&vec);
}

cuno_test("pop with null out discards") {
    Vector vec;
    make_ints(&vec, 2);
    cuno_require_eq(vector_pop(&vec, nullptr), VECTOR_OK);
    cuno_check_eq(vec.len, 1);
    vector_free(&vec);
}

cuno_test("pop empty returns error") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 4), VECTOR_OK);
    int out = -1;
    cuno_check_eq(vector_pop(&vec, &out), VECTOR_ERR_EMPTY);
    cuno_check_eq(out, -1);
    cuno_check_eq(vec.len, 0);
    cuno_check_eq(vector_pop(nullptr, &out), VECTOR_ERR_INVALID);
    vector_free(&vec);
}

// vec の中身が期待した int の並びと一致するか確かめる
static void check_ints_impl(const Vector *vec, const int *expected, size_t n) {
    cuno_require_eq(vec->len, n);
    for (size_t i = 0; i < n; i++) {
        int out = -1;
        cuno_require_eq(vector_get(vec, i, &out), VECTOR_OK);
        cuno_check_eq(out, expected[i]);
    }
}

// CHECK_INTS(&vec, 1, 2, 3) のように期待値を並べて書けるようにする
#define CHECK_INTS(vec, ...)                                                                       \
    check_ints_impl((vec), (const int[]){__VA_ARGS__},                                             \
                    sizeof((const int[]){__VA_ARGS__}) / sizeof(int))

cuno_test("insert at front shifts elements") {
    Vector vec;
    make_ints(&vec, 3);
    int value = 9;
    cuno_require_eq(vector_insert(&vec, 0, &value), VECTOR_OK);
    CHECK_INTS(&vec, 9, 0, 1, 2);
    vector_free(&vec);
}

cuno_test("insert in middle") {
    Vector vec;
    make_ints(&vec, 3);
    int value = 9;
    cuno_require_eq(vector_insert(&vec, 1, &value), VECTOR_OK);
    CHECK_INTS(&vec, 0, 9, 1, 2);
    vector_free(&vec);
}

cuno_test("insert at len appends") {
    Vector vec;
    make_ints(&vec, 3);
    int value = 9;
    cuno_require_eq(vector_insert(&vec, 3, &value), VECTOR_OK);
    CHECK_INTS(&vec, 0, 1, 2, 9);
    vector_free(&vec);
}

cuno_test("insert into empty vector") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    int value = 9;
    cuno_require_eq(vector_insert(&vec, 0, &value), VECTOR_OK);
    CHECK_INTS(&vec, 9);
    vector_free(&vec);
}

cuno_test("insert grows when full") {
    Vector vec;
    make_ints(&vec, 4);
    cuno_require_eq(vec.cap, 4); // ちょうど満杯

    int value = 9;
    cuno_require_eq(vector_insert(&vec, 2, &value), VECTOR_OK);
    cuno_check_eq(vec.cap, 8);
    CHECK_INTS(&vec, 0, 1, 9, 2, 3);
    vector_free(&vec);
}

cuno_test("insert past len is rejected") {
    Vector vec;
    make_ints(&vec, 3);
    int value = 9;
    cuno_check_eq(vector_insert(&vec, 4, &value), VECTOR_ERR_OUT_OF_BOUNDS);
    cuno_check_eq(vector_insert(&vec, 0, nullptr), VECTOR_ERR_INVALID);
    cuno_check_eq(vector_insert(nullptr, 0, &value), VECTOR_ERR_INVALID);
    CHECK_INTS(&vec, 0, 1, 2); // 変更されていない
    vector_free(&vec);
}

cuno_test("remove from middle closes gap") {
    Vector vec;
    make_ints(&vec, 5);
    int out = -1;
    cuno_require_eq(vector_remove(&vec, 1, &out), VECTOR_OK);
    cuno_check_eq(out, 1);
    CHECK_INTS(&vec, 0, 2, 3, 4);
    vector_free(&vec);
}

cuno_test("remove first and last") {
    Vector vec;
    make_ints(&vec, 4);
    cuno_require_eq(vector_remove(&vec, 0, nullptr), VECTOR_OK);
    CHECK_INTS(&vec, 1, 2, 3);
    cuno_require_eq(vector_remove(&vec, 2, nullptr), VECTOR_OK);
    CHECK_INTS(&vec, 1, 2);
    vector_free(&vec);
}

cuno_test("remove out of bounds is rejected") {
    Vector vec;
    make_ints(&vec, 3);
    int out = -1;
    cuno_check_eq(vector_remove(&vec, 3, &out), VECTOR_ERR_OUT_OF_BOUNDS);
    cuno_check_eq(out, -1);
    cuno_check_eq(vector_remove(nullptr, 0, &out), VECTOR_ERR_INVALID);
    CHECK_INTS(&vec, 0, 1, 2);
    vector_free(&vec);
}

cuno_test("swap remove moves last into hole") {
    Vector vec;
    make_ints(&vec, 5);
    int out = -1;
    cuno_require_eq(vector_swap_remove(&vec, 1, &out), VECTOR_OK);
    cuno_check_eq(out, 1);
    CHECK_INTS(&vec, 0, 4, 2, 3); // 順序は保たれない
    vector_free(&vec);
}

cuno_test("swap remove last element") {
    Vector vec;
    make_ints(&vec, 3);
    int out = -1;
    cuno_require_eq(vector_swap_remove(&vec, 2, &out), VECTOR_OK);
    cuno_check_eq(out, 2);
    CHECK_INTS(&vec, 0, 1);
    vector_free(&vec);
}

cuno_test("swap remove out of bounds is rejected") {
    Vector vec;
    make_ints(&vec, 3);
    cuno_check_eq(vector_swap_remove(&vec, 3, nullptr), VECTOR_ERR_OUT_OF_BOUNDS);
    cuno_check_eq(vector_swap_remove(nullptr, 0, nullptr), VECTOR_ERR_INVALID);
    CHECK_INTS(&vec, 0, 1, 2);
    vector_free(&vec);
}

cuno_test("clear keeps capacity") {
    Vector vec;
    make_ints(&vec, 5);
    size_t cap = vec.cap;
    const unsigned char *before = vec.data;

    vector_clear(&vec);
    cuno_check_eq(vec.len, 0);
    cuno_check_eq(vec.cap, cap);
    cuno_check_eq(vec.data, before);

    int value = 7; // 確保済みの領域を再利用する
    cuno_require_eq(vector_push(&vec, &value), VECTOR_OK);
    cuno_check_eq(vec.data, before);
    CHECK_INTS(&vec, 7);
    vector_free(&vec);
}

cuno_test("clear null is noop") {
    vector_clear(nullptr); // クラッシュしない
}

cuno_test("shrink to fit releases unused capacity") {
    Vector vec;
    make_ints(&vec, 5);
    cuno_require_eq(vec.cap, 8);

    cuno_require_eq(vector_shrink_to_fit(&vec), VECTOR_OK);
    cuno_check_eq(vec.cap, 5);
    CHECK_INTS(&vec, 0, 1, 2, 3, 4); // 中身は保たれる
    vector_free(&vec);
}

cuno_test("shrink to fit when full keeps buffer") {
    Vector vec;
    make_ints(&vec, 4);
    cuno_require_eq(vec.cap, 4);
    const unsigned char *before = vec.data;

    cuno_require_eq(vector_shrink_to_fit(&vec), VECTOR_OK);
    cuno_check_eq(vec.cap, 4);
    cuno_check_eq(vec.data, before); // 何もしない
    vector_free(&vec);
}

cuno_test("shrink to fit on empty frees buffer") {
    Vector vec;
    make_ints(&vec, 5);
    vector_clear(&vec);

    cuno_require_eq(vector_shrink_to_fit(&vec), VECTOR_OK);
    cuno_check_eq(vec.cap, 0);
    cuno_check_eq(vec.data, nullptr);

    int value = 7; // 解放後も、遅延確保と同じ状態なので使い続けられる
    cuno_require_eq(vector_push(&vec, &value), VECTOR_OK);
    CHECK_INTS(&vec, 7);
    vector_free(&vec);
}

cuno_test("shrink to fit rejects invalid arguments") {
    Vector vec;
    cuno_check_eq(vector_shrink_to_fit(nullptr), VECTOR_ERR_INVALID);
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    vector_free(&vec);
    cuno_check_eq(vector_shrink_to_fit(&vec), VECTOR_ERR_INVALID); // 解放後は使えない
}

cuno_test("works with one byte elements") {
    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(char), 0), VECTOR_OK);
    const char *text = "hello";
    for (const char *c = text; *c != '\0'; c++) {
        cuno_require_eq(vector_push(&vec, c), VECTOR_OK);
    }
    char x = 'X';
    cuno_require_eq(vector_insert(&vec, 2, &x), VECTOR_OK);

    char out = 0;
    cuno_require_eq(vector_get(&vec, 2, &out), VECTOR_OK);
    cuno_check_eq(out, 'X');
    cuno_require_eq(vector_get(&vec, 5, &out), VECTOR_OK);
    cuno_check_eq(out, 'o');
    vector_free(&vec);
}

cuno_test("works with odd sized elements") {
    // 3 バイトの要素：要素サイズが 2 の累乗やワード長でなくてもアドレス計算が正しいか
    typedef struct Rgb {
        unsigned char r, g, b;
    } Rgb;
    static_assert(sizeof(Rgb) == 3);

    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(Rgb), 0), VECTOR_OK);
    for (unsigned char i = 0; i < 10; i++) {
        Rgb c = {i, (unsigned char)(i + 100), (unsigned char)(i + 200)};
        cuno_require_eq(vector_push(&vec, &c), VECTOR_OK);
    }
    cuno_require_eq(vector_remove(&vec, 0, nullptr), VECTOR_OK);

    Rgb out;
    cuno_require_eq(vector_get(&vec, 8, &out), VECTOR_OK);
    cuno_check_eq(out.r, 9);
    cuno_check_eq(out.g, 109);
    cuno_check_eq(out.b, 209);
    vector_free(&vec);
}

// 決定的な疑似乱数（線形合同法）。テストの再現性のため、シードは固定する。
static uint32_t next_random(uint32_t *state) {
    *state = *state * 1664525u + 1013904223u; // 符号なしの溢れは定義された動作（剰余で折り返す）
    return *state >> 8;                       // 下位ビットは周期が短いので捨てる
}

cuno_test("random operations match reference model") {
    // 単純な固定長配列を「正解の模型」として、同じ操作を両方に加えて比べる
    enum { MODEL_CAP = 256, STEPS = 2000 };
    int model[MODEL_CAP];
    size_t model_len = 0;

    Vector vec;
    cuno_require_eq(vector_init(&vec, sizeof(int), 0), VECTOR_OK);
    uint32_t seed = 12345;

    for (int step = 0; step < STEPS; step++) {
        uint32_t r = next_random(&seed);
        int value = (int)(r % 1000);

        // 追加系を多めにして、配列が十分に伸びる（何度も再確保が起きる）ようにする
        switch (r % 8) {
        case 0:
        case 1:
        case 2: // push
            if (model_len < MODEL_CAP) {
                cuno_require_eq(vector_push(&vec, &value), VECTOR_OK);
                model[model_len++] = value;
            }
            break;
        case 3: // pop
            if (model_len > 0) {
                int out = -1;
                cuno_require_eq(vector_pop(&vec, &out), VECTOR_OK);
                cuno_require_eq(out, model[--model_len]);
            }
            break;
        case 4:
        case 5: { // insert（位置は [0, len]）
            if (model_len < MODEL_CAP) {
                size_t i = next_random(&seed) % (model_len + 1);
                cuno_require_eq(vector_insert(&vec, i, &value), VECTOR_OK);
                memmove(&model[i + 1], &model[i], (model_len - i) * sizeof(int));
                model[i] = value;
                model_len++;
            }
            break;
        }
        case 6: { // remove（位置は [0, len)）
            if (model_len > 0) {
                size_t i = next_random(&seed) % model_len;
                int out = -1;
                cuno_require_eq(vector_remove(&vec, i, &out), VECTOR_OK);
                cuno_require_eq(out, model[i]);
                memmove(&model[i], &model[i + 1], (model_len - i - 1) * sizeof(int));
                model_len--;
            }
            break;
        }
        case 7: { // swap_remove
            if (model_len > 0) {
                size_t i = next_random(&seed) % model_len;
                int out = -1;
                cuno_require_eq(vector_swap_remove(&vec, i, &out), VECTOR_OK);
                cuno_require_eq(out, model[i]);
                model[i] = model[model_len - 1];
                model_len--;
            }
            break;
        }
        default:
            break;
        }

        check_ints_impl(&vec, model, model_len);
    }
    vector_free(&vec);
}
