#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static int show_cwd(const char *label) {
    char *cwd = getcwd(NULL, 0);
    if (!cwd) { perror("getcwd"); return 1; }
    printf("%s%s\n", label, cwd); free(cwd); return 0;
}
int main(int argc, char *argv[]) {
    if (argc != 2) { fprintf(stderr, "Usage: %s DIRECTORY\n", argv[0]); return 1; }
    if (show_cwd("Before: ")) return 1;
    if (chdir(argv[1]) != 0) { perror("chdir"); return 1; }
    return show_cwd("After:  ");
}
