# Minor-B Front-End (Phase 1)

تحلیلگر لغوی، parser، AST و رنگ‌آمیز نحوی برای زبان Minor-B (C++17).

## ساخت و اجرا

```
cmake -S . -B build
cmake --build build
./build/lexer_tests            # تست‌های لکسر
./build/parser_tests           # تست‌های parser
./build/highlighter_tests      # تست‌های رنگ‌آمیزی
./build/minorb tests/valid/factorial.bm --ast
./build/minorb tests/valid/showcase.bm --highlight
./build/minorb tests/valid/showcase.bm --html -o out.html
```

## وضعیت

- [x] تحلیلگر لغوی + تست
- [x] گرامر EBNF
- [x] Parser و AST
- [x] بازیابی خطای نحوی
- [x] رنگ‌آمیزی (ANSI و HTML)

مستندات در پوشهٔ `docs/`.
