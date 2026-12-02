#include <dirent.h>
#include <errno.h>
#include <stdio.h>
int main(void) {
    DIR *dir = opendir(".");
    if (!dir) { perror("opendir"); return 1; }
    struct dirent *entry;
    errno = 0;
    while ((entry = readdir(dir)) != NULL) puts(entry->d_name);
    if (errno) { perror("readdir"); closedir(dir); return 1; }
    if (closedir(dir) != 0) { perror("closedir"); return 1; }
    return 0;
}
