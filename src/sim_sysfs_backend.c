#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "7ktel/sim_sysfs_backend.h"
int ktel_sim_sysfs_read_detect(const char *path, int *value)
{
    FILE *file;
    char buffer[32];
    char *cursor;
    char *end;
    long parsed;
    if (!path || !path[0] || !value) return -1;
    file = fopen(path, "r");
    if (!file) return -1;
    if (!fgets(buffer, sizeof(buffer), file)) { fclose(file); return -1; }
    if (!feof(file) && fgetc(file) != EOF) { fclose(file); return -1; }
    if (ferror(file)) { fclose(file); return -1; }
    fclose(file);
    cursor = buffer;
    while (isspace((unsigned char)*cursor)) ++cursor;
    errno = 0;
    parsed = strtol(cursor, &end, 10);
    if (errno || end == cursor || (parsed != 0 && parsed != 1)) return -1;
    while (isspace((unsigned char)*end)) ++end;
    if (*end != '\0') return -1;
    *value = (int)parsed;
    return 0;
}
