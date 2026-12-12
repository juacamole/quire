#include "render.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *out;
static bool in_fence, em, st;
static const char *page;
static size_t page_n;

static const char *rep[256] = {
    ['&'] = "&amp;",
    ['<'] = "&lt;",
    ['>'] = "&gt;",
    ['"'] = "&quot;",
};

void html_esc(FILE *o, const char *s, size_t n) {
  for (size_t i = 0; i < n; i++) {
    unsigned char c = s[i];
    if (rep[c])
      fputs(rep[c], o);
    else
      fputc(c, o);
  }
}

static void esc(const char *s, size_t n) {
  html_esc(out, s, n);
}

static void mark(const char *s, size_t n) {
  fputs("<span class=m>", out);
  esc(s, n);
  fputs("</span>", out);
}

static size_t find(const char *s, size_t i, size_t n, char c) {
  while (i < n && s[i] != c)
    i++;
  return i;
}

static bool is_word(unsigned char c) {
  return isalnum(c) || c >= 0x80;
}

void slug(FILE *o, const char *s, size_t n) {
  bool sep = false, any = false;
  for (size_t i = 0; i < n; i++) {
    unsigned char c = s[i];
    if (!is_word(c)) {
      sep = true;
      continue;
    }
    if (sep && any)
      fputc('-', o);
    fputc(c < 0x80 ? tolower(c) : c, o);
    sep = false;
    any = true;
  }
}

static void href(const char *u, size_t n) {
  char buf[4096];
  size_t d = page_n;
  while (d > 0 && page[d - 1] != '/')
    d--;
  while (n > 3 && !strncmp(u, "../", 3) && d > 0) {
    u += 3;
    n -= 3;
    d--;
    while (d > 0 && page[d - 1] != '/')
      d--;
  }
  const char *h = memchr(u, '#', n);
  size_t p = h ? (size_t)(h - u) : n;
  if (n == 0 || u[0] == '/' || memchr(u, ':', n)) {
    esc(u, n);
  } else if (p == 0 || (p > 3 && !strncmp(u + p - 3, ".md", 3))) {
    int len = p ? snprintf(buf, sizeof buf, "%.*s%.*s", (int)d, page, (int)(p - 3), u)
                : snprintf(buf, sizeof buf, "%.*s", (int)page_n, page);
    fputc('#', out);
    slug(out, buf, len < (int)sizeof buf ? (size_t)len : sizeof buf - 1);
    if (h && n - p > 1) {
      fputs("--", out);
      slug(out, h + 1, n - p - 1);
    }
  } else {
    esc(page, d);
    esc(u, n);
  }
}

static void heading_id(const char *s, size_t n) {
  slug(out, page, page_n);
  fputs("--", out);
  slug(out, s, n);
}

static bool parse_link(const char *s, size_t n, size_t i, size_t *j, size_t *k) {
  *j = find(s, i + 1, n, ']');
  if (*j + 1 >= n || s[*j + 1] != '(')
    return false;
  *k = find(s, *j + 2, n, ')');
  return *k < n;
}

static void emph(const char *s, size_t n, size_t i, size_t r) {
  unsigned char c = s[i];
  unsigned char before = i ? s[i - 1] : ' ';
  unsigned char after = i + r < n ? s[i + r] : ' ';
  bool can_close = !isspace(before) && (c == '*' || !is_word(after));
  bool can_open = !isspace(after) && (c == '*' || !is_word(before));
  bool closing = ((r & 1) && em) || ((r & 2) && st);
  if (r > 3 || !(closing ? can_close : can_open)) {
    esc(s + i, r);
    return;
  }
  if (closing) {
    mark(s + i, r);
    if ((r & 1) && em) {
      fputs("</em>", out);
      em = false;
    }
    if ((r & 2) && st) {
      fputs("</strong>", out);
      st = false;
    }
  } else {
    if (r & 2) {
      fputs("<strong>", out);
      st = true;
    }
    if (r & 1) {
      fputs("<em>", out);
      em = true;
    }
    mark(s + i, r);
  }
}

static void anchor(const char *s, size_t i, size_t j, size_t k) {
  fputs("<a href=\"", out);
  href(s + j + 2, k - j - 2);
  fputs("\">", out);
  mark(s + i, 1);
  esc(s + i + 1, j - i - 1);
  mark(s + j, k - j + 1);
  fputs("</a>", out);
}

static void inl(const char *s, size_t n) {
  size_t i = 0, j, k;
  while (i < n) {
    if (s[i] == '`' && (j = find(s, i + 1, n, '`')) < n) {
      fputs("<code>", out);
      mark(s + i, 1);
      esc(s + i + 1, j - i - 1);
      mark(s + j, 1);
      fputs("</code>", out);
      i = j + 1;
    } else if (s[i] == '[' && parse_link(s, n, i, &j, &k)) {
      anchor(s, i, j, k);
      i = k + 1;
    } else if (s[i] == '*' || s[i] == '_') {
      for (j = i; j < n && s[j] == s[i]; j++)
        ;
      emph(s, n, i, j - i);
      i = j;
    } else {
      esc(s + i, 1);
      i++;
    }
  }
  if (em)
    fputs("</em>", out);
  if (st)
    fputs("</strong>", out);
  em = st = false;
}

static bool heading(const char *s, size_t n) {
  size_t h = 0;
  while (h < n && s[h] == '#')
    h++;
  if (h == 0 || h > 6 || (h < n && s[h] != ' '))
    return false;
  fprintf(out, "<h%zu id=\"", h);
  heading_id(s + h, n - h);
  fputs("\"><a class=m href=\"#", out);
  heading_id(s + h, n - h);
  fputs("\">", out);
  esc(s, h);
  fputs("</a>", out);
  inl(s + h, n - h);
  fprintf(out, "</h%zu>\n", h);
  return true;
}

static bool image(const char *s, size_t n) {
  size_t j, k;
  if (n < 2 || s[0] != '!' || !parse_link(s, n, 1, &j, &k))
    return false;
  fputs("<div>", out);
  mark(s, 1);
  inl(s + 1, n - 1);
  fputs("</div>\n<img src=\"", out);
  href(s + j + 2, k - j - 2);
  fputs("\" alt=\"", out);
  esc(s + 2, j - 2);
  fputs("\">\n", out);
  return true;
}

static bool quote(const char *s, size_t n) {
  if (!(n > 0 && s[0] == '>'))
    return false;
  fputs("<blockquote>", out);
  mark(s, 1);
  inl(s + 1, n - 1);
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
  inl(s + i + len, n - i - len);
  fputs("</div>\n", out);
  return true;
}

static void line(const char *s, size_t n) {
  if (fence(s, n) || heading(s, n) || image(s, n) || quote(s, n) || list(s, n))
    return;
  fputs("<div>", out);
  inl(s, n);
  fputs("</div>\n", out);
}

void render(FILE *in, FILE *o, const char *path) {
  size_t len = strlen(path);
  out = o;
  page = path;
  page_n = len > 3 && !strcmp(path + len - 3, ".md") ? len - 3 : len;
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
