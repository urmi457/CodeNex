/*
 * semantic.c - Semantic analyzer for CodeNex
 *
 * Checks the rules that the grammar cannot check:
 *   - undeclared variables          - redeclaration in the same scope
 *   - use outside the declaring block (scope violation)
 *   - type mismatch in declarations - invalid assignments
 *   - invalid expressions (wrong operand types for an operator)
 *   - conditions of if/while must be bool
 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "semantic.h"
#include "symtab.h"

static int error_count = 0;

static void sem_error(int line, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    fprintf(stderr, "Semantic error (line %d): ", line);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
    error_count++;
}

/* forward declarations (these functions call each other) */
static void check_stmt_list(ASTNode *first);
static void check_stmt(ASTNode *s);
static DataType check_expr(ASTNode *e);

/* Can a value of type 'value' be stored in a variable of type 'target'?
 * int -> float is allowed (widening). Everything else must match exactly. */
static int can_assign(DataType target, DataType value)
{
    if (value == TYPE_ERROR)          /* error already reported */
        return 1;
    if (target == value)
        return 1;
    if (target == TYPE_FLOAT && value == TYPE_INT)
        return 1;
    return 0;
}

static int is_numeric(DataType t)
{
    return t == TYPE_INT || t == TYPE_FLOAT;
}

/* Find a variable that is being used. Reports undeclared / scope errors. */
static Symbol *resolve_variable(const char *name, int line)
{
    Symbol *sym = st_lookup(name);
    if (sym != NULL)
        return sym;

    Symbol *closed = st_find_closed(name);
    if (closed != NULL)
        sem_error(line, "scope violation: variable '%s' is used outside the block "
                  "where it was declared (declared at line %d)", name, closed->line);
    else
        sem_error(line, "undeclared variable '%s'", name);
    return NULL;
}

/* ------------------------- expressions ------------------------- */

static DataType check_binop(ASTNode *e)
{
    DataType lt = check_expr(e->left);
    DataType rt = check_expr(e->right);
    const char *op = e->op;

    if (lt == TYPE_ERROR || rt == TYPE_ERROR)
        return TYPE_ERROR;

    /* arithmetic: + - * / */
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 ||
        strcmp(op, "*") == 0 || strcmp(op, "/") == 0) {
        if (!is_numeric(lt) || !is_numeric(rt)) {
            sem_error(e->line, "invalid expression: operator '%s' cannot be applied to "
                      "%s and %s", op, type_name(lt), type_name(rt));
            return TYPE_ERROR;
        }
        return (lt == TYPE_INT && rt == TYPE_INT) ? TYPE_INT : TYPE_FLOAT;
    }

    /* modulo: only int % int */
    if (strcmp(op, "%") == 0) {
        if (lt != TYPE_INT || rt != TYPE_INT) {
            sem_error(e->line, "invalid expression: operator '%%' needs int operands, "
                      "got %s and %s", type_name(lt), type_name(rt));
            return TYPE_ERROR;
        }
        return TYPE_INT;
    }

    /* relational: < > <= >= (numbers only) */
    if (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 ||
        strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
        if (!is_numeric(lt) || !is_numeric(rt)) {
            sem_error(e->line, "invalid expression: operator '%s' cannot compare "
                      "%s and %s", op, type_name(lt), type_name(rt));
            return TYPE_ERROR;
        }
        return TYPE_BOOL;
    }

    /* equality: == != (two numbers, or two bools) */
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        if ((lt == TYPE_BOOL) != (rt == TYPE_BOOL)) {
            sem_error(e->line, "type mismatch: cannot compare %s with %s using '%s'",
                      type_name(lt), type_name(rt), op);
            return TYPE_ERROR;
        }
        return TYPE_BOOL;
    }

    /* logical: && || (bools only) */
    if (lt != TYPE_BOOL || rt != TYPE_BOOL) {
        sem_error(e->line, "invalid expression: logical operator '%s' needs bool "
                  "operands, got %s and %s", op, type_name(lt), type_name(rt));
        return TYPE_ERROR;
    }
    return TYPE_BOOL;
}

static DataType check_expr(ASTNode *e)
{
    DataType result = TYPE_ERROR;

    switch (e->kind) {
    case NODE_INT_LIT:   result = TYPE_INT;   break;
    case NODE_FLOAT_LIT: result = TYPE_FLOAT; break;
    case NODE_BOOL_LIT:  result = TYPE_BOOL;  break;

    case NODE_ID: {
        Symbol *sym = resolve_variable(e->name, e->line);
        if (sym != NULL) {
            e->tac_name = strdup(sym->tac_name);
            result = sym->type;
        }
        break;
    }

    case NODE_BINOP:
        result = check_binop(e);
        break;

    case NODE_UNOP: {
        DataType t = check_expr(e->left);
        if (t == TYPE_ERROR)
            break;
        if (strcmp(e->op, "!") == 0) {
            if (t != TYPE_BOOL)
                sem_error(e->line, "invalid expression: operator '!' needs a bool "
                          "operand, got %s", type_name(t));
            else
                result = TYPE_BOOL;
        } else {                      /* unary minus */
            if (!is_numeric(t))
                sem_error(e->line, "invalid expression: unary '-' cannot be applied "
                          "to %s", type_name(t));
            else
                result = t;
        }
        break;
    }

    default:
        break;
    }

    e->dtype = result;                /* remember the type in the tree */
    return result;
}

/* ------------------------- statements ------------------------- */

static void check_condition(ASTNode *cond, const char *keyword)
{
    DataType t = check_expr(cond);
    if (t != TYPE_BOOL && t != TYPE_ERROR)
        sem_error(cond->line, "condition of '%s' must be bool, got %s",
                  keyword, type_name(t));
}

/* The body of if/else/while gets its own scope.
 * A block { } already opens a scope itself, so only wrap single statements. */
static void check_branch(ASTNode *branch)
{
    if (branch == NULL)
        return;
    if (branch->kind == NODE_BLOCK) {
        check_stmt(branch);
    } else {
        st_enter_scope();
        check_stmt(branch);
        st_exit_scope();
    }
}

static void check_stmt(ASTNode *s)
{
    switch (s->kind) {
    case NODE_DECL: {
        DataType init_type = TYPE_ERROR;
        if (s->left != NULL)
            init_type = check_expr(s->left);  /* check value first: int x = x; is an error */

        Symbol *sym = st_insert(s->name, s->dtype, s->line);
        if (sym == NULL) {
            Symbol *old = st_lookup_current(s->name);
            sem_error(s->line, "redeclaration of '%s' (already declared at line %d "
                      "in the same scope)", s->name, old->line);
        } else {
            s->tac_name = strdup(sym->tac_name);
        }

        if (s->left != NULL && !can_assign(s->dtype, init_type))
            sem_error(s->line, "type mismatch: cannot initialize %s variable '%s' "
                      "with a value of type %s", type_name(s->dtype), s->name,
                      type_name(init_type));
        break;
    }

    case NODE_ASSIGN: {
        Symbol *sym = resolve_variable(s->name, s->line);
        DataType value_type = check_expr(s->left);
        if (sym != NULL) {
            s->tac_name = strdup(sym->tac_name);
            if (!can_assign(sym->type, value_type))
                sem_error(s->line, "invalid assignment: cannot assign a value of type %s "
                          "to %s variable '%s'", type_name(value_type),
                          type_name(sym->type), s->name);
        }
        break;
    }

    case NODE_IF:
        check_condition(s->left, "if");
        check_branch(s->right);
        check_branch(s->extra);
        break;

    case NODE_WHILE:
        check_condition(s->left, "while");
        check_branch(s->right);
        break;

    case NODE_PRINT:
        check_expr(s->left);
        break;

    case NODE_BLOCK:
        st_enter_scope();
        check_stmt_list(s->left);
        st_exit_scope();
        break;

    default:
        break;
    }
}

static void check_stmt_list(ASTNode *first)
{
    for (ASTNode *s = first; s != NULL; s = s->next)
        check_stmt(s);
}

int semantic_analyze(ASTNode *root)
{
    error_count = 0;
    st_init();                        /* creates the global scope */
    check_stmt_list(root->left);
    return error_count;
}
