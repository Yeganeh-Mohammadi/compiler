# گرامر Minor-B (EBNF)

منبع: اسلایدهای پیوست ب (B-Minor). نمادگذاری:

- `"xxx"` = توکن ثابت (کلمهٔ کلیدی، عملگر یا جداکننده)؛ `IDENT`، `INT`، `CHAR`، `STRING`، `BOOL` = دستهٔ توکن
- `{ X }` = صفر یا چند بار تکرار، `[ X ]` = اختیاری، `|` = انتخاب، `( )` = گروه‌بندی

## گرامر

```ebnf
program     ::= { declaration } EOF

declaration ::= IDENT ":" ( function_rest | var_rest )

(* ---------- متغیر و نوع ---------- *)
var_rest    ::= type [ "=" initializer ] ";"
initializer ::= expr | "{" expr { "," expr } "}"
type        ::= "integer" | "boolean" | "char" | "string"
              | "array" "[" [ expr ] "]" type

(* ---------- تابع ---------- *)
function_rest ::= "function" return_type "(" [ params ] ")" ( ";" | "=" block )
return_type   ::= "void" | type
params        ::= param { "," param }
param         ::= IDENT ":" type

(* ---------- دستورها ---------- *)
block       ::= "{" { statement } "}"
statement   ::= block
              | if_stmt | for_stmt | return_stmt | print_stmt
              | IDENT ":" var_rest            (* اعلان محلی *)
              | expr ";"
if_stmt     ::= "if" "(" expr ")" statement [ "else" statement ]
for_stmt    ::= "for" "(" [ expr ] ";" [ expr ] ";" [ expr ] ")" statement
return_stmt ::= "return" [ expr ] ";"
print_stmt  ::= "print" [ expr_list ] ";"
expr_list   ::= expr { "," expr }

(* ---------- عبارت‌ها (از پایین‌ترین به بالاترین اولویت) ---------- *)
expr        ::= assignment
assignment  ::= logic_or [ "=" assignment ]                  (* راست‌شرکت‌پذیر *)
logic_or    ::= logic_and { "||" logic_and }
logic_and   ::= comparison { "&&" comparison }
comparison  ::= additive { ( "<" | "<=" | ">" | ">=" | "==" | "!=" ) additive }
additive    ::= multiplicative { ( "+" | "-" ) multiplicative }
multiplicative ::= power { ( "*" | "/" | "%" ) power }
power       ::= unary [ "^" power ]                          (* راست‌شرکت‌پذیر *)
unary       ::= ( "-" | "!" ) unary | postfix
postfix     ::= primary { "++" | "--" | "[" expr "]" | "(" [ expr_list ] ")" }
primary     ::= IDENT | INT | CHAR | STRING | BOOL | "(" expr ")"
```

## نکات طراحی

- **بازگشت چپ ندارد:** همهٔ عملگرهای دوتایی چپ‌شرکت‌پذیر با تکرار `{ }` نوشته شده‌اند،
  نه با قاعدهٔ بازگشتی چپ مثل `additive ::= additive "+" multiplicative`. دو عملگر راست‌شرکت‌پذیر
  (`=` و `^`) بازگشت راست دارند که برای recursive descent مشکلی ندارد.
- **اولویت‌ها** مطابق جدول اسلاید (C-like): فراخوانی و اندیس و `++ --` پسوندی، بعد `- !` یکانی،
  بعد `^`، بعد `* / %`، `+ -`، مقایسه‌ها، `&& ||` و در آخر `=`. چون اسلاید `&&` و `||` را یک ردیف
  نوشته ولی متن می‌گوید «مشابه C»، آن‌ها را مثل C دو سطح گرفته‌ام (`&&` بالاتر). **این را با تدریسیار تأیید کنید.**
- **ساختارهای غایب عمداً:** `while`، `do-while` و `switch` در زبان نیستند (اسلاید ۱۸). `while` فقط
  کلمهٔ رزرو است. توابع تو در تو مجاز نیستند چون `function_rest` فقط در سطح `program` می‌آید.
- **اعلان محلی:** داخل تابع، `IDENT ":"` اعلان است و `IDENT` دیگر شروع عبارت. این تنها نقطه‌ای است
  که به lookahead دو توکنی نیاز دارد (LL(2) محلی).
- **`main`:** بررسی وجود `main` کار تحلیل معنایی است، نه گرامر.
- **مقدار اولیهٔ سراسری‌ها ثابت است** و آرایه‌ها فقط با `{...}` مقداردهی می‌شوند؛ ثابت بودن را فاز معنایی چک می‌کند.

## FIRST و FOLLOW (غیرپایانه‌های کلیدی)

| غیرپایانه | FIRST | FOLLOW |
|---|---|---|
| program | IDENT، EOF | EOF |
| declaration | IDENT | IDENT، EOF |
| type | `integer boolean char string array` | `=` `;` `,` `)` |
| statement | `{` `if` `for` `return` `print` IDENT `-` `!` INT CHAR STRING BOOL `(` | FIRST(statement) ∪ `}` ∪ `else` |
| expr | `-` `!` IDENT INT CHAR STRING BOOL `(` | `;` `)` `,` `]` `}` |
| primary | IDENT INT CHAR STRING BOOL `(` | عملگرها و FOLLOW(expr) |

## تعارض‌های LL و رفعشان

1. **else معلق (dangling else):** `else` هم در FIRST بخش اختیاری `if` است و هم در FOLLOW(statement).
   رفع: parser همیشه `else` را به نزدیک‌ترین `if` می‌چسباند (انتخاب حریصانه) که معنای استاندارد C است.
2. **IDENT در ابتدای statement:** هم اعلان محلی و هم عبارت با IDENT شروع می‌شوند. رفع: نگاه به توکن دوم؛
   اگر `:` بود اعلان است. بقیه‌جاها LL(1) کافی است.
3. **بازگشت چپ:** وجود ندارد (بالا توضیح داده شد).

بنابراین گرامر با روش **recursive descent (LL(1) به‌علاوهٔ یک lookahead محلی)** سازگار است.
