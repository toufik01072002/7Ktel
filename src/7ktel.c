#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/un.h>
#include <unistd.h>

#define VERSION "0.4.0"
#define DT_BASE "/sys/firmware/devicetree/base/mif_pdata"
#define DEFAULT_MODEMD_SOCKET "/run/7ktel/modemd.sock"

static int daemon_status(const char *path)
{
    int fd;
    struct sockaddr_un addr;
    const char request[] = "7KTEL/1 status\n";
    char response[512];
    size_t used = 0;
    if (!path || path[0] != '/' || strlen(path) >= sizeof(addr.sun_path)) {
        fprintf(stderr, "Invalid daemon socket path\n");
        return 2;
    }
    fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) { perror("socket"); return 1; }
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, path, strlen(path) + 1);
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        perror("connect 7ktel-modemd");
        close(fd);
        return 1;
    }
    if (send(fd, request, sizeof(request) - 1, MSG_NOSIGNAL) < 0) {
        perror("send");
        close(fd);
        return 1;
    }
    while (used < sizeof(response) - 1) {
        ssize_t n = recv(fd, response + used, sizeof(response) - 1 - used, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) { perror("recv"); close(fd); return 1; }
        if (n == 0) break;
        used += (size_t)n;
        if (memchr(response, '\n', used)) break;
    }
    close(fd);
    if (!used) { fprintf(stderr, "Empty response from 7ktel-modemd\n"); return 1; }
    response[used] = '\0';
    fputs(response, stdout);
    return strstr(response, "\"api_version\":\"1\"") ? 0 : 1;
}

static int read_value(const char *path, char *out, size_t cap)
{
    FILE *fp;
    size_t n;
    if (cap < 2) return -1;
    fp = fopen(path, "rb");
    if (!fp) return -1;
    n = fread(out, 1, cap - 1, fp);
    if (ferror(fp)) { fclose(fp); return -1; }
    fclose(fp);
    while (n && (out[n - 1] == '\0' || out[n - 1] == '\n' ||
                 out[n - 1] == '\r' || out[n - 1] == ' '))
        --n;
    out[n] = '\0';
    return 0;
}

static void dt_string(const char *label, const char *property)
{
    char path[256], value[128];
    snprintf(path, sizeof(path), "%s/%s", DT_BASE, property);
    if (read_value(path, value, sizeof(value)) == 0)
        printf("%-16s %s\n", label, value);
    else
        printf("%-16s unavailable\n", label);
}

static void dt_u32(const char *label, const char *property)
{
    char path[256];
    unsigned char b[4];
    FILE *fp;
    unsigned int v;
    snprintf(path, sizeof(path), "%s/%s", DT_BASE, property);
    fp = fopen(path, "rb");
    if (!fp) { printf("%-16s unavailable\n", label); return; }
    if (fread(b, 1, sizeof(b), fp) != sizeof(b)) {
        printf("%-16s unreadable\n", label);
        fclose(fp);
        return;
    }
    fclose(fp);
    v = ((unsigned int)b[0] << 24) | ((unsigned int)b[1] << 16) |
        ((unsigned int)b[2] << 8) | b[3];
    printf("%-16s 0x%08x (%u)\n", label, v, v);
}

static void show_devices(void)
{
    static const char *const devs[] = {
        "umts_ipc0", "umts_ipc1", "umts_router", "umts_rfs0",
        "umts_cass", "umts_csd", "umts_dm0", "umts_boot0",
        "umts_ramdump0", "umts_atc0", "smd4", "umts_ciq0",
        "multipdp", "multipdp_hiprio"
    };
    size_t i;
    char path[256];
    puts("\n== Modem device nodes (existence only) ==");
    for (i = 0; i < sizeof(devs) / sizeof(devs[0]); ++i) {
        snprintf(path, sizeof(path), "/dev/%s", devs[i]);
        printf("%-18s %s\n", devs[i],
               access(path, F_OK) == 0 ? "present" : "absent");
    }
}

static void show_addresses(const char *ifname)
{
    struct ifaddrs *list = NULL, *it;
    if (getifaddrs(&list) != 0) return;
    for (it = list; it; it = it->ifa_next) {
        char addr[INET6_ADDRSTRLEN];
        const void *src = NULL;
        int family;
        if (!it->ifa_addr || strcmp(it->ifa_name, ifname) != 0) continue;
        family = it->ifa_addr->sa_family;
        if (family == AF_INET)
            src = &((struct sockaddr_in *)it->ifa_addr)->sin_addr;
        else if (family == AF_INET6)
            src = &((struct sockaddr_in6 *)it->ifa_addr)->sin6_addr;
        else
            continue;
        if (inet_ntop(family, src, addr, sizeof(addr))) printf(" %s", addr);
    }
    freeifaddrs(list);
}

static void show_network(void)
{
    unsigned int i;
    char name[16], path[256], state[32], carrier[32], rx[32], tx[32];
    puts("\n== rmnet interfaces (read-only observation) ==");
    for (i = 0; i < 8; ++i) {
        snprintf(name, sizeof(name), "rmnet%u", i);
        snprintf(path, sizeof(path), "/sys/class/net/%s/operstate", name);
        if (read_value(path, state, sizeof(state)) != 0) strcpy(state, "absent");
        snprintf(path, sizeof(path), "/sys/class/net/%s/carrier", name);
        if (read_value(path, carrier, sizeof(carrier)) != 0) strcpy(carrier, "?");
        snprintf(path, sizeof(path), "/sys/class/net/%s/statistics/rx_packets", name);
        if (read_value(path, rx, sizeof(rx)) != 0) strcpy(rx, "?");
        snprintf(path, sizeof(path), "/sys/class/net/%s/statistics/tx_packets", name);
        if (read_value(path, tx, sizeof(tx)) != 0) strcpy(tx, "?");
        printf("%-8s state=%-8s carrier=%-3s rx=%-10s tx=%-10s",
               name, state, carrier, rx, tx);
        show_addresses(name);
        putchar('\n');
    }
}

static int is_pid_name(const char *name)
{
    const unsigned char *p = (const unsigned char *)name;
    if (!*p) return 0;
    while (*p) {
        if (!isdigit(*p)) return 0;
        ++p;
    }
    return 1;
}

static void read_process_name(const char *pid_path, char *name, size_t cap)
{
    char path[PATH_MAX];
    FILE *fp;
    snprintf(path, sizeof(path), "%s/comm", pid_path);
    fp = fopen(path, "r");
    if (!fp) {
        snprintf(name, cap, "?");
        return;
    }
    if (!fgets(name, (int)cap, fp))
        snprintf(name, cap, "?");
    fclose(fp);
    name[strcspn(name, "\r\n")] = '\0';
}

static int is_target_ipc(const char *target)
{
    static const char *const nodes[] = {
        "/dev/umts_ipc0", "/dev/umts_ipc1"
    };
    size_t i;
    for (i = 0; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
        size_t n = strlen(nodes[i]);
        if (strncmp(target, nodes[i], n) == 0 &&
            (target[n] == '\0' ||
             strcmp(target + n, " (deleted)") == 0))
            return 1;
    }
    return 0;
}

static int show_ipc_node_metadata(void)
{
    static const char *const nodes[] = {
        "/dev/umts_ipc0", "/dev/umts_ipc1"
    };
    size_t i;
    int valid = 1;

    puts("\n== IPC device-node metadata (lstat only) ==");
    for (i = 0; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
        struct stat st;
        if (lstat(nodes[i], &st) != 0) {
            printf("%-18s unavailable (errno=%d)\n", nodes[i], errno);
            valid = 0;
            continue;
        }
        if (!S_ISCHR(st.st_mode)) {
            printf("%-18s present but not a character device (mode=%04o)\n",
                   nodes[i], (unsigned int)(st.st_mode & 07777));
            valid = 0;
            continue;
        }
        printf("%-18s char major=%u minor=%u mode=%04o uid=%u gid=%u\n",
               nodes[i], (unsigned int)major(st.st_rdev),
               (unsigned int)minor(st.st_rdev),
               (unsigned int)(st.st_mode & 07777),
               (unsigned int)st.st_uid, (unsigned int)st.st_gid);
    }
    return valid;
}

/* Read-only /proc symlink audit; modem endpoints are never opened. */
static int show_ownership(void)
{
    DIR *proc = opendir("/proc");
    struct dirent *pe;
    unsigned int matches = 0, inaccessible = 0;
    int metadata_ok;
    puts("7Ktel — read-only RIL ownership audit");
    puts("Targets: /dev/umts_ipc0 and /dev/umts_ipc1");
    metadata_ok = show_ipc_node_metadata();
    if (!proc) {
        puts("Result: /proc unavailable");
        puts("VERDICT: BLOCKED");
        puts("Safety: modem nodes were not opened.");
        return 1;
    }
    while ((pe = readdir(proc)) != NULL) {
        char pid_path[PATH_MAX], comm[128], fd_path[PATH_MAX];
        DIR *fds;
        struct dirent *fe;
        if (!is_pid_name(pe->d_name)) continue;
        if (snprintf(pid_path, sizeof(pid_path), "/proc/%s", pe->d_name) >= (int)sizeof(pid_path)) continue;
        read_process_name(pid_path, comm, sizeof(comm));
        if (snprintf(fd_path, sizeof(fd_path), "%s/fd", pid_path) >= (int)sizeof(fd_path)) continue;
        fds = opendir(fd_path);
        if (!fds) { ++inaccessible; continue; }
        while ((fe = readdir(fds)) != NULL) {
            char link_path[PATH_MAX], target[PATH_MAX];
            ssize_t n;
            if (fe->d_name[0] == '.') continue;
            if (snprintf(link_path, sizeof(link_path), "%s/%s", fd_path, fe->d_name) >= (int)sizeof(link_path)) continue;
            n = readlink(link_path, target, sizeof(target) - 1);
            if (n < 0) continue;
            target[n] = '\0';
            if (is_target_ipc(target)) {
                printf("pid=%s comm=%s fd=%s target=%s\n", pe->d_name, comm, fe->d_name, target);
                ++matches;
            }
        }
        closedir(fds);
    }
    closedir(proc);
    if (!matches) puts("No visible process currently holds either IPC node.");
    printf("Matching descriptors: %u\nProcess fd directories not inspected: %u\n", matches, inaccessible);
    puts("Safety: modem nodes were not opened.");
    if (metadata_ok && matches == 0 && inaccessible == 0) {
        puts("VERDICT: SAFE");
        puts("SAFE is point-in-time only; it does not reserve the devices.");
        return 0;
    }
    puts("VERDICT: BLOCKED");
    puts("Caution: resolve missing/invalid nodes, holders, or incomplete /proc inspection.");
    return 1;
}

static void status(void)
{
    puts("7Ktel — read-only modem inventory");
    puts("\n== Modem platform (Device Tree) ==");
    dt_string("compatible", "compatible");
    dt_string("platform", "mif,name");
    dt_string("link", "mif,link_name");
    dt_u32("IPC version", "mif,ipc_version");
    dt_u32("I/O devices", "mif,num_iodevs");
    show_devices();
    show_network();
    puts("\nSafety: no modem node opened; no network configuration changed.");
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "daemon-status") == 0) {
        if (argc > 3) {
            fprintf(stderr, "Usage: %s daemon-status [ABSOLUTE_SOCKET_PATH]\n", argv[0]);
            return 2;
        }
        return daemon_status(argc == 3 ? argv[2] : DEFAULT_MODEMD_SOCKET);
    }
    if (argc != 2) {
        fprintf(stderr, "Usage: %s status|ownership|version|daemon-status [SOCKET]\n", argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "version") == 0) { puts("7Ktel " VERSION); return 0; }
    if (strcmp(argv[1], "status") == 0) { status(); return 0; }
    if (strcmp(argv[1], "ownership") == 0) return show_ownership();
    fprintf(stderr, "Unknown command: %s\n", argv[1]);
    return 2;
}
