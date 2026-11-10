<program> -> <prolog> <functions> EOF 
<prolog> -> import ID . * EOL

<functions> -> <function> <functions>
<functions> -> ε

<function> -> <main> def ID(<params>) <ret_val> = <body>

<main> -> @main <main_eol>
<main> -> ε
<main_eol> -> EOL
<main_eol> -> ε

<params> -> <param> <param_rest>
<params> -> ε
<param> -> ID : <type>

<param_rest> -> , <param> <param_rest>
<param_rest> -> ε

<type> -> Int
<type> -> Double
<type> -> String
<type> -> Unit

<ret_val> -> : <type>
<ret_val> -> ε

<term_or_calling> -> <expr>

<var> -> var ID <ret_val> = <term_or_calling> 
<val> -> val ID <ret_val> = <term_or_calling> 

<if> -> if <expr> then <block> else <block> 
<while> -> <expr> do <block>
<return> -> <term_or_calling>

<block> -> EOL INDENT <stmts> DEDENT 

<stmts> -> <stmt> <stmts> 
<stmts> -> ; <stmts_else>
<stmts> -> EOL <stmts_else>
<stmts> -> ε

<stmts_else> -> <stmt> <stmts>
<stmts_else> -> ε

<stmt> -> ID = <term_or_calling>
<stmt> -> <var>
<stmt> -> <val>
<stmt> -> <if>
<stmt> -> <while>
<stmt> -> <return>
<stmt> -> <term_or_calling>

<body> -> <block>
<body> -> <term_or_calling>