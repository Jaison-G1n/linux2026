#include <stdio.h>
int main(int argc, char *argv[]) {
    if (argc != 2) { fprintf(stderr, "Usage: %s FILE\n", argv[0]); return 1; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror("fopen"); return 1; }
    int ch;
    while ((ch = fgetc(f)) != EOF) putchar(ch);
    if (ferror(f)) { perror("read"); fclose(f); return 1; }
    if (fclose(f) == EOF) { perror("fclose"); return 1; }
    return 0;
}
