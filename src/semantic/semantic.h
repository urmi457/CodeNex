/*
 * semantic.h - Semantic analyzer (scope and type checking)
 */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Walks the AST, fills the symbol table, and reports semantic errors.
 * Returns the number of errors found (0 means the program is correct). */
int semantic_analyze(ASTNode *root);

#endif
