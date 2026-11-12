predict(<program>) -> {import}
predict(<prolog>) -> {import}

predict(<functions>) -> {@main, def}
predict(<functions>) -> {EOF}

predict(<function>) -> {@main, def, EOF}

predict(<main>) -> {@main, EOL}
predict(<main>) -> {def}
predict(<main_eol>) -> {EOL}
predict(<main_eol>) -> {def}

predict(<params>) -> {ID}
predict(<params>) -> {)}
predict(<param>) -> {ID}

predict(<param_rest>) -> {,}
predict(<param_rest>) -> {)}

predict(<type>) -> {Int}
predict(<type>) -> {Double}
predict(<type>) -> {String}
predict(<type>) -> {Unit}

predict(<ret_val>) -> {:}
predict(<ret_val>) -> {=}

predict(<term_or_calling>) -> {ID, NUM, DOUBLE, STRING, (, +, -}

predict(<ret_expr>) -> {ID, NUM, DOUBLE, STRING, (, +, -}
predict(<ret_expr>) -> {;, EOL, DEDENT}

predict(<var>) -> {var}
predict(<val>) -> {val}
predict(<if>) -> {if}
predict(<while>) -> {while}
predict(<return>) -> {return}

predict(<block>) -> {EOL}

predict(<stmts>) -> {;}
predict(<stmts>) -> {EOL}
predict(<stmts>) -> {DEDENT}

predict(<stmts_else>) -> {ID, var, val, if, while, return, ID, NUM, DOUBLE, STRING, (, +, -}
predict(<stmts_else>) -> {DEDENT}

predict(<stmt>) -> {ID}
predict(<stmt>) -> {var}
predict(<stmt>) -> {val}
predict(<stmt>) -> {if}
predict(<stmt>) -> {while}
predict(<stmt>) -> {return}
predict(<stmt>) -> {NUM, DOUBLE, STRING, (, +, -}

predict(<id_stmt>) -> {=}
predict(<id_stmt>) -> {+, -, *, /, <, <=, >, >=, ==, !=, (, ;, EOL, DEDENT}

predict(<body>) -> {EOL}
predict(<body>) -> {ID, NUM, DOUBLE, STRING, (, +, -}