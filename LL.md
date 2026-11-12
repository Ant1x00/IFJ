# LL(1) Matica prechodu

## Pravidlá gramatiky

1. `<program> -> <prolog> <functions> EOF`
2. `<prolog> -> import ID . * EOL`
3. `<functions> -> <function> <functions>`
4. `<functions> -> ε`
5. `<function> -> <main> def ID(<params>) <ret_val> = <body>`
6. `<main> -> @main <main_eol>`
7. `<main> -> ε`
8. `<main_eol> -> EOL`
9. `<main_eol> -> ε`
10. `<params> -> <param> <param_rest>`
11. `<params> -> ε`
12. `<param> -> ID : <type>`
13. `<param_rest> -> , <param> <param_rest>`
14. `<param_rest> -> ε`
15. `<type> -> Int`
16. `<type> -> Double`
17. `<type> -> String`
18. `<type> -> Unit`
19. `<ret_val> -> : <type>`
20. `<ret_val> -> ε`
21. `<term_or_calling> -> <expr>`
22. `<ret_expr> -> <term_or_calling>`
23. `<ret_expr> -> ε`
24. `<var> -> var ID <ret_val> = <term_or_calling>`
25. `<val> -> val ID <ret_val> = <term_or_calling>`
26. `<if> -> if <expr> then <block> else <block>`
27. `<while> -> while <expr> do <block>`
28. `<return> -> return <ret_expr>`
29. `<block> -> EOL INDENT <stmt> DEDENT`
30. `<stmts> -> ; <stmts_else>`
31. `<stmts> -> EOL <stmts_else>`
32. `<stmts> -> ε`
33. `<stmts_else> -> <stmt>`
34. `<stmts_else> -> ε`
35. `<stmt> -> ID <id_stmt> <stmts>`
36. `<stmt> -> <var> <stmts>`
37. `<stmt> -> <val> <stmts>`
38. `<stmt> -> <if> <stmts_else>`
39. `<stmt> -> <while> <stmts_else>`
40. `<stmt> -> <return> <stmts>`
41. `<stmt> -> <expr_no_id> <stmts>`
42. `<id_stmt> -> = <term_or_calling>`
43. `<id_stmt> -> <expr_rest>`
44. `<body> -> <block>`
45. `<body> -> <term_or_calling> EOL`

## Matica

| Neterminál | import | @main | def | ID | , | ) | Int | Double | String | Unit | : | = | var | val | if | while | return | EOL | ; | DEDENT | LITERAL<br>`(NUM, DOUBLE, STRING)` | PREFIX<br>`((, +, -)` | BIN OP / DELIM<br>`(*, /, <, <=, >, >=, ==, !=)` | EOF |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **`<program>`** | 1 | | | | | | | | | | | | | | | | | | | | | | | |
| **`<prolog>`** | 2 | | | | | | | | | | | | | | | | | | | | | | | |
| **`<functions>`** | | 3 | 3 | | | | | | | | | | | | | | | | | | | | | 4 |
| **`<function>`** | | 5 | 5 | | | | | | | | | | | | | | | | | | | | | |
| **`<main>`** | | 6 | 7 | | | | | | | | | | | | | | | | | | | | | |
| **`<main_eol>`** | | | 9 | | | | | | | | | | | | | | | 8 | | | | | | |
| **`<params>`** | | | | 10 | | 11 | | | | | | | | | | | | | | | | | | |
| **`<param>`** | | | | 12 | | | | | | | | | | | | | | | | | | | | |
| **`<param_rest>`** | | | | | 13 | 14 | | | | | | | | | | | | | | | | | | |
| **`<type>`** | | | | | | | 15 | 16 | 17 | 18 | | | | | | | | | | | | | | |
| **`<ret_val>`** | | | | | | | | | | | 19 | 20 | | | | | | | | | | | | |
| **`<term_or_calling>`** | | | | 21 | | | | | | | | | | | | | | | | | 21 | 21 | | |
| **`<ret_expr>`** | | | | 22 | | | | | | | | | | | | | | 23 | 23 | 23 | 22 | 22 | | |
| **`<var>`** | | | | | | | | | | | | | 24 | | | | | | | | | | | |
| **`<val>`** | | | | | | | | | | | | | | 25 | | | | | | | | | | |
| **`<if>`** | | | | | | | | | | | | | | | 26 | | | | | | | | | |
| **`<while>`** | | | | | | | | | | | | | | | | 27 | | | | | | | | |
| **`<return>`** | | | | | | | | | | | | | | | | | 28 | | | | | | | |
| **`<block>`** | | | | | | | | | | | | | | | | | | 29 | | | | | | |
| **`<stmts>`** | | | | | | | | | | | | | | | | | | 31 | 30 | 32 | | | | |
| **`<stmts_else>`** | | | | 33 | | | | | | | | | 33 | 33 | 33 | 33 | 33 | | | 34 | 33 | 33 | | |
| **`<stmt>`** | | | | 35 | | | | | | | | | 36 | 37 | 38 | 39 | 40 | | | | 41 | 41 | | |
| **`<id_stmt>`** | | | | | | | | | | | | 42 | | | | | | 43 | 43 | 43 | | 43 | 43 | |
| **`<body>`** | | | | 45 | | | | | | | | | | | | | | 44 | | | 45 | 45 | | |