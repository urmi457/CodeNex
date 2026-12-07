/*
 * tac.c - Three Address Code generator for CodeNex
 *
 * Every TAC instruction has at most one operator and three "addresses":
 *     t1 = b * 2
 *     ifFalse t2 goto L1
 *     goto L2
 * Temporaries are named t1, t2, ...  Labels are named L1, L2, ...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"

static int temp_count = 0;
static int label_count = 0;

static char *new_temp(void)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "t%d", ++temp_count);
    return strdup(buf);
}

static char *new_label(void)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "L%d", ++label_count);
    return strdup(buf);
}

/* instructions are indented, labels are not */
static void emit(const char *instruction)
{
    printf("    %s\n", instruction);
}

static void emit_label(const char *label)
{
    printf("%s:\n", label);
}

static void gen_stmt_list(ASTNode *first);

/* Generates code for an expression and returns the "address" that holds
 * its value: a constant (5), a variable (x) or a temporary (t3).
 * The caller must free() the returned string. */
static char *gen_expr(ASTNode *e)
{
    char buf[256];

    switch (e->kind) {
    case NODE_INT_LIT:
        snprintf(buf, sizeof(buf), "%d", e->ival);
        return strdup(buf);

    case NODE_FLOAT_LIT:
        snprintf(buf, sizeof(buf), "%g", e->fval);
        if (strchr(buf, '.') == NULL && strchr(buf, 'e') == NULL)
            strcat(buf, ".0");        /* keep 3.0 looking like a float */
        return strdup(buf);

    case NODE_BOOL_LIT:
        return strdup(e->ival ? "true" : "false");

    case NODE_ID:
        return strdup(e->tac_name ? e->tac_name : e->name);

    case NODE_BINOP: {
        char *left = gen_expr(e->left);
        char *right = gen_expr(e->right);
        char *temp = new_temp();
        snprintf(buf, sizeof(buf), "%s = %s %s %s", temp, left, e->op, right);
        emit(buf);
        free(left);
        free(right);
        return temp;
    }

    case NODE_UNOP: {
        char *operand = gen_expr(e->left);
        char *temp = new_temp();
        snprintf(buf, sizeof(buf), "%s = %s%s", temp, e->op, operand);
        emit(buf);
        free(operand);
        return temp;
    }

    default:
        return strdup("?");
    }
}

static void gen_stmt(ASTNode *s)
{
    char buf[256];

    switch (s->kind) {
    case NODE_DECL:                   /* "int x;" produces no code,   */
    case NODE_ASSIGN: {               /* "int x = e;" is the same as x = e */
        if (s->left == NULL)
            break;
        char *value = gen_expr(s->left);
        snprintf(buf, sizeof(buf), "%s = %s", s->tac_name ? s->tac_name : s->name, value);
        emit(buf);
        free(value);
        break;
    }

    case NODE_PRINT: {
        char *value = gen_expr(s->left);
        snprintf(buf, sizeof(buf), "print %s", value);
        emit(buf);
        free(value);
        break;
    }

    case NODE_IF: {
        /*   cond code
         *   ifFalse c goto L_else
         *   then code
         *   goto L_end          (only if there is an else)
         * L_else:
         *   else code
         * L_end:                                              */
        char *cond = gen_expr(s->left);
        char *else_label = new_label();
        snprintf(buf, sizeof(buf), "ifFalse %s goto %s", cond, else_label);
        emit(buf);
        gen_stmt(s->right);

        if (s->extra != NULL) {
            char *end_label = new_label();
            snprintf(buf, sizeof(buf), "goto %s", end_label);
            emit(buf);
            emit_label(else_label);
            gen_stmt(s->extra);
            emit_label(end_label);
            free(end_label);
        } else {
            emit_label(else_label);
        }
        free(cond);
        free(else_label);
        break;
    }

    case NODE_WHILE: {
        /* L_start:
         *   cond code
         *   ifFalse c goto L_end
         *   body code
         *   goto L_start
         * L_end:                                              */
        char *start_label = new_label();
        char *end_label = new_label();
        emit_label(start_label);
        char *cond = gen_expr(s->left);
        snprintf(buf, sizeof(buf), "ifFalse %s goto %s", cond, end_label);
        emit(buf);
        gen_stmt(s->right);
        snprintf(buf, sizeof(buf), "goto %s", start_label);
        emit(buf);
        emit_label(end_label);
        free(cond);
        free(start_label);
        free(end_label);
        break;
    }

    case NODE_BLOCK:
        gen_stmt_list(s->left);
        break;

    default:
        break;
    }
}

static void gen_stmt_list(ASTNode *first)
{
    for (ASTNode *s = first; s != NULL; s = s->next)
        gen_stmt(s);
}

void generate_tac(ASTNode *root)
{
    temp_count = 0;
    label_count = 0;
    gen_stmt_list(root->left);
}
