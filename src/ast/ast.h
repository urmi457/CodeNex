/*
 * ast.h - Abstract Syntax Tree (AST) for the CodeNex compiler
 *
 * The parser builds a tree of ASTNode structures. The semantic analyzer
 * and the TAC (three address code) generator both walk this tree.
 */
#ifndef AST_H
#define AST_H

/* The three data types of the language (TYPE_ERROR is used internally
 * when an expression already has an error, so we do not report it twice). */
typedef enum {
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_BOOL,
    TYPE_ERROR
} DataType;

/* Every kind of node that can appear in the tree. */
typedef enum {
    NODE_PROGRAM,     /* the whole program                    */
    NODE_BLOCK,       /* { ... }                              */
    NODE_DECL,        /* int x;   or   int x = expr;          */
    NODE_ASSIGN,      /* x = expr;                            */
    NODE_IF,          /* if (cond) stmt [else stmt]           */
    NODE_WHILE,       /* while (cond) stmt                    */
    NODE_PRINT,       /* print expr;                          */
    NODE_BINOP,       /* expr op expr     e.g.  a + b         */
    NODE_UNOP,        /* op expr          e.g.  !flag   -x    */
    NODE_INT_LIT,     /* 42                                   */
    NODE_FLOAT_LIT,   /* 3.14                                 */
    NODE_BOOL_LIT,    /* true / false                         */
    NODE_ID           /* a variable name used in an expression*/
} NodeKind;

typedef struct ASTNode {
    NodeKind kind;
    int line;              /* source line, used in error messages        */

    char *name;            /* variable name (DECL, ASSIGN, ID)           */
    char *tac_name;        /* unique name used in TAC (set by semantic)  */
    char op[4];            /* operator text for BINOP / UNOP: "+", "<="  */
    DataType dtype;        /* declared type (DECL) or type of expression */
    int ival;              /* value of INT_LIT, or 1/0 for BOOL_LIT      */
    double fval;           /* value of FLOAT_LIT                         */

    /* children - their meaning depends on the node kind:
     *   DECL   : left = initial value (or NULL)
     *   ASSIGN : left = expression
     *   IF     : left = condition, right = then-part, extra = else-part
     *   WHILE  : left = condition, right = body
     *   PRINT  : left = expression
     *   BINOP  : left = left operand, right = right operand
     *   UNOP   : left = operand
     *   BLOCK / PROGRAM : left = first statement of the list            */
    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *extra;

    struct ASTNode *next;  /* next statement in a statement list         */
} ASTNode;

/* ---- functions that create nodes (called from the parser) ---- */
ASTNode *make_program(ASTNode *stmts);
ASTNode *make_block(ASTNode *stmts, int line);
ASTNode *make_decl(DataType type, char *name, ASTNode *init, int line);
ASTNode *make_assign(char *name, ASTNode *expr, int line);
ASTNode *make_if(ASTNode *cond, ASTNode *then_part, ASTNode *else_part, int line);
ASTNode *make_while(ASTNode *cond, ASTNode *body, int line);
ASTNode *make_print(ASTNode *expr, int line);
ASTNode *make_binop(const char *op, ASTNode *left, ASTNode *right, int line);
ASTNode *make_unop(const char *op, ASTNode *operand, int line);
ASTNode *make_int(int value, int line);
ASTNode *make_float(double value, int line);
ASTNode *make_bool(int value, int line);
ASTNode *make_id(char *name, int line);

/* add a statement to the end of a statement list */
ASTNode *append_stmt(ASTNode *list, ASTNode *stmt);

/* helpers */
const char *type_name(DataType t);
void print_ast(ASTNode *node, int indent);
void free_ast(ASTNode *node);

#endif

