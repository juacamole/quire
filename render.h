#ifndef RENDER_H
#define RENDER_H

#include <stdio.h>

void render(FILE *in, FILE *out, const char *path);
void slug(FILE *out, const char *s, size_t n);
void html_esc(FILE *out, const char *s, size_t n);

#endif
