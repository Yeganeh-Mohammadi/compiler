# Minor-B Front-End (Phase 1)

تحلیلگر لغوی، parser، AST و رنگ‌آمیز نحوی برای زبان Minor-B (C++17).

## ساخت و اجرا

```
cmake -S . -B build
cmake --build build
./build/lexer_tests            # تست‌های واحد
./build/minorb tests/valid/factorial.bm
```

## وضعیت

- [x] تحلیلگر لغوی + تست
- [ ] گرامر EBNF
- [ ] Parser و AST
- [ ] بازیابی خطای نحوی
- [ ] رنگ‌آمیزی (ANSI و HTML)

مستندات در پوشهٔ `docs/`.
