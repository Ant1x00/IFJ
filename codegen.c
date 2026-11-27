/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Generator of the target code IFJcode26 from AST.
 *
 * The program is printed to stdout in this order:
 *   1. header .IFJcode26, call of the main function and EXIT int@0,
 *   2. every user function (label $name),
 *   3. runtime helpers $$conv, $$add, $$div, $$neg.
 *
 * Calling convention (used by user functions, helpers and built-ins):
 *   - arguments are pushed to the data stack from left to right,
 *   - the called function creates its own local frame (LF) and pops
 *     the arguments into its parameters in reverse order,
 *   - every call leaves exactly ONE value on the data stack (the result;
 *     nil@nil for Unit), so a call can be used inside any expression.
 *
 * Expressions are evaluated on the data stack (PUSHS/POPS and stack
 * instructions ADDS, LTS, ...). Types are checked at run time with the
 * TYPE instruction inside the helpers (implicit Int -> Double conversion,
 * + for numbers or strings, integer or real division).
 *
 * Naming of labels: $name = user function, $$name = runtime helper,
 * %name<N> = jump label inside a function, made unique by labelCounter.
 *
 * Comments in this file were written with help of Claude (Anthropic),
 * prompt: "dopln komentare s popisom ku vsetkemu co som napisal"
 *
 * [AI-assisted] The code was written by the author in consultation with
 * Claude (Anthropic) about how to better write and generate the individual parts
 * (IFJcode26 instruction sequences), Claude also reviewed the written code.
 * Typical prompts: "vysvetli mi ako to lepe generovat, napisem to sam,nejsem jist",
 * "skontroluj co som napisal testmi, kde to spadlo a proc".
 *
 * @author xadamo04 Dmitrii Adamovich
 */

#include "codegen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "stdbool.h"

// Names already declared by DEFVAR in the current function,
// a variable must not be declared twice (error 52 in the interpreter)
static symTableS declared;
// Function being generated (needed by return to know its type)
static astNode *currentFunc;
// Counter for unique jump labels (%if_else1, %while_end2, ...)
static int labelCounter = 0;

static void genConst(astNode *lit);
static void genCall(astNode *call);
static void genStmt(astNode *stmt);
static void genBlock(astNode *block);
static void genFunction(astNode *func);
static void genExpr(astNode *expr);
static void genDefvars(astNode *block);
static void genPopParams(astNode *param);
static void genHelperConv(void);
static void genHelperAdd(void);
static void genHelperDiv(void);
static void genHelperNeg(void);
static void genBuiltins(void);
static void genBuiltinToStr(void);
static void genBuiltinOrd(void);
static void genBuiltinSubStr(void);

// Prints DEFVAR for a variable only the first time its name is seen
// in the current function (symTableInsert returns 0 for a new name)
static void genDefvar(const char *name) {
    if (symTableInsert(&declared, name, SYM_VAR, TYPE_UNKNOWN) == 0)
        printf("DEFVAR LF@%s\n", name);
}

// Generates one function: label, frame, declarations of all variables,
// parameters, body and return of the result on the data stack
static void genFunction(astNode *func) {
    currentFunc = func;
    printf("LABEL $%s\n", func->name);
    // new local frame for this call (recursion gets its own variables)
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    // All DEFVARs are at the start of the function, so a variable inside
    // a loop is not declared again in every iteration
    symTableInit(&declared);
    genDefvar("%tmp");      // helper variable for discarded values and conditions
    for(astNode *param = func->left; param != NULL; param = param->next) {
        genDefvar(param->name);
    }
    if(func->right != NULL && func->right->kind == AST_BLOCK) {
        genDefvars(func->right);
    }
    // arguments are on the stack, take them into parameters
    genPopParams(func->left);

    if(func->right != NULL && func->right->kind == AST_BLOCK) {
        genBlock(func->right);
    }
    symTableFree(&declared);

    if(func->right->kind != AST_BLOCK){
        // One-line body (def f(): Int = expr): the value of expr is the result
        genExpr(func->right);
        if(func->declType == TYPE_UNIT) {
            // explicit Unit always returns (), the value is discarded
            printf("POPS LF@%%tmp\n");
            printf("PUSHS nil@nil\n");
        }
    }else{
        // Block body: the implicit result is the value of the last statement,
        // if it is an expression (genStmt has stored that value to %tmp)
        astNode *lastStmt = func->right->left;
        while(lastStmt != NULL && lastStmt->next != NULL) {
            lastStmt = lastStmt->next;
        }
        if (func->declType != TYPE_UNIT && lastStmt != NULL && (lastStmt->kind == AST_LITERAL || lastStmt->kind == AST_ID || lastStmt->kind == AST_CALL || lastStmt->kind == AST_BINOP || lastStmt->kind == AST_UNOP)){
            printf("PUSHS LF@%%tmp\n");
        }else{
            // last statement is not an expression (or function is Unit) -> ()
            printf("PUSHS nil@nil\n");
        }
    }

    // back to the frame of the caller, result stays on the data stack
    printf("POPFRAME\n");
    printf("RETURN\n");
}

// Declares (DEFVAR) all var/val of a block, also in nested blocks
// of if (then + else) and while
static void genDefvars(astNode *block) {
    if (block == NULL)      // if without else has third == NULL
        return;
    for (astNode *stmt = block->left; stmt != NULL; stmt = stmt->next) {
        if (stmt->kind == AST_VAR || stmt->kind == AST_VAL) {
            genDefvar(stmt->name);
        }
        if (stmt->kind == AST_IF){
            genDefvars(stmt->right);
            genDefvars(stmt->third);
        }
        if (stmt->kind == AST_WHILE){
            genDefvars(stmt->right);
        }
    }
}

// Entry point of the generator, prints the whole program to stdout,
// returns 0 (errors are already found by parser and semantics)
int generate(astNode *program) {

    printf(".IFJcode26\n");
    // program starts here: call main, then end with code 0
    for (astNode *func = program->left; func != NULL; func = func->next) {
        if (func->isMain) {
            printf("CALL $%s\n", func->name);
            printf("EXIT int@0\n");
        }
    }
    // functions follow after EXIT, so they run only when called
    for (astNode *func = program->left; func != NULL; func = func->next) {
        genFunction(func);
    }
    // runtime helpers used by operators
    genHelperConv();
    genHelperAdd();
    genHelperDiv();
    genHelperNeg();
    genBuiltins();
    genBuiltinToStr();
    genBuiltinOrd();
    genBuiltinSubStr();
    return 0;
}

// Generates all statements of a block in order
static void genBlock(astNode *block) {
    for (astNode *stmt = block->left; stmt != NULL; stmt = stmt->next) {
        genStmt(stmt);
    }
}

// Generates one statement
static void genStmt(astNode *stmt) {
    switch (stmt->kind) {
        case AST_CALL:
            // call as a statement: its result is not used, store it to %tmp
            // (also keeps it as the possible implicit result of the function)
            genCall(stmt);
            printf("POPS LF@%%tmp\n");
            break;
        case AST_VAR:
        case AST_VAL:
        case AST_ASSIGN:
            // value is computed on the stack, then stored to the variable
            genExpr(stmt->left);
            printf("POPS LF@%s\n", stmt->name);
            break;
        case AST_LITERAL:
        case AST_ID:
        case AST_BINOP:
        case AST_UNOP:
            // expression as a statement: value goes to %tmp, it may be
            // the implicit result of the function (see genFunction)
            genExpr(stmt);
            printf("POPS LF@%%tmp\n");
            break;
        case AST_RETURN:
            if(stmt->left != NULL) {
                // return expr: the result is left on the stack
                genExpr(stmt->left);
                if( currentFunc->declType == TYPE_UNIT) {
                    // explicit Unit returns () whatever the expression is
                    printf("POPS LF@%%tmp\n");
                    printf("PUSHS nil@nil\n");
                }
            }else {
                // return without a value -> ()
                printf("PUSHS nil@nil\n");
            }
            // leave the function immediately
            printf("POPFRAME\n");
            printf("RETURN\n");
            break;
        case AST_IF: {
            // { } because a variable is declared after case
            // number is taken before nested blocks, they increase the counter
            int n = ++labelCounter;
            genExpr(stmt->left);                    // condition -> bool on stack
            printf("POPS LF@%%tmp\n");
            printf("JUMPIFEQ %%if_else%d LF@%%tmp bool@false\n", n);  // false -> else
            genBlock(stmt->right);                  // then branch
            printf("JUMP %%if_end%d\n", n);        // skip the else branch
            printf("LABEL %%if_else%d\n", n);
            if (stmt->third != NULL) {
                // else branch; else if is a block with one AST_IF inside
                genBlock(stmt->third);
            }
            printf("LABEL %%if_end%d\n", n);
            break;
        }
        case AST_WHILE: {
            int n = ++labelCounter;
            // condition is after the label -> checked before every iteration
            printf("LABEL %%while_start%d\n", n);
            genExpr(stmt->left);
            printf("POPS LF@%%tmp\n");
            printf("JUMPIFEQ %%while_end%d LF@%%tmp bool@false\n", n);  // false -> exit
            genBlock(stmt->right);                  // body
            printf("JUMP %%while_start%d\n", n);   // back to the condition
            printf("LABEL %%while_end%d\n", n);
            break;
        }
        default:
            break;

    }
}

// Generates a function call, the result is left on the data stack
static void genCall(astNode *call) {
    if (strcmp(call->name, "print") == 0) {
        // print is generated inline with WRITE
        int labals = ++labelCounter;
        genExpr(call->left);
        printf("POPS LF@%%tmp\n");
        // WRITE of nil prints an empty string, but Unit must print "()"
        printf("JUMPIFNEQ %%print_val%d LF@%%tmp nil@nil\n", labals);
        printf("WRITE string@()\n");
        printf("JUMP %%print_end%d\n", labals);
        printf("LABEL %%print_val%d\n", labals);
        printf("WRITE LF@%%tmp\n");
        printf("LABEL %%print_end%d\n", labals);
        // print returns Unit, like every call it leaves one value
        printf("PUSHS nil@nil\n");
    }
    else{
        // arguments from left to right, the function pops them itself
        for (astNode *arg = call->left; arg != NULL; arg = arg->next) {
            genExpr(arg);
        }
        printf("CALL $%s\n", call->name);
    }
}

// Prints a literal as an IFJcode26 constant (type@value), without newline
static void genConst(astNode *lit) {
    switch (lit->op) {
        case TOKEN_NUM:
            printf("int@%s", lit->name);
            break;
        case TOKEN_DOUBLE_NUM:
            // floats must be written in the hexadecimal format %a
            printf("float@%a", strtod(lit->name, NULL));
            break;
        case TOKEN_STRING:
            if(lit->name != NULL) {
                printf("string@");
                // white space, # and \ must be written as escape \xyz
                // (decimal code with 3 digits), other chars are printed as is
                for(const char *s = lit->name; *s != '\0'; s++) {
                    if (*s <= 32 || *s == 35 || *s == 92) {
                        printf("\\%03d", (unsigned char)*s);
                    } else {
                        putchar(*s);
                    }
                }
            } else {
                printf("string@");      // empty string ""
            }
            break;
        case TOKEN_TRUE:
            printf("bool@true");
            break;
        case TOKEN_FALSE:
            printf("bool@false");
            break;
        case TOKEN_UNIT:
            // value () of type Unit is represented by nil
            printf("nil@nil");
            break;
        default:
            fprintf(stderr, "Unknown literal type: %d\n", lit->op);
    }

}

// Generates an expression, its value is left on the data stack
static void genExpr(astNode *expr) {
    switch (expr->kind) {
        case AST_LITERAL:
            printf("PUSHS ");
            genConst(expr);
            printf("\n");
            break;
        case AST_ID:
            printf("PUSHS LF@%s\n", expr->name);
            break;
        case AST_CALL:
            genCall(expr);
            break;
        case AST_BINOP:
            if(expr->op == TOKEN_OR || expr->op == TOKEN_AND){
                // Short-circuit: if the left operand equals "stop"
                // (false for &&, true for ||), the result is already known,
                // the right operand is not evaluated and "stop" is the result.
                // Otherwise the result is the value of the right operand.
                int n = ++labelCounter;
                const char *stop = (expr->op == TOKEN_AND) ? "false" : "true";
                genExpr(expr->left);
                printf("POPS LF@%%tmp\n");
                printf("JUMPIFEQ %%sc_skip%d LF@%%tmp bool@%s\n", n, stop);
                genExpr(expr->right);
                printf("JUMP %%sc_end%d\n", n);
                printf("LABEL %%sc_skip%d\n", n);
                printf("PUSHS bool@%s\n", stop);
                printf("LABEL %%sc_end%d\n", n);
                break;
            }

            // both operands on the stack (left first), then the operation
            genExpr(expr->left);
            genExpr(expr->right);
            // $$conv converts Int to Double if the operand types differ
            switch (expr->op) {
                case TOKEN_PLUS:
                    printf("CALL $$add\n");     // numbers ADD, strings CONCAT
                    break;
                case TOKEN_MINUS:
                    printf("CALL $$conv\n");
                    printf("SUBS\n");
                    break;
                case TOKEN_MUL:
                    printf("CALL $$conv\n");
                    printf("MULS\n");
                    break;
                case TOKEN_DIV:
                    printf("CALL $$div\n");     // Int IDIV, Double DIV
                    break;
                case TOKEN_LESS:
                    printf("CALL $$conv\n");
                    printf("LTS\n");
                    break;
                case TOKEN_LESS_EQUAL:
                    // a <= b is !(a > b), there is no LE instruction
                    printf("CALL $$conv\n");
                    printf("GTS\n");
                    printf("NOTS\n");
                    break;
                case TOKEN_GREATER:
                    printf("CALL $$conv\n");
                    printf("GTS\n");
                    break;
                case TOKEN_GREATER_EQUAL:
                    // a >= b is !(a < b)
                    printf("CALL $$conv\n");
                    printf("LTS\n");
                    printf("NOTS\n");
                    break;
                case TOKEN_EQUAL:
                    // conv also for ==, so 1 == 1.0 is true
                    printf("CALL $$conv\n");
                    printf("EQS\n");
                    break;
                case TOKEN_NOT_EQUAL:
                    printf("CALL $$conv\n");
                    printf("EQS\n");
                    printf("NOTS\n");
                    break;
                default:
                    break;
            }
            break;
        case AST_UNOP:
            genExpr(expr->left);
            switch (expr->op) {
                case TOKEN_NOT:
                    printf("NOTS\n");
                    break;
                case TOKEN_MINUS:
                    printf("CALL $$neg\n");     // 0 - x with 0 of the type of x
                    break;
                default:
                    break;                      // unary + changes nothing
            }
            break;
    default:
            break;
    }
}

// Pops arguments into parameters, last parameter first
// (recursion goes to the end of the list, POPS is printed on the way back,
// because the last argument is on the top of the stack)
static void genPopParams(astNode *param) {
    if (param == NULL)
        return;
    genPopParams(param->next);
    printf("POPS LF@%s\n", param->name);
}

// $$conv: takes two operands from the stack, if one is int and the other
// float, converts the int one to float, pushes both back in the same order
static void genHelperConv(void) {
    fputs("LABEL $$conv\n" // label for conversion helper
          "CREATEFRAME\n"  // create a new frame for the function
          "PUSHFRAME\n"    // push the new frame onto the stack
          "DEFVAR LF@a\n"  // define local variable a
          "DEFVAR LF@b\n"  // define local variable b
          "DEFVAR LF@ta\n" // define local variable ta for type of a
          "DEFVAR LF@tb\n" // define local variable tb for type of b
          "POPS LF@b\n"    // pop the second argument into b
          "POPS LF@a\n"    // pop the first argument into a
          "TYPE LF@ta LF@a\n" // get the type of a into ta
          "TYPE LF@tb LF@b\n" // get the type of b into tb
          "JUMPIFEQ %conv_done LF@ta LF@tb\n" // if types are equal, jump to done
          "JUMPIFEQ %conv_a LF@ta string@int\n" // if a is int, jump to convert a
          "INT2FLOAT LF@b LF@b\n" // convert b to float
          "JUMP %conv_done\n" // jump to done
          "LABEL %conv_a\n" // label for converting a
          "INT2FLOAT LF@a LF@a\n" // convert a to float
          "LABEL %conv_done\n" // label for done
          "PUSHS LF@a\n" // push a back onto the stack
          "PUSHS LF@b\n" // push b back onto the stack
          "POPFRAME\n"   // pop the frame
          "RETURN\n",stdout); // return from the function
}

// $$add: operator +, after $$conv both operands have the same type,
// strings are concatenated, numbers are added
static void genHelperAdd(void) {
    fputs("LABEL $$add\n"
          "CALL $$conv\n"           // same type of both operands
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@b\n"
          "DEFVAR LF@ta\n"
          "POPS LF@b\n"             // right operand is on the top
          "POPS LF@a\n"
          "TYPE LF@ta LF@a\n"       // type of a = type of b after conv
          "JUMPIFEQ %add_str LF@ta string@string\n"
          "ADD LF@a LF@a LF@b\n"    // int + int or float + float
          "JUMP %add_done\n"
          "LABEL %add_str\n"
          "CONCAT LF@a LF@a LF@b\n" // string + string
          "LABEL %add_done\n"
          "PUSHS LF@a\n"            // result
          "POPFRAME\n"
          "RETURN\n",stdout);
}

// $$div: operator /, two Int -> integer division (rounds toward zero),
// at least one Double -> real division
static void genHelperDiv(void) {
    fputs("LABEL $$div\n"
          "CALL $$conv\n"           // same type of both operands
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@b\n"
          "DEFVAR LF@ta\n"
          "POPS LF@b\n"
          "POPS LF@a\n"
          "TYPE LF@ta LF@a\n"
          "JUMPIFEQ %div_int LF@ta string@int\n"
          "DIV LF@a LF@a LF@b\n"    // float / float
          "JUMP %div_done\n"
          "LABEL %div_int\n"
          "IDIV LF@a LF@a LF@b\n"   // int / int, division by 0 -> error 57
          "LABEL %div_done\n"
          "PUSHS LF@a\n"            // result
          "POPFRAME\n"
          "RETURN\n",stdout);
}

// $$neg: unary minus, computed as 0 - x, where 0 has the type of x
static void genHelperNeg(void) {
    fputs("LABEL $$neg\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@ta\n"
          "POPS LF@a\n"
          "TYPE LF@ta LF@a\n"
          "JUMPIFEQ %neg_int LF@ta string@int\n"
          "SUB LF@a float@0x0p+0 LF@a\n"    // 0.0 - x
          "JUMP %neg_done\n"
          "LABEL %neg_int\n"
          "SUB LF@a int@0 LF@a\n"           // 0 - x
          "LABEL %neg_done\n"
          "PUSHS LF@a\n"                    // result
          "POPFRAME\n"
          "RETURN\n",stdout);
}
// Built-in functions of IFJ26 generated as ordinary IFJcode26 functions.
// genCall prints "CALL $name" for them like for user functions, so they use
// the same calling convention: argument(s) on the data stack (popped in
// reverse order), exactly one result pushed back. Every function has its
// own frame, so the names %r, %t, ... do not collide between them; names
// start with % so they cannot collide with identifiers of the user.
// Jump labels must be unique in the whole program -> prefixed with the name.
// Simple built-ins (no or one jump) are here, toStr and ord have their own
// generator functions below.
static void genBuiltins(void) {
    fputs(
          // ---- readInt(): Int ----
          // READ returns nil on wrong format or EOF, readInt must return 0
          "LABEL $readInt\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "READ LF@%r int\n"
          "JUMPIFNEQ %readInt_ok LF@%r nil@nil\n"
          "MOVE LF@%r int@0\n"
          "LABEL %readInt_ok\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n"

          // ---- readDouble(): Double ----
          // the same as readInt, nil -> 0.0
          "LABEL $readDouble\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "READ LF@%r float\n"
          "JUMPIFNEQ %readDouble_ok LF@%r nil@nil\n"
          "MOVE LF@%r float@0x0p+0\n"
          "LABEL %readDouble_ok\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n"

          // ---- readLine(): String ----
          // returns the line including LF, after EOF an empty string (READ gives nil)
          "LABEL $readLine\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "READ LF@%r string\n"
          "JUMPIFNEQ %readLine_ok LF@%r nil@nil\n"
          "MOVE LF@%r string@\n"
          "LABEL %readLine_ok\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n"

          // ---- readBoolean(): Boolean (BOOLTHEN) ----
          // behaves exactly like the READ instruction (nil is not replaced)
          "LABEL $readBoolean\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "READ LF@%r bool\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n"

          // ---- strLength(value: String): Int ----
          "LABEL $strLength\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "DEFVAR LF@%len\n"
          "POPS LF@%r\n"                            // the only parameter
          "STRLEN LF@%len LF@%r\n"
          "PUSHS LF@%len\n"
          "POPFRAME\n"
          "RETURN\n"

          // ---- chr(code: Int): String ----
          // one-char string with the ASCII code, code outside 0..127 ->
          // run-time error of the INT2CHAR instruction (58)
          "LABEL $chr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "DEFVAR LF@%c\n"
          "POPS LF@%r\n"                            // the only parameter
          "INT2CHAR LF@%c LF@%r\n"
          "PUSHS LF@%c\n"
          "POPFRAME\n"
          "RETURN\n"

          // ---- toInt(value: Double): Int ----
          // cuts the decimal part; a Double variable may hold an int at run
          // time (no conversion on assignment), FLOAT2INT on int = error 53
          "LABEL $toInt\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "DEFVAR LF@%t\n"
          "POPS LF@%r\n"
          "TYPE LF@%t LF@%r\n"
          "JUMPIFEQ %toInt_float_end LF@%t string@int\n"  // already int
          "FLOAT2INT LF@%r LF@%r\n"
          "LABEL %toInt_float_end\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n",stdout);
}
// ---- toStr(value: Any): String ----
// The type is known only at run time -> TYPE selects the conversion.
// Values are printed like print does, but Double always as "%.2f"
// (that is how FLOAT2STR works).
static void genBuiltinToStr(void){
    fputs("LABEL $toStr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%r\n"
          "DEFVAR LF@%t\n"
          "POPS LF@%r\n"
          "TYPE LF@%t LF@%r\n"
          "JUMPIFEQ %toStr_end LF@%t string@string\n"    // already a string, do nothing
          "JUMPIFEQ %toStr_int   LF@%t string@int\n"
          "JUMPIFEQ %toStr_float LF@%t string@float\n"
          "JUMPIFEQ %toStr_bool LF@%t string@bool\n"
          "MOVE LF@%r string@()\n"   // only nil is left: Unit value () -> "()"
          "JUMP %toStr_end\n"
          "LABEL %toStr_int\n"
          "INT2STR LF@%r LF@%r\n"    // int -> string, e.g. 42 -> "42"
          "JUMP %toStr_end\n"
          "LABEL %toStr_float\n"
          "FLOAT2STR LF@%r LF@%r\n"  // float -> string in format %.2f
          "JUMP %toStr_end\n"
          "LABEL %toStr_bool\n"
          // there is no instruction bool -> string, so compare the value
          "JUMPIFEQ %toStr_true LF@%r bool@true\n"
          "MOVE LF@%r string@false\n"
          "JUMP %toStr_end\n"
          "LABEL %toStr_true\n"
          "MOVE LF@%r string@true\n"
          "LABEL %toStr_end\n"
          "PUSHS LF@%r\n"            // push the result onto the stack
          "POPFRAME\n"
          "RETURN\n",stdout);
}
// ---- ord(value: String, index: Int): Int ----
// ASCII code of the char at index; empty string or index out of range
// returns -1 (STRI2INT itself would end with error 58, so check first)
static void genBuiltinOrd(void){
    fputs("LABEL $ord\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%s\n"
          "DEFVAR LF@%i\n"
          "DEFVAR LF@%r\n"
          "DEFVAR LF@%len\n"
          "DEFVAR LF@%b\n"
          "POPS LF@%i\n"             // last argument is on the top
          "POPS LF@%s\n"
          "STRLEN LF@%len LF@%s\n"   // length of the string
          "MOVE LF@%r int@-1\n"      // default result -1
          "LT LF@%b LF@%i int@0\n"
          "JUMPIFEQ %ord_end LF@%b bool@true\n"    // negative index -> -1
          "LT LF@%b LF@%i LF@%len\n"
          // index >= length -> -1 (covers the empty string too, length 0)
          "JUMPIFEQ %ord_end LF@%b bool@false\n"
          "STRI2INT LF@%r LF@%s LF@%i\n"  // ASCII code of the char at index
          "LABEL %ord_end\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n",stdout);
}
// ---- subStr(value: String, start: Int, end: Int): String ----
// Substring from start to end (end not included); invalid indexes
// end the program with run-time error 40
static void genBuiltinSubStr(void){
    fputs("LABEL $subStr\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@%e\n"
          "DEFVAR LF@%a\n"
          "DEFVAR LF@%s\n"
          "DEFVAR LF@%len\n"
          "DEFVAR LF@%r\n"
          "DEFVAR LF@%b\n"
          "DEFVAR LF@%c\n"
          "POPS LF@%e\n"             // last argument is on the top
          "POPS LF@%a\n"             // second argument
          "POPS LF@%s\n"             // first argument
          "STRLEN LF@%len LF@%s\n"
          "LT LF@%b LF@%a int@0\n"
          "JUMPIFEQ %subStr_err LF@%b bool@true\n"
          "LT LF@%b LF@%e int@0\n"
          "JUMPIFEQ %subStr_err LF@%b bool@true\n"
          "GT LF@%b LF@%a LF@%e\n"
          "JUMPIFEQ %subStr_err LF@%b bool@true\n"
          "LT LF@%b LF@%a LF@%len\n"
          "JUMPIFEQ %subStr_err LF@%b bool@false\n"
          "GT LF@%b LF@%e LF@%len\n"
          "JUMPIFEQ %subStr_err LF@%b bool@true\n"
          "MOVE LF@%r string@\n"
          "LABEL %subStr_loop\n"
          "JUMPIFEQ %subStr_end LF@%a LF@%e\n"
          "GETCHAR LF@%c LF@%s LF@%a\n"
          "CONCAT LF@%r LF@%r LF@%c\n"
          "ADD LF@%a LF@%a int@1\n"
          "JUMP %subStr_loop\n"
          "LABEL %subStr_end\n"
          "PUSHS LF@%r\n"
          "POPFRAME\n"
          "RETURN\n"
          "LABEL %subStr_err\n"
          "EXIT int@40\n",stdout);
}