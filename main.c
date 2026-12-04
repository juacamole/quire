#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {

  if (argc != 2) {
    printf("stupid?\n");
    return EXIT_FAILURE;
  }
  struct dirent **list;
  int n = scandir(argv[1], &list, NULL, alphasort);
  if (n < 0) {
    perror("quire");
    return 1;
  }

  for (int i = 0; i < n; i++) {
    puts(list[i]->d_name);
    free(list[i]);
  }
  free(list);
}
