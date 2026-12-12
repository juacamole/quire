#include "render.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t root;

static int md(const struct dirent *e) {
  size_t n = strlen(e->d_name);
  if (e->d_name[0] == '.')
    return 0;
  return e->d_type == DT_DIR || (n > 3 && !strcmp(e->d_name + n - 3, ".md"));
}

static void cat(const char *path) {
  char buf[4096];
  size_t n;
  FILE *f = fopen(path, "r");
  if (!f) {
    perror(path);
    return;
  }
  while ((n = fread(buf, 1, sizeof buf, f)) > 0)
    fwrite(buf, 1, n, stdout);
  fclose(f);
}

static void section(const char *path) {
  const char *rel = path + root;
  FILE *f = fopen(path, "r");
  if (!f) {
    perror(path);
    return;
  }
  fputs("<section id=\"", stdout);
  slug(stdout, rel, strlen(rel) - 3);
  fputs("\">\n", stdout);
  render(f, stdout, rel);
  fputs("</section>\n", stdout);
  fclose(f);
}

static void walk(const char *dir) {
  struct dirent **list;
  char path[4096];
  int n = scandir(dir, &list, md, alphasort);
  if (n < 0) {
    perror(dir);
    return;
  }
  for (int i = 0; i < n; i++) {
    snprintf(path, sizeof path, "%s/%s", dir, list[i]->d_name);
    if (list[i]->d_type == DT_DIR)
      walk(path);
    else
      section(path);
    free(list[i]);
  }
  free(list);
}

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "usage: quire <dir> <style.css> > out.html\n");
    return EXIT_FAILURE;
  }
  size_t len = strlen(argv[1]);
  while (len > 1 && argv[1][len - 1] == '/')
    argv[1][--len] = 0;
  root = len + 1;
  const char *name = strrchr(argv[1], '/');
  name = name ? name + 1 : argv[1];

  fputs("<!doctype html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n<title>",
        stdout);
  html_esc(stdout, name, strlen(name));
  fputs("</title>\n<style>\n", stdout);
  cat(argv[2]);
  fputs("</style>\n</head>\n<body>\n<main>\n", stdout);
  walk(argv[1]);
  fputs("</main>\n</body>\n</html>\n", stdout);
  return EXIT_SUCCESS;
}
