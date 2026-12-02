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