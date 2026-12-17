#define _POSIX_C_SOURCE 200809L
#include "7ktel/net_collector.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void make_dir(const char *path)
{
    assert(mkdir(path, 0700) == 0);
}
static void write_file(const char *path, const char *value)
{
    FILE *f = fopen(path, "w");
    assert(f);
    assert(fputs(value, f) >= 0);
    assert(fclose(f) == 0);
}
int main(void)
{
    char temp[] = "/tmp/7ktel-net-XXXXXX";
    char path[512];
    char *root = mkdtemp(temp);
    struct ktel_data_state state;
    assert(root);
    snprintf(path, sizeof(path), "%s/rmnet2", root); make_dir(path);
    snprintf(path, sizeof(path), "%s/rmnet2/statistics", root); make_dir(path);
    snprintf(path, sizeof(path), "%s/rmnet2/operstate", root); write_file(path, "unknown\n");
    snprintf(path, sizeof(path), "%s/rmnet2/flags", root); write_file(path, "0x10003\n");
    snprintf(path, sizeof(path), "%s/rmnet2/carrier", root); write_file(path, "1\n");
    snprintf(path, sizeof(path), "%s/rmnet2/statistics/rx_bytes", root); write_file(path, "12345\n");
    snprintf(path, sizeof(path), "%s/rmnet2/statistics/tx_bytes", root); write_file(path, "6789\n");
    { char ip4[KTEL_DATA_IPV4_MAX+1u], ip6[KTEL_DATA_IPV6_MAX+1u];
      assert(ktel_net_read_addresses("lo", ip4, sizeof(ip4), ip6, sizeof(ip6)) == 0);
      assert(strcmp(ip4, "127.0.0.1") == 0); }
    ktel_data_state_init(&state);
    assert(ktel_net_collect(root, &state) == 0);
    assert(state.interface_state == KTEL_IF_UP);
    assert(strcmp(state.interface_name, "rmnet2") == 0);
    assert(state.rx_bytes == 12345u && state.tx_bytes == 6789u);
    snprintf(path, sizeof(path), "%s/rmnet2/operstate", root); write_file(path, "mystery\n");
    assert(ktel_net_collect(root, &state) == 0);
    assert(state.interface_state == KTEL_IF_UP);
    snprintf(path, sizeof(path), "%s/rmnet2/flags", root); unlink(path);
    snprintf(path, sizeof(path), "%s/rmnet2/carrier", root); unlink(path);
    assert(ktel_net_collect(root, &state) == 0);
    assert(state.interface_state == KTEL_IF_UNKNOWN);
    assert(strcmp(state.interface_name, "rmnet2") == 0);
    assert(state.rx_bytes == 12345u && state.tx_bytes == 6789u);
    snprintf(path, sizeof(path), "%s/rmnet2/operstate", root); write_file(path, "down\n");
    assert(ktel_net_collect(root, &state) == 0);
    assert(state.interface_state == KTEL_IF_DOWN);
    snprintf(path, sizeof(path), "%s/rmnet2/statistics/tx_bytes", root); write_file(path, "not-a-number\n");
    assert(ktel_net_collect(root, &state) != 0);
    assert(state.interface_state == KTEL_IF_UNKNOWN);
    snprintf(path, sizeof(path), "%s/rmnet2/statistics/tx_bytes", root); unlink(path);
    snprintf(path, sizeof(path), "%s/rmnet2/statistics/rx_bytes", root); unlink(path);
    snprintf(path, sizeof(path), "%s/rmnet2/operstate", root); unlink(path);
    snprintf(path, sizeof(path), "%s/rmnet2/statistics", root); rmdir(path);
    snprintf(path, sizeof(path), "%s/rmnet2", root); rmdir(path);
    rmdir(root);
    puts("7ktel network collector tests: PASS");
    return 0;
}
