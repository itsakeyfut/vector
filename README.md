# Vector（動的配列）の自作

## 使用技術
- C23
- Clang
- [cuno](https://github.com/itsakeyfut/cuno)

## Cuno の改善点

### cuno_testのテスト名が白色でちょっと見づらい
例えば、Zig だと文字列でテスト名・テスト内容を記述できる。

```zig
test "vector push elem with no memory" {
    ...
}
```

Zig だとテスト名でなくても、テストの内容を自由な文字で記述ができる。
一方で、cuno だとアンダースコアを付ける必要がある。

```c
cuno_test(vector_push_elem_with_no_memory) {
    ...
}
```

テスト名が白文字になるので、他の構文でも白文字になる場合があり、絶妙に見づらい。
文字列にすれば橙色になるし、自由な文字列を使えるので見やすくなる。

expected:
```c
cuno_test("vector push elem with no memory 🧠") {
    ...
}
```

### cuno lint --fix が動作しなかった

C23 で memcpy の使用は非推奨のため、静的解析は警告を出す。
cuno lint --fix でmemcpy ではなく memcpy_s に修正する処理が走ればいいのだが、現状の cuno は何も起きない。

### cuno test の失敗ケースが赤文字にならない

```
$ cuno test
   Compiling vector v0.1.0 (clang 22.1.8)
    Finished `dev` profile [unoptimized + debuginfo] in 0.32s
     Running `target\debug\test\vector\bin\vector.exe`

running 4 tests
test next_capacity_starts_at_minimum ... ok
test next_capacity_doubles ... ok
test next_capacity_uses_required_when_doubling_is_not_enough ... ok
test next_capacity_saturates_instead_of_overflowing ... ok

test result: ok. 4 passed; 0 failed; 0 skipped; finished in 0.04s
     Running `target\debug\test\vector\bin\tests-vector.exe`

running 30 tests
test init_with_zero_capacity_allocates_nothing ... ok
test init_with_capacity_allocates ... ok
test push_grows_capacity_by_doubling ... ok
test init_detects_overflow ... ok
test init_rejects_invalid_arguments ... ok
test reserve_overflow_leaves_vector_unchanged ... ok
test reserve_smaller_than_capacity_does_nothing ... ok
test push_rejects_invalid_arguments ... ok
test get_rejects_invalid_arguments ... ok
test free_twice_is_safe ... ok
test reserve_grows_to_exact_capacity ... ok
test get_rejects_index_at_len ... ok
test push_copies_structs ... ok
test push_within_capacity_keeps_buffer ... ok
test pop_removes_last_element ... ok
test push_appends_in_order ... ok
test insert_in_middle ... ok
test reserve_keeps_existing_elements ... ok
test set_rejects_index_at_len ... ok
test get_copies_element ... ok
test set_overwrites_element ... ok
test at_points_into_the_buffer ... ok
test insert_at_len_appends ... ok
test insert_grows_when_full ... ok
test at_returns_null_out_of_bounds ... ok
test insert_at_front_shifts_elements ... FAILED
test pop_empty_returns_error ... ok
test pop_with_null_out_discards ... ok
test insert_past_len_is_rejected ... ok
test insert_into_empty_vector ... FAILED

failures:
---- insert_at_front_shifts_elements ----
tests/vector.c:304: eq(out, expected[i]) failed
  left:  3866727
  right: 2
---- insert_into_empty_vector ----
the test ended without reporting a result (exit code 0xC0000005)

test result: FAILED. 28 passed; 2 failed; 0 skipped; finished in 0.20s
```

### cuno_test の書き方がくどい気がする

`#include <cuno/test.h>` で cuno をインクルードしているのに、`cuno_test()` や `cuno_check_eq` と cuno_ を付けるのがくどい

```c
cuno_test(clear_keeps_capacity) {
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
```

expected:
```c
test("clear keeps capacity") {
    Vector vec;
    make_ints(&vec, 5);
    size_t cap = vec.cap;
    const unsigned char *before = vec.data;

    vector_clear(&vec);
    check_eq(vec.len, 0);
    check_eq(vec.cap, cap);
    check_eq(vec.data, before);

    int value = 7;
    require_eq(vector_push(&vec, &value), VECTOR_OK);
    check_eq(vec.data, before);
    CHECK_INTS(&vec, 7);
    vector_free(&vec);
}
```