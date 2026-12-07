/*
 * symtab.h - Symbol table with nested scopes
 *
 * Scopes are kept as a stack: entering a block pushes a new scope,
 * leaving the block pops it. Looking up a name searches from the
 * innermost (current) scope outwards to the global scope.
 */
#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

typedef struct Symbol {
    char *name;                   /* identifier name */
    DataType type;                /* int, float or bool */
    int scope_id;                 /* unique number of the scope (0 = global) */
    int scope_level;              /* nesting depth (0 = global, 1, 2, ...) */
    int line;                     /* line where it was declared */
    char *tac_name;               /* name used in TAC (unique per variable) */
    int active;                   /* 1 while its scope is open, 0 after */
    struct Symbol *next_in_scope; /* next symbol in the same scope */
} Symbol;

typedef struct Scope {
    int id;
    int level;
    Symbol *symbols;              /* linked list of symbols in this scope */
    struct Scope *parent;         /* the enclosing (outer) scope */
} Scope;

void st_init(void);               /* create the global scope */
void st_enter_scope(void);        /* push a new scope ({) */
void st_exit_scope(void);         /* pop the current scope (}) */
Symbol *st_insert(const char *name, DataType type, int line);
Symbol *st_lookup_current(const char *name);  /* current scope only */
Symbol *st_lookup(const char *name);          /* current + outer scopes */
Symbol *st_find_closed(const char *name);     /* in a scope already closed */
void st_print(void);              /* print every symbol declared */
void st_free(void);

#endif
