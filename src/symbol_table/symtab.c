/*
 * symtab.c - Symbol table implementation (stack of scopes)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

#define MAX_SYMBOLS 1000

static Scope *current_scope = NULL;   /* top of the scope stack */
static int next_scope_id = 0;         /* gives every scope a unique id */

/* Every symbol ever declared, in order. Used to print the full table
 * and to detect "used outside its block" (scope violation) errors. */
static Symbol *all_symbols[MAX_SYMBOLS];
static int symbol_count = 0;

void st_init(void)
{
    current_scope = NULL;
    next_scope_id = 0;
    symbol_count = 0;
    st_enter_scope();                 /* the global scope: id 0, level 0 */
}

void st_enter_scope(void)
{
    Scope *s = calloc(1, sizeof(Scope));
    s->id = next_scope_id++;
    s->level = (current_scope == NULL) ? 0 : current_scope->level + 1;
    s->parent = current_scope;
    current_scope = s;
}

void st_exit_scope(void)
{
    if (current_scope == NULL)
        return;

    /* the symbols are not deleted: they stay in all_symbols for printing,
     * but they are marked inactive so lookups can no longer find them */
    for (Symbol *sym = current_scope->symbols; sym != NULL; sym = sym->next_in_scope)
        sym->active = 0;

    Scope *old = current_scope;
    current_scope = current_scope->parent;
    free(old);
}

Symbol *st_lookup_current(const char *name)
{
    for (Symbol *sym = current_scope->symbols; sym != NULL; sym = sym->next_in_scope)
        if (strcmp(sym->name, name) == 0)
            return sym;
    return NULL;
}

Symbol *st_lookup(const char *name)
{
    for (Scope *s = current_scope; s != NULL; s = s->parent)
        for (Symbol *sym = s->symbols; sym != NULL; sym = sym->next_in_scope)
            if (strcmp(sym->name, name) == 0)
                return sym;
    return NULL;
}

Symbol *st_find_closed(const char *name)
{
    for (int i = symbol_count - 1; i >= 0; i--)
        if (!all_symbols[i]->active && strcmp(all_symbols[i]->name, name) == 0)
            return all_symbols[i];
    return NULL;
}

/* Returns the new symbol, or NULL if the name already exists in the
 * CURRENT scope (that is a redeclaration error). */
Symbol *st_insert(const char *name, DataType type, int line)
{
    if (st_lookup_current(name) != NULL)
        return NULL;

    if (symbol_count >= MAX_SYMBOLS) {
        fprintf(stderr, "Too many symbols\n");
        exit(1);
    }

    Symbol *sym = calloc(1, sizeof(Symbol));
    sym->name = strdup(name);
    sym->type = type;
    sym->scope_id = current_scope->id;
    sym->scope_level = current_scope->level;
    sym->line = line;
    sym->active = 1;

    /* Two different variables can have the same name if they are in
     * different scopes (e.g. an inner x hides an outer x). In TAC they
     * must have different names, so later ones get a suffix: x_3 */
    int name_used_before = 0;
    for (int i = 0; i < symbol_count; i++)
        if (strcmp(all_symbols[i]->name, name) == 0)
            name_used_before = 1;

    if (name_used_before) {
        char buf[256];
        snprintf(buf, sizeof(buf), "%s_%d", name, sym->scope_id);
        sym->tac_name = strdup(buf);
    } else {
        sym->tac_name = strdup(name);
    }

    /* add to the front of the current scope's list */
    sym->next_in_scope = current_scope->symbols;
    current_scope->symbols = sym;

    all_symbols[symbol_count++] = sym;
    return sym;
}

void st_print(void)
{
    printf("%-12s %-7s %-7s %-7s %-6s %-12s\n",
           "Name", "Type", "Scope", "Level", "Line", "TAC name");
    printf("------------------------------------------------------\n");
    for (int i = 0; i < symbol_count; i++) {
        Symbol *s = all_symbols[i];
        printf("%-12s %-7s %-7d %-7d %-6d %-12s\n",
               s->name, type_name(s->type), s->scope_id,
               s->scope_level, s->line, s->tac_name);
    }
}

void st_free(void)
{
    while (current_scope != NULL)
        st_exit_scope();

    for (int i = 0; i < symbol_count; i++) {
        free(all_symbols[i]->name);
        free(all_symbols[i]->tac_name);
        free(all_symbols[i]);
    }
    symbol_count = 0;
}
