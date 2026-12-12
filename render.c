#include "render.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *out;
static bool in_fence;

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

static void mark(const char *s, size_t n) {
  fputs("<span class=m>", out);
  esc(s, n);
  fputs("</span>", out);
}

static bool heading(const char *s, size_t n) {
  size_t h = 0;
  while (h < n && s[h] == '#')
    h++;
  if (h == 0 || h > 6 || (h < n && s[h] != ' '))
    return false;
  fprintf(out, "<h%zu>", h);
  mark(s, h);
  esc(s + h, n - h);
  fprintf(out, "</h%zu>\n", h);
  return true;
}

static bool quote(const char *s, size_t n) {
  if (!(n > 0 && s[0] == '>'))
    return false;
  fputs("<blockquote>", out);
  mark(s, 1);
  esc(s + 1, n - 1);
  fputs("</blockquote>\n", out);
  return true;
}

static bool fence(const char *s, size_t n) {
  if (strncmp(s, "```", 3) == 0) {
    in_fence = !in_fence;
    fputs(in_fence ? "<pre>" : "", out);
    mark(s, n);
    fputs(in_fence ? "\n" : "</pre>\n", out);
    return true;
  }
  if (!in_fence)
    return false;
  esc(s, n);
  fputc('\n', out);
  return true;
}

static bool list(const char *s, size_t n) {
  size_t i = 0, j, len;
  while (i < n && s[i] == ' ')
    i++;
  j = i;
  while (j < n && isdigit((unsigned char)s[j]))
    j++;
  if (j > i) {
    if (j + 1 >= n || (s[j] != '.' && s[j] != ')') || s[j + 1] != ' ')
      return false;
    len = j - i + 2;
  } else {
    if (i + 1 >= n || (s[i] != '-' && s[i] != '*' && s[i] != '+') ||
        s[i + 1] != ' ')
      return false;
    len = 2;
  }
  fputs("<div>", out);
  esc(s, i);
  mark(s + i, len);
  esc(s + i + len, n - i - len);
  fputs("</div>\n", out);
  return true;
}

static void line(const char *s, size_t n) {
  if (fence(s, n) || heading(s, n) || quote(s, n) || list(s, n))
    return;
  fputs("<div>", out);
  esc(s, n);
  fputs("</div>\n", out);
}

void render(FILE *in, FILE *o) {
  out = o;
  in_fence = false;
  char *buf = NULL;
  size_t cap = 0;
  ssize_t n;
  while ((n = getline(&buf, &cap, in)) != -1) {
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r'))
      buf[--n] = 0;
    line(buf, n);
  }
  if (in_fence)
    fputs("</pre>\n", out);
  free(buf);
}
