first(<program>) -> {import}
first(<prolog>) -> {import}
first(<functions>) -> {@main, def, eps}
first(<function>) -> {@main, def}
first(<main>) -> {@main, eps}
first(<main_eol>) -> {EOL, eps}

first(<params>) -> {eps, ID}
first(<param>) -> {ID}

first(<param_rest>) -> {, , eps}
first(<type>) -> {Int, Double, String, Unit}

first(<ret_val>) -> {: , eps}
first(<expr>) -> {ID, NUM, DOUBLE, STRING, (, +, -}
first(<term_or_calling>) -> {ID, NUM, DOUBLE, STRING, (, +, -}

first(<var>) -> {var}
first(<val>) -> {val}
first(<if>) -> {if}
first(<while>) -> {while}
first(<return>) -> {return}

first(<block>) -> {EOL}

first(<stmts>) -> {; , EOL , eps}
first(<stmt>) -> {ID, var, val, if, while, return, ID, NUM, DOUBLE, STRING, (, +, -}
first(<stmts_else>) -> {eps, ID, var, val, if, while, return, ID, NUM, DOUBLE, STRING, (, +, -}

first(<body>) -> {EOL, ID, NUM, DOUBLE, STRING, (, +, -}