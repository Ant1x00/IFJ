follow(<program>) -> {$}
follow(<prolog>) -> {@main, def, EOF}
follow(<functions>) -> {EOF}
follow(<function>) -> {EOF, @main, def}

follow(<main>) -> {def}
follow(<main_eol>) -> {def}

follow(<params>) -> {)}
follow(<param>) -> {, , )}
follow(<param_rest>) -> {)}

follow(<type>) -> {=, ), ,}
follow(<ret_val>) -> {=}
follow(<term_or_calling>) -> {EOL, ;, DEDENT}
follow(<expr>) -> {then, do, EOL, ;, DEDENT}
follow(<ret_expr>) -> {; , EOL, DEDENT}

follow(<var>) -> {; , EOL, DEDENT}
follow(<val>) -> {; , EOL, DEDENT}
follow(<if>) -> {ID, var, val, if, while, return, NUM, DOUBLE, STRING, (, +, - , DEDENT}
follow(<while>) -> {ID, var, val, if, while, return, NUM, DOUBLE, STRING, (, +, - , DEDENT}
follow(<return>) -> {; , EOL, DEDENT}

follow(<stmt>) -> {DEDENT}
follow(<stmts>) -> {DEDENT}
follow(<stmts_else>) -> {DEDENT}
follow(<id_stmt>) -> {DEDENT, ;, EOL}

follow(<body>) -> {EOF, @main, def}
follow(<block>) -> {else, ID, var, val, if, while, return, NUM, DOUBLE, STRING, (, +, - , DEDENT, EOF, @main, def}

follow(<expr_no_id>) -> {DEDENT, ;, EOL}
follow(<expr_rest>) -> {EOL, ;, DEDENT}
