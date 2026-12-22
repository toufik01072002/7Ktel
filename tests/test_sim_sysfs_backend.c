#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "7ktel/sim_sysfs_backend.h"
static void check_value(const char *path, const char *contents, int expected, int ok)
{
    FILE *file = fopen(path, "w");
    int value = 77;
    assert(file != NULL);
    assert(fputs(contents, file) >= 0);
    assert(fclose(file) == 0);
    if (ok) {
        assert(ktel_sim_sysfs_read_detect(path, &value) == 0);
        assert(value == expected);
    } else {
        assert(ktel_sim_sysfs_read_detect(path, &value) == -1);
        assert(value == 77);
    }
}
int main(void)
{
    char path[] = "/tmp/7ktel-sim-detect-XXXXXX";
    int fd = mkstemp(path);
    int value = 77;
    assert(fd >= 0);
    close(fd);
    check_value(path, "1\n", 1, 1);
    check_value(path, " 0 \n", 0, 1);
    check_value(path, "2\n", 0, 0);
    check_value(path, "1x\n", 0, 0);
    check_value(path, "\n", 0, 0);
    assert(ktel_sim_sysfs_read_detect("/no/such/7ktel-sim-detect", &value) == -1);
    unlink(path);
    puts("SIM sysfs backend tests passed");
    return 0;
}
