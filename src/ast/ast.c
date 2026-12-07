#include <string.h>
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>

/* Allocate an empty node of the given kind. calloc sets everything to 0/NULL. */
static ASTNode *new_node(NodeKind kind, int line)
{
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (n == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    n->kind = kind;
    n->line = line;
    return n;
}

ASTNode *make_program(ASTNode *stmts)
{
    ASTNode *n = new_node(NODE_PROGRAM, 1);
    n->left = stmts;
    return n;
}

ASTNode *make_block(ASTNode *stmts, int line)
{
    ASTNode *n = new_node(NODE_BLOCK, line);
    n->left = stmts;
    return n;
}

ASTNode *make_decl(DataType type, char *name, ASTNode *init, int line)
{
    ASTNode *n = new_node(NODE_DECL, line);
    n->dtype = type;
    n->name = name;
    n->left = init;
    return n;
}

ASTNode *make_assign(char *name, ASTNode *expr, int line)
{
    ASTNode *n = new_node(NODE_ASSIGN, line);
    n->name = name;
    n->left = expr;
    return n;
}

ASTNode *make_if(ASTNode *cond, ASTNode *then_part, ASTNode *else_part, int line)
{
    ASTNode *n = new_node(NODE_IF, line);
    n->left = cond;
    n->right = then_part;
    n->extra = else_part;
    return n;
}

ASTNode *make_while(ASTNode *cond, ASTNode *body, int line)
{
    ASTNode *n = new_node(NODE_WHILE, line);
    n->left = cond;
    n->right = body;
    return n;
}

ASTNode *make_print(ASTNode *expr, int line)
{
    ASTNode *n = new_node(NODE_PRINT, line);
    n->left = expr;
    return n;
}

ASTNode *make_binop(const char *op, ASTNode *left, ASTNode *right, int line)
{
    ASTNode *n = new_node(NODE_BINOP, line);
    strncpy(n->op, op, sizeof(n->op) - 1);
    n->left = left;
    n->right = right;
    return n;
}

ASTNode *make_unop(const char *op, ASTNode *operand, int line)
{
    ASTNode *n = new_node(NODE_UNOP, line);
    strncpy(n->op, op, sizeof(n->op) - 1);
    n->left = operand;
    return n;
}

ASTNode *make_int(int value, int line)
{
    ASTNode *n = new_node(NODE_INT_LIT, line);
    n->ival = value;
    n->dtype = TYPE_INT;
    return n;
}

ASTNode *make_float(double value, int line)
{
    ASTNode *n = new_node(NODE_FLOAT_LIT, line);
    n->fval = value;
    n->dtype = TYPE_FLOAT;
    return n;
}

ASTNode *make_bool(int value, int line)
{
    ASTNode *n = new_node(NODE_BOOL_LIT, line);
    n->ival = value;
    n->dtype = TYPE_BOOL;
    return n;
}

ASTNode *make_id(char *name, int line)
{
    ASTNode *n = new_node(NODE_ID, line);
    n->name = name;
    return n;
}

/* Statements are kept in a linked list using the 'next' pointer.
 * This adds 'stmt' to the end of 'list' and returns the head of the list. */
ASTNode *append_stmt(ASTNode *list, ASTNode *stmt)
{
    if (stmt == NULL)          /* e.g. a statement removed by error recovery */
        return list;
    if (list == NULL)
        return stmt;
    ASTNode *p = list;
    while (p->next != NULL)
        p = p->next;
    p->next = stmt;
    return list;
}

const char *type_name(DataType t)
{
    switch (t) {
        case TYPE_INT:   return "int";
        case TYPE_FLOAT: return "float";
        case TYPE_BOOL:  return "bool";
        default:         return "error";
    }
}

/* ---------------- printing the tree ---------------- */

static void indent_by(int level)
{
    for (int i = 0; i < level; i++)
        printf("  ");
}

/* print a labelled child, e.g. "Condition:" followed by the subtree */
static void print_child(const char *label, ASTNode *child, int indent)
{
    indent_by(indent);
    printf("%s\n", label);
    print_ast(child, indent + 1);
}

/* print a list of statements (follows the 'next' pointers) */
static void print_list(ASTNode *first, int indent)
{
    for (ASTNode *s = first; s != NULL; s = s->next)
        print_ast(s, indent);
}

void print_ast(ASTNode *n, int indent)
{
    if (n == NULL)
        return;

    indent_by(indent);
    switch (n->kind) {
        case NODE_PROGRAM:
            printf("Program\n");
            print_list(n->left, indent + 1);
            break;
        case NODE_BLOCK:
            printf("Block (line %d)\n", n->line);
            print_list(n->left, indent + 1);
            break;
        case NODE_DECL:
            printf("Declaration: %s %s (line %d)\n", type_name(n->dtype), n->name, n->line);
            if (n->left != NULL)
                print_child("Initial value:", n->left, indent + 1);
            break;
        case NODE_ASSIGN:
            printf("Assignment: %s (line %d)\n", n->name, n->line);
            print_ast(n->left, indent + 1);
            break;
        case NODE_IF:
            printf("If (line %d)\n", n->line);
            print_child("Condition:", n->left, indent + 1);
            print_child("Then:", n->right, indent + 1);
            if (n->extra != NULL)
                print_child("Else:", n->extra, indent + 1);
            break;
        case NODE_WHILE:
            printf("While (line %d)\n", n->line);
            print_child("Condition:", n->left, indent + 1);
            print_child("Body:", n->right, indent + 1);
            break;
        case NODE_PRINT:
            printf("Print (line %d)\n", n->line);
            print_ast(n->left, indent + 1);
            break;
        case NODE_BINOP:
            printf("BinaryOp: %s\n", n->op);
            print_ast(n->left, indent + 1);
            print_ast(n->right, indent + 1);
            break;
        case NODE_UNOP:
            printf("UnaryOp: %s\n", n->op);
            print_ast(n->left, indent + 1);
            break;
        case NODE_INT_LIT:
            printf("IntLiteral: %d\n", n->ival);
            break;
        case NODE_FLOAT_LIT:
            printf("FloatLiteral: %.2f\n", n->fval);
            break;
        case NODE_BOOL_LIT:
            printf("BoolLiteral: %s\n", n->ival ? "true" : "false");
            break;
        case NODE_ID:
            printf("Identifier: %s\n", n->name);
            break;
    }
}

/* Free the whole tree (children first, then the node, then the next statement) */
void free_ast(ASTNode *n)
{
    while (n != NULL) {
        ASTNode *next = n->next;
        free_ast(n->left);
        free_ast(n->right);
        free_ast(n->extra);
        free(n->name);
        free(n->tac_name);
        free(n);
        n = next;
    }
}
