#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {

  if (argc != 2) {
    printf("stupid?\n");
    return EXIT_FAILURE;
  }

  DIR *d = opendir(argv[1]);
  if (!d) {
    perror(argv[1]);
    return 1;
  }
  struct dirent *e;
  while ((e = readdir(d)))
    puts(e->d_name);
  closedir(d);
}
