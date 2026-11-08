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

// ---TO DO---
<var> -> var ID [<ret_val>] = <term_or_calling> EOL

<body> -> <expr_or_call> 
<body>