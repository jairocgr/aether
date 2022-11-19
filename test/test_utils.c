
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_utils.h"

void endtest(char *file)
{
  printf("\033[1m%s\033[0m: test ok ✔\n", file);
}

void dd(char *msg, ...)
{
  char output[1024] = "", ch;

  va_list args;
  va_start(args, msg);
  vsnprintf(output, sizeof(output), msg, args);
  va_end(args);

  for (int i = 0; i < strlen(output); i++) {
    ch = output[i];

    if (i == (strlen(output) - 1)) {
      printf("%c", ch);
    } else if (ch == 10) {
      printf("{lf}");
    } else if (ch == 13) {
      printf("{cr}");
    } else if (ch == 0x07) {
      printf("{beep}");
    } else if (ch == 0x0C) {
      printf("{pbrk}");
    } else if (ch == 13) {
      printf("{cr}");
    } else {
      printf("%c", ch);
    }
  }

  fflush(stdout);
}

void fail_err(error *err, int line, char *file, const char *fn)
{
  fprintf(stderr, "\n");
  fprintf(stderr, "\n");
  fprintf(stderr, " \033[1;41m%s\033[0m: error %s (code=%i)\n", fn, err->label, err->code);
  fprintf(stderr, "  %s", err->message);
  if (err->no != 0) {
    fprintf(stderr, " (errno=%i \"%s\")", err->no, strerror(err->no));
  }
  fprintf(stderr, "\n");
  fprintf(stderr, "  -> '%s:%i'\n", file, line);
  fprintf(stderr, "\n");
  exit(1);
}

void assert_str_equals(char *g, char *e, int line, char *file, const char *fn) {
  if (strcmp(g, e) == 0) {} else {
    fprintf(stderr, "\n");
    fprintf(stderr, "\n");
    fprintf(stderr, " \033[1;41m%s\033[0m: strings not equals!\n", fn);
    fprintf(stderr, "   given:    \"%s\"\n", g);
    fprintf(stderr, "   expected: \"%s\"\n", e);
    fprintf(stderr, "\n");
    fprintf(stderr, "  -> '%s:%i'\n", file, line);
    fprintf(stderr, "\n");
    exit(1);
  }
}

void assert_null(void *v, int line, char *file, const char *fn) {
  if (v == NULL) {} else {
    fprintf(stderr, "\n");
    fprintf(stderr, "\n");
    fprintf(stderr, " \033[1;41m%s\033[0m: expected a null pointer!\n", fn);
    fprintf(stderr, "  -> '%s:%i'\n", file, line);
    fprintf(stderr, "\n");
    exit(1);
  }
}

void assert_true(int v, int line, char *file, const char *fn) {
  if (v) {} else {
    fprintf(stderr, "\n");
    fprintf(stderr, "\n");
    fprintf(stderr, " \033[1;41m%s\033[0m: expected a boolean TRUE!\n", fn);
    fprintf(stderr, "  -> '%s:%i'\n", file, line);
    fprintf(stderr, "\n");
    exit(1);
  }
}

void assert_false(int v, int line, char *file, const char *fn) {
  if (v) {
    fprintf(stderr, "\n");
    fprintf(stderr, "\n");
    fprintf(stderr, " \033[1;41m%s\033[0m: expected a boolean FALSE!\n", fn);
    fprintf(stderr, "  -> '%s:%i'\n", file, line);
    fprintf(stderr, "\n");
    exit(1);
  }
}

void fail(char *reason, int line, char *file, const char *fn, ...)
{
  char output[256];

  va_list args;
  va_start(args, fn);
  vsnprintf(output, sizeof(output), reason, args);
  va_end(args);

  fprintf(stderr, "\n");
  fprintf(stderr, "\n");
  fprintf(stderr, " \033[1;41m%s\033[0m: %s!\n", fn, output);
  fprintf(stderr, "  -> '%s:%i'\n", file, line);
  fprintf(stderr, "\n");
  exit(1);
}
