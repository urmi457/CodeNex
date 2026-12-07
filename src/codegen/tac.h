/*
 * tac.h - Three Address Code (TAC) generator
 */
#ifndef TAC_H
#define TAC_H

#include "ast.h"

/* Prints the TAC for a program that passed semantic analysis. */
void generate_tac(ASTNode *root);

#endif
