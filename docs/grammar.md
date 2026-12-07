# CodeNex – Formal Context-Free Grammar

## Terminals (tokens)

| Token | Pattern / lexeme |
|---|---|
| `int` `float` `bool` `if` `else` `while` `print` `true` `false` | keywords |
| `identifier` | `[A-Za-z_][A-Za-z0-9_]*` (not a keyword) |
| `integer literal` | `[0-9]+` |
| `float literal` | `[0-9]+"."[0-9]+` |
| arithmetic | `+ - * / %` |
| relational | `< > <= >= == !=` |
| logical | `&& \|\| !` |
| assignment | `=` |
| delimiters | `{ } ( ) ;` |

## Productions (BNF)

```
<program>     ::= <stmt_list>
<stmt_list>   ::= <stmt_list> <statement>
                | ε
<statement>   ::= <declaration>
                | <assignment>
                | <if_stmt>
                | <while_stmt>
                | <print_stmt>
                | <block>
<declaration> ::= <type> identifier ";"
                | <type> identifier "=" <expr> ";"
<type>        ::= "int" | "float" | "bool"
<assignment>  ::= identifier "=" <expr> ";"
<if_stmt>     ::= "if" "(" <expr> ")" <statement>
                | "if" "(" <expr> ")" <statement> "else" <statement>
<while_stmt>  ::= "while" "(" <expr> ")" <statement>
<print_stmt>  ::= "print" <expr> ";"
<block>       ::= "{" <stmt_list> "}"
<expr>        ::= <expr> "||" <expr>
                | <expr> "&&" <expr>
                | <expr> "==" <expr> | <expr> "!=" <expr>
                | <expr> "<" <expr>  | <expr> ">" <expr>
                | <expr> "<=" <expr> | <expr> ">=" <expr>
                | <expr> "+" <expr>  | <expr> "-" <expr>
                | <expr> "*" <expr>  | <expr> "/" <expr> | <expr> "%" <expr>
                | "!" <expr>
                | "-" <expr>
                | "(" <expr> ")"
                | identifier
                | integer_literal | float_literal | "true" | "false"
```

## Precedence and associativity (lowest to highest)

| Level | Operators | Associativity |
|---|---|---|
| 1 | `\|\|` | left |
| 2 | `&&` | left |
| 3 | `==` `!=` | left |
| 4 | `<` `>` `<=` `>=` | left |
| 5 | `+` `-` | left |
| 6 | `*` `/` `%` | left |
| 7 | `!` and unary `-` | right |

The `<expr>` grammar above is ambiguous on its own. The ambiguity is removed by
the precedence table, which Bison applies with the `%left` / `%right`
declarations in `parser.y`.

## Dangling else

`if (a) if (b) s1; else s2;` could attach `else` to either `if`.
CodeNex attaches it to the **nearest** `if` (the same rule as C). In Bison this
is done by giving the `if` without `else` a lower precedence
(`%prec LOWER_THAN_ELSE`) than the `else` token, so the parser shifts `else`
instead of reducing.

With these rules, Bison reports **0 shift/reduce and 0 reduce/reduce conflicts**.

## Error recovery production

```
<statement> ::= error ";"
```

When a syntax error happens, the parser skips tokens until the next `;`
and then continues, so that more than one error can be reported in a single run.
