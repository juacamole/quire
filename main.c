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
    if (list[i]->d_type == DT_DIR) {
      walk(path);
    } else {
      FILE *f = fopen(path, "r");
      if (f) {
        render(f, stdout, path + root);
        fclose(f);
      } else {
        perror(path);
      }
    }
    free(list[i]);
  }
  free(list);
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "usage: quire <dir>\n");
    return EXIT_FAILURE;
  }
  size_t len = strlen(argv[1]);
  while (len > 1 && argv[1][len - 1] == '/')
    argv[1][--len] = 0;
  root = len + 1;
  walk(argv[1]);
  return EXIT_SUCCESS;
}
