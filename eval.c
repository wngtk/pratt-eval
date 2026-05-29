#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h> // wait
#include <unistd.h>   // fork

#define VAR 1
#define LITERAL 2
#define UNARY 3
#define BINARY 4

typedef uint64_t literal_t;

struct expr {
  int type;
};

struct varexpr {
  int type;
  char *name;
  char *ename;
};

struct literalexpr {
  int type;
  literal_t number;
  char *value;
  char *evalue;
};

struct unaryexpr {
  int type;
  int op; // '+', '-'
  struct expr *expr;
};

struct binaryexpr {
  int type;
  int op; // +, -, *
  struct expr *left;
  struct expr *right;
};

struct env {
  char *key[10];
  int value[10];
};

char const *Sprintf(char const *fmt, ...) {
  static char buf[1024];
  va_list args;
  va_start(args, fmt);
  vsprintf(buf, fmt, args);
  va_end(args);
  return buf;
}

void panic(const char *s) {
  fprintf(stderr, "%s\n", s);
  exit(1);
}

// Constructors

struct expr *literalexpr(char *value, char *evalue) {
  struct literalexpr *expr;

  expr = malloc(sizeof(*expr));
  expr->type = LITERAL;
  expr->value = value;
  expr->evalue = evalue;
  expr->number = 0xcafebabe;

  return (struct expr *)expr;
}

struct expr *unaryexpr(int op, struct expr *subexpr) {
  struct unaryexpr *expr;

  expr = malloc(sizeof(*expr));
  expr->type = UNARY;
  expr->op = op;
  expr->expr = subexpr;

  return (struct expr *)expr;
}

struct expr *binaryexpr(int op, struct expr *lhs, struct expr *rhs) {
  struct binaryexpr *expr;

  expr = malloc(sizeof(*expr));
  expr->type = BINARY;
  expr->op = op;
  expr->left = lhs;
  expr->right = rhs;

  return (struct expr *)expr;
}

literal_t eval(struct expr *expr) {
  literal_t res = 0;
  switch (expr->type) {
  case VAR:
    panic("Not Implemented Eval Var");
    break;
  case LITERAL:
    res = ((struct literalexpr *)expr)->number;
    break;
  case UNARY: {
    struct unaryexpr *p = (void *)expr;
    switch (p->op) {
    case '+':
      res = eval(p->expr);
      break;
    case '-':
      res = -eval(p->expr);
      break;
    default:
      panic(Sprintf("unsupported unary operator: %c", p->op));
      break;
    }
  } break;
  case BINARY: {
    struct binaryexpr *p = (struct binaryexpr *)expr;
    literal_t lhs, rhs;

    lhs = eval(p->left);
    rhs = eval(p->right);

    switch (p->op) {
    case '+':
      res = lhs + rhs;
      break;
    case '-':
      res = lhs - rhs;
      break;
    case '*':
      res = lhs * rhs;
      break;
    case '/':
      if (rhs == 0) {
        panic("division by zero");
      }
      res = lhs / rhs;
      break;
    default:
      assert(0);
    }
  } break;
  }
  return res;
}

// Parsing

#define whitespace " \t\v\n"
#define digits "0123456789"

// Token TYPE
enum token_type {
  DEC_NUMBER_TOKEN = 256,
  HEX_NUMBER_TOKEN,
};

// consume token
int gettoken(char **ps, char *es, char **q, char **eq) {
  char *s;
  int ret;

  assert((q == NULL && eq == NULL) || ((q != NULL || eq != NULL) && q < eq));

  s = *ps;
  while (s < es && strchr(whitespace, *s)) {
    s++;
  }

  if (q) {
    *q = s;
  }
  ret = *s;
  switch (*s) {
  case 0:
    break;
  case '+':
  case '-':
  case '*':
  case '/':
  case '(':
  case ')':
    s++;
    break;
  case '0':
  case '1':
  case '2':
  case '3':
  case '4':
  case '5':
  case '6':
  case '7':
  case '8':
  case '9':
    ret = DEC_NUMBER_TOKEN;
    if ((s + 1) < es && *s == '0' && (s[1] == 'x' || s[1] == 'X')) {
      s += 2;
      ret = HEX_NUMBER_TOKEN;
    }
    while (s < es && (strchr(digits, *s) || (ret == HEX_NUMBER_TOKEN &&
                                             strchr("abcdefABCDEF", *s)))) {
      s++;
    }
    break;
  default:
    // TODO: identify
    break;
  }

  if (eq) {
    *eq = s;
  }

  while (s < es && strchr(whitespace, *s)) {
    s++;
  }
  *ps = s;
  return ret;
}

int peek(char **ps, char *es, char *toks) {
  char *s = *ps;

  while (s < es && strchr(whitespace, *s)) {
    s++;
  }

  *ps = s;
  return *s && strchr(toks, *s);
}

struct expr *parseexpr(char **ps, char *es);
struct expr *parsebinary(char **ps, char *es, int prec1);
struct expr *parseunary(char **ps, char *es);
struct expr *parseprimary(char **ps, char *es);
int precedence(int op);
struct expr *nulterminate(struct expr *expr);

// parse() parses the input string as an arithmetic expression.
//
//   expr = num                         a literal number, e.g., 3.14159
//        | id                          a variable name, e.g., x
//        | id '(' expr ',' ... ')'     a function call
//        | '-' expr                    a unary operator (+-)
//        | expr '+' expr               a binary operator (+-*/)
//
struct expr *parse(char *s) {
  char *es;
  struct expr *expr;

  es = s + strlen(s);
  // TODO: skip trailling whitespace
  expr = parseexpr(&s, es);
  peek(&s, es, "");
  if (s != es) {
    fprintf(stderr, "leftover: %s\n", s);
    panic("syntax");
  }
  nulterminate(expr);
  return expr;
}

int precedence(int op) {
  if (op == '*' || op == '/') {
    return 2;
  } else if (op == '+' || op == '-') {
    return 1;
  }
  return 0;
}

struct expr *parseexpr(char **ps, char *es) { return parsebinary(ps, es, 1); }

// binary = unary ('+' binary)*
// parsebinary() stops when it encounters an
// operator of lower precedence than prec1.
struct expr *parsebinary(char **ps, char *es, int prec1) {
  int prec;
  struct expr *lhs, *rhs;

  lhs = parseunary(ps, es);
  for (prec = precedence(**ps); prec >= prec1; prec--) {
    while (precedence(**ps) == prec) {
      char op = **ps;
      gettoken(ps, es, NULL, NULL);
      rhs = parsebinary(ps, es, prec + 1);
      lhs = binaryexpr(op, lhs, rhs);
    }
  }
  return lhs;
}

// unary = '+' expr | primary
struct expr *parseunary(char **ps, char *es) {
  char *const s = *ps;

  if (*s == '+' || *s == '-') {
    int op = *s;
    gettoken(ps, es, 0, 0);
    return unaryexpr(op, parseunary(ps, es));
  }
  return parseprimary(ps, es);
}

// primary = id
//         | id '(' expr ',' ... ',' expr ')'
//         | num
//         | '(' expr ')'
struct expr *parseprimary(char **ps, char *es) {
  struct expr *expr;
  // TODO: id
  //
  if (peek(ps, es, "(")) { // '('
    gettoken(ps, es, 0, 0);
    expr = parseexpr(ps, es);
    if (!peek(ps, es, ")")) {
      panic("want ')'");
    }
    gettoken(ps, es, 0, 0);
    return expr;
  } else if (peek(ps, es, digits)) { // integer
    char *q, *eq;
    int tok;
    tok = gettoken(ps, es, &q, &eq);
    assert(tok == DEC_NUMBER_TOKEN || tok == HEX_NUMBER_TOKEN);
    return literalexpr(q, eq);
  } else {
    panic("Illegal expression");
  }

  // never should go here
  assert(0);

  return NULL;
}

// NUL-terminate all the counted strings.
struct expr *nulterminate(struct expr *expr) {
  literal_t number;
  struct literalexpr *lexpr;
  struct unaryexpr *uexpr;
  struct binaryexpr *bexpr;

  if (expr == 0)
    return 0;

  switch (expr->type) {
  case LITERAL:
    lexpr = (struct literalexpr *)expr;
    *lexpr->evalue = '\0';
    number = strtoull(lexpr->value, 0, 0);
    lexpr->number = number;
    break;

  case UNARY:
    uexpr = (struct unaryexpr *)expr;
    nulterminate(uexpr->expr);
    break;

  case BINARY:
    bexpr = (struct binaryexpr *)expr;
    nulterminate(bexpr->left);
    nulterminate(bexpr->right);
    break;

  default:
    panic("Unknow expression type");
  }
  return expr;
}

void repl(void) {
  char s[256] = "";

  struct expr *expr;

  while (1) {
    printf(">>> ");
    if (fgets(s, sizeof(s), stdin) == NULL) {
      printf("\n");
      return;
    }
    if (s[0] == '\n' && s[1] == '\0') {
      continue;
    }
    if (fork() == 0) {
      expr = parse(s);
      int res = eval(expr);
      printf("%d\n", res);
      exit(0);
    }
    wait(0);
  }
}

int main(int argc, char *argv[]) {
  struct expr *expr;

  if (argc > 1) {
    expr = parse(argv[1]);
    printf("%ld\n", (int64_t)eval(expr));
  } else {
    repl();
  }

  return 0;
}
