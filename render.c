#include <stdio.h>
#include <stdlib.h>

static FILE *out;

static const char *rep[256] = {
    ['&'] = "&amp;",
    ['<'] = "&lt;",
    ['>'] = "&gt;",
    ['"'] = "&quot;",
};

static void esc(const char *s, size_t n) {
  for (size_t i = 0; i < n; i++) {
    unsigned char c = s[i];
    if (rep[c])
      fputs(rep[c], out);
    else
      fputc(c, out);
  }
}

static void line(const char *s, size_t n) {
  fputs("<div>", out);
  esc(s, n);
  fputs("</div>\n", out);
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
