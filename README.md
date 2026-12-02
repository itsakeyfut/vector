# Vector（動的配列）の自作

## 使用技術
- C23
- Clang
- [cuno](https://github.com/itsakeyfut/cuno)

## Cuno の改善点

### cuno_testのテスト名が白色でちょっと見づらい
例えば、Zig だと文字列でテスト名・テスト内容を記述できる。

```zig
test "vector_push_elem_with_no_memory" {
    ...
}
```

つまり、テスト名でなくても、テストの内容を自由な文字列で記述できるため見やすい

### cuno lint --fix が動作しなかった

C23 で memcpy の使用は非推奨のため、静的解析は警告を出す。
cuno lint --fix でmemcpy ではなく memcpy_s に修正する処理が走ればいいのだが、現状の cuno は何も起きない。