#include <stdio.h>
#include <stdlib.h>

static FILE *out;

static void line(const char *s, size_t n) {
  fwrite(s, 1, n, out);
  fputc('\n', out);
}

void render(FILE *in, FILE *o) {
  out = o;
  char *buf = NULL;
  size_t cap = 0;
  ssize_t n;
  while ((n = getline(&buf, &cap, in)) != -1) {
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r'))
      buf[--n] = 0;
    line(buf, n);
  }
  free(buf);
}
