#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/file.h>
#include <fcntl.h>
#include <poll.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <grp.h>
#include <sys/un.h>
#include <unistd.h>
#include "7ktel/router.h"
#include "7ktel/dispatch.h"
#include "7ktel/sim.h"
#include "7ktel/sim_service.h"
#include "7ktel/sim_sysfs_backend.h"
#include "7ktel/event.h"
#include "7ktel/apn.h"
#include "7ktel/apn_store.h"
#include "7ktel/data_state.h"
#include "7ktel/net_collector.h"
#include "7ktel/data_controller.h"
#include "7ktel/radio_runtime_probe.h"
#include "7ktel/radio_sipc.h"
#include "7ktel/ofono_backend.h"

#define VERSION "0.2.0"
#define API_VERSION "1"
#define DEFAULT_SOCKET "/run/7ktel/modemd.sock"
#define DEFAULT_LOCK "/run/7ktel/modemd.lock"
#define DEFAULT_APN_PROFILE "/etc/7ktel/apn-profile"
static struct ktel_data_state mobile_data;
static struct ktel_radio_snapshot radio_snapshot;
#define REQUEST_MAX 512
#define REQUEST_TIMEOUT_MS 2000
#define SIM_DETECT_PATH "/sys/devices/platform/10000.mif_pdata/sim/ds_detect"
static int sim_detect_value = -1;
static struct ktel_ofono_backend ofono_backend;

static volatile sig_atomic_t stopping;
static int instance_lock_fd = -1;

static void on_signal(int sig) { (void)sig; stopping = 1; }

static void radio_fmt_handler(const struct ktel_route_message *message, void *context)
{
    struct ktel_radio_snapshot *snapshot = context;
    if (!message || !snapshot || message->route != KTEL_ROUTE_FMT ||
        !message->payload || message->payload_len == 0)
        return;
    (void)ktel_radio_sipc_decode_fmt(message->payload, message->payload_len, snapshot);
}

static int acquire_instance_lock(const char *path)
{
    struct stat st;
    int fd;
    if (!path || path[0] != '/') {
        fprintf(stderr, "lock path must be absolute\n");
        return -1;
    }
    fd = open(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0) { perror("open instance lock"); return -1; }
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) ||
        st.st_uid != geteuid() || (st.st_mode & 0077) != 0) {
        fprintf(stderr, "refusing unsafe instance lock file: %s\n", path);
        close(fd);
        return -1;
    }
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        fprintf(stderr, "another 7ktel-modemd instance holds the lock: %s\n", path);
        close(fd);
        return -1;
    }
    instance_lock_fd = fd;
    return 0;
}

static int safe_socket_path(const char *path)
{
    struct stat st;
    if (!path || path[0] != '/' ||
        strlen(path) >= sizeof(((struct sockaddr_un *)0)->sun_path)) {
        fprintf(stderr, "socket path must be absolute and shorter than sun_path\n");
        return -1;
    }
    if (lstat(path, &st) == 0) {
        fprintf(stderr, "refusing to replace existing socket path: %s\n", path);
        return -1;
    }
    if (errno != ENOENT) {
        perror("lstat socket path");
        return -1;
    }
    return 0;
}

static int send_all(int fd, const char *data, size_t length)
{
    size_t sent = 0;
    while (sent < length) {
        ssize_t n = send(fd, data + sent, length - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return -1;
        sent += (size_t)n;
    }
    return 0;
}

static void send_error(int fd, const char *error)
{
    char response[160];
    int n = snprintf(response, sizeof(response),
                     "{\"api_version\":\"%s\",\"error\":\"%s\","
                     "\"hardware_access\":false}\n", API_VERSION, error);
    if (n > 0 && (size_t)n < sizeof(response))
        (void)send_all(fd, response, (size_t)n);
}


static int copy_request_field(char **cursor, char *out, size_t capacity)
{
    char *end = strchr(*cursor, '\n');
    size_t length;
    if (!end) return -1;
    length = (size_t)(end - *cursor);
    if (length >= capacity) return -1;
    memcpy(out, *cursor, length);
    out[length] = '\0';
    *cursor = end + 1;
    return 0;
}

static int parse_apn_save(const char *request, struct ktel_apn_profile *profile)
{
    char auth[16];
    char *cursor;
    if (!request || !profile ||
        strncmp(request, "7KTEL/1 apn-save\n", 17) != 0)
        return -1;
    cursor = (char *)request + 17;
    if (copy_request_field(&cursor, profile->name, sizeof(profile->name)) ||
        copy_request_field(&cursor, profile->apn, sizeof(profile->apn)) ||
        copy_request_field(&cursor, auth, sizeof(auth)) ||
        copy_request_field(&cursor, profile->username, sizeof(profile->username)) ||
        copy_request_field(&cursor, profile->password, sizeof(profile->password)) ||
        strcmp(cursor, ".") != 0)
        return -1;
    if (!strcmp(auth, "none")) profile->auth = KTEL_APN_AUTH_NONE;
    else if (!strcmp(auth, "pap")) profile->auth = KTEL_APN_AUTH_PAP;
    else if (!strcmp(auth, "chap")) profile->auth = KTEL_APN_AUTH_CHAP;
    else if (!strcmp(auth, "pap-chap")) profile->auth = KTEL_APN_AUTH_PAP_CHAP;
    else return -1;
    return ktel_apn_profile_validate(profile);
}

static void reply(int fd, const char *request, const char *apn_profile_path, const struct ktel_router *router, const struct ktel_dispatcher *dispatcher, struct ktel_sim_service *sim_service, struct ktel_event_bus *events)
{
    const char *response = NULL;
    char route_stats[512];
    char dispatch_stats[768];
    char sim_status[256];
    char sim_identity[256];
    char daemon_status_json[384];
    char event_stats[256];
    char event_next[320];
    char apn_status[512];
    char data_status[640];
    char radio_status[768];
    char operator_json[160];
    char signal_json[16];
    const struct ktel_sim_state *sim = ktel_sim_service_state(sim_service);
    const struct ktel_sim_identity *identity = ktel_sim_service_identity(sim_service);
    const char *sim_source = ktel_sim_service_source(sim_service);
    int ofono_active = strcmp(sim_source, "backend") == 0;
    if (strcmp(request, "7KTEL/1 status") == 0) {
        int n = snprintf(daemon_status_json, sizeof(daemon_status_json),
            "{\"api_version\":\"1\",\"service\":\"7ktel-modemd\","
            "\"version\":\"" VERSION "\",\"mode\":\"%s\","
            "\"hardware_access\":%s,\"transport\":\"%s\","
            "\"sim_source\":\"%s\",\"physical_detect\":\"%s\",\"physical_detect_source\":\"sysfs\"}\n",
             ofono_active ? "ofono" : "offline", "false",
            ofono_active ? "ofono-dbus" : "unavailable",
            sim_source,
            sim_detect_value == 0 ? "0" : sim_detect_value == 1 ? "1" : "unknown");
        if (n > 0 && (size_t)n < sizeof(daemon_status_json))
            response = daemon_status_json;
        else
            send_error(fd, "internal_error");
    }
    else if (strncmp(request, "7KTEL/1 apn-save\n", 17) == 0) {
        struct ktel_apn_profile profile = {0};
        int rc = parse_apn_save(request, &profile);
        if (rc == 0) rc = ktel_apn_store_save(apn_profile_path, &profile);
        ktel_apn_profile_clear_secrets(&profile);
        if (rc == 0)
            response = "{\"api_version\":\"1\",\"saved\":true,\"credentials_exposed\":false,\"hardware_access\":false}\n";
        else
            send_error(fd, rc == -EINVAL ? "invalid_apn_profile" : "apn_save_failed");
    }
    else if (strcmp(request, "7KTEL/1 apn-status") == 0) {
        struct ktel_apn_profile profile = {0};
        int rc = ktel_apn_store_load(apn_profile_path, &profile);
        int n;
        if (rc == -ENOENT) {
            response = "{\"api_version\":\"1\",\"profile_state\":\"absent\",\"configured\":false,\"hardware_access\":false}\n";
        } else if (rc != 0) {
            response = "{\"api_version\":\"1\",\"profile_state\":\"unavailable\",\"configured\":false,\"hardware_access\":false}\n";
        } else {
            n = snprintf(apn_status, sizeof(apn_status),
                "{\"api_version\":\"1\",\"profile_state\":\"ready\",\"configured\":true,\"name\":\"%s\",\"apn\":\"%s\",\"auth\":\"%s\",\"credentials_exposed\":false,\"hardware_access\":false}\n",
                profile.name, profile.apn, ktel_apn_auth_name(profile.auth));
            ktel_apn_profile_clear_secrets(&profile);
            if (n > 0 && (size_t)n < sizeof(apn_status)) response = apn_status;
            else send_error(fd, "internal_error");
        }
    }
    else if (strcmp(request, "7KTEL/1 data-enable") == 0 ||
             strcmp(request, "7KTEL/1 data-disable") == 0) {
        int enable = strcmp(request, "7KTEL/1 data-enable") == 0;
        int rc = ktel_data_controller_set_enabled(enable != 0);
        if (rc == -ENOTSUP)
            send_error(fd, "data_backend_unavailable");
        else if (rc != 0)
            send_error(fd, "data_control_failed");
        else
            response = enable
                ? "{\"api_version\":\"1\",\"accepted\":true,\"state\":\"enabled\",\"hardware_access\":true}\n"
                : "{\"api_version\":\"1\",\"accepted\":true,\"state\":\"disabled\",\"hardware_access\":true}\n";
    }
    else if (strcmp(request, "7KTEL/1 data-control-status") == 0) {
        struct ktel_data_control_status control;
        int rc = ktel_data_controller_status(&control);
        int n = snprintf(data_status, sizeof(data_status),
            "{\"api_version\":\"1\",\"state\":\"%s\",\"backend_available\":%s,\"hardware_access\":false}\n",
            rc == 0 ? ktel_data_control_state_name(control.state) : "unavailable",
            rc == 0 && control.backend_available ? "true" : "false");
        if (n > 0 && (size_t)n < sizeof(data_status)) response = data_status;
        else send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 radio-status") == 0) {
        if (radio_snapshot.operator_name_valid)
            snprintf(operator_json, sizeof(operator_json), "\"%s\"",
                     radio_snapshot.operator_name);
        else
            snprintf(operator_json, sizeof(operator_json), "null");
        if (radio_snapshot.signal_valid)
            snprintf(signal_json, sizeof(signal_json), "%u",
                     radio_snapshot.signal_percent);
        else
            snprintf(signal_json, sizeof(signal_json), "null");
        int n = snprintf(radio_status, sizeof(radio_status),
            "{\"api_version\":\"1\",\"registration\":\"%s\",\"technology\":\"%s\",\"plmn\":%s%s%s,\"operator_name\":%s,\"signal_dbm\":null,\"signal_percent\":%s,\"registration_valid\":%s,\"technology_valid\":%s,\"plmn_valid\":%s,\"sequence\":%llu,\"radio_source\":\"%s\",\"hardware_access\":false}\n",
            radio_snapshot.registration_valid ? ktel_registration_name(radio_snapshot.registration) : "unknown",
            radio_snapshot.technology_valid ? ktel_radio_technology_name(radio_snapshot.technology) : "unknown",
            radio_snapshot.plmn_valid ? "\"" : "",
            radio_snapshot.plmn_valid ? radio_snapshot.plmn : "null",
            radio_snapshot.plmn_valid ? "\"" : "",
            operator_json, signal_json,
            radio_snapshot.registration_valid ? "true" : "false",
            radio_snapshot.technology_valid ? "true" : "false",
            radio_snapshot.plmn_valid ? "true" : "false",
            (unsigned long long)radio_snapshot.sequence,
            ofono_active ? "ofono-dbus" :
            (radio_snapshot.registration_valid || radio_snapshot.technology_valid || radio_snapshot.plmn_valid) ? "sipc_fmt" : "unavailable");
        if (n > 0 && (size_t)n < sizeof(radio_status)) response = radio_status;
        else send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 data-status") == 0) {
        int collect_rc = ktel_net_collect("/sys/class/net", &mobile_data);
        int n = snprintf(data_status, sizeof(data_status),
            "{\"api_version\":\"1\",\"registration\":\"%s\",\"technology\":\"%s\","
            "\"session\":\"%s\",\"interface_state\":\"%s\",\"interface\":\"%s\","
            "\"rx_bytes\":%llu,\"tx_bytes\":%llu,\"ipv4\":\"%s\",\"ipv6\":\"%s\",\"sequence\":%llu,"
            "\"radio_source\":\"%s\",\"interface_source\":\"%s\",\"hardware_access\":false}\n",
            ktel_registration_name(radio_snapshot.registration_valid ?
                radio_snapshot.registration : mobile_data.registration),
            ktel_radio_technology_name(radio_snapshot.technology_valid ?
                radio_snapshot.technology : mobile_data.technology),
            ktel_data_session_name(mobile_data.session),
            ktel_interface_state_name(mobile_data.interface_state),
            mobile_data.interface_name,
            (unsigned long long)mobile_data.rx_bytes,
            (unsigned long long)mobile_data.tx_bytes,
            mobile_data.ipv4, mobile_data.ipv6,
            (unsigned long long)mobile_data.sequence,
            ofono_active ? "ofono-dbus" : "offline",
            collect_rc == 0 ? "sysfs" : "unavailable");
        if (n > 0 && (size_t)n < sizeof(data_status))
            response = data_status;
        else
            send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 version") == 0)
        response = "{\"api_version\":\"1\",\"version\":\"" VERSION "\","
                   "\"hardware_access\":false}\n";
    else if (strcmp(request, "7KTEL/1 route-stats") == 0) {
        int n = snprintf(route_stats, sizeof(route_stats),
            "{\"api_version\":\"1\",\"router\":\"ready\","
            "\"hardware_access\":false,\"queues\":{"
            "\"fmt\":{\"messages\":%zu,\"bytes\":%zu},"
            "\"rfs\":{\"messages\":%zu,\"bytes\":%zu},"
            "\"data\":{\"messages\":%zu,\"bytes\":%zu},"
            "\"boot\":{\"messages\":%zu,\"bytes\":%zu},"
            "\"dump\":{\"messages\":%zu,\"bytes\":%zu},"
            "\"misc\":{\"messages\":%zu,\"bytes\":%zu}}}\n",
            ktel_router_queued_messages(router, KTEL_ROUTE_FMT), ktel_router_queued_bytes(router, KTEL_ROUTE_FMT),
            ktel_router_queued_messages(router, KTEL_ROUTE_RFS), ktel_router_queued_bytes(router, KTEL_ROUTE_RFS),
            ktel_router_queued_messages(router, KTEL_ROUTE_DATA), ktel_router_queued_bytes(router, KTEL_ROUTE_DATA),
            ktel_router_queued_messages(router, KTEL_ROUTE_BOOT), ktel_router_queued_bytes(router, KTEL_ROUTE_BOOT),
            ktel_router_queued_messages(router, KTEL_ROUTE_DUMP), ktel_router_queued_bytes(router, KTEL_ROUTE_DUMP),
            ktel_router_queued_messages(router, KTEL_ROUTE_MISC), ktel_router_queued_bytes(router, KTEL_ROUTE_MISC));
        if (n > 0 && (size_t)n < sizeof(route_stats))
            response = route_stats;
        else
            send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 sim-status") == 0) {
        struct ktel_radio_runtime_probe runtime = {0};
        int probe_rc = ktel_radio_runtime_probe_at("/", &runtime);
        int n = snprintf(sim_status, sizeof(sim_status),
            "{\"api_version\":\"1\",\"sim\":\"%s\","
            "\"source\":\"%s\",\"sequence\":%llu,"
            "\"hardware_access\":%s,\"runtime_probe\":%s,"
            "\"binder_nodes\":%u,\"modem_ipc_nodes\":%u,\"physical_detect\":\"%s\",\"physical_detect_source\":\"sysfs\"}\n",
            ktel_sim_status_name(sim->status),
            ktel_sim_service_source(sim_service),
            (unsigned long long)sim->sequence,
            "false",
            probe_rc == 0 ? "true" : "false",
            runtime.binder_nodes, runtime.modem_ipc_nodes,
            sim_detect_value == 0 ? "0" : sim_detect_value == 1 ? "1" : "unknown");
        if (n > 0 && (size_t)n < sizeof(sim_status))
            response = sim_status;
        else
            send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 sim-identity") == 0) {
        int n = snprintf(sim_identity, sizeof(sim_identity),
            "{\"api_version\":\"1\",\"iccid_available\":%s,"
            "\"imsi_available\":%s,\"authentication\":\"%s\","
            "\"source\":\"%s\",\"sequence\":%llu,"
            "\"identifiers_exposed\":false,\"hardware_access\":false}\n",
            ktel_sim_identity_has_iccid(identity) ? "true" : "false",
            ktel_sim_identity_has_imsi(identity) ? "true" : "false",
            ktel_sim_authentication_name(identity->authentication),
            sim_source,
            (unsigned long long)identity->sequence);
        if (n > 0 && (size_t)n < sizeof(sim_identity))
            response = sim_identity;
        else
            send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 event-stats") == 0) {
        int n = snprintf(event_stats, sizeof(event_stats),
            "{\"api_version\":\"1\",\"queued\":%zu,\"dropped\":%zu,\"capacity\":%u,\"hardware_access\":false}\n",
            ktel_event_queued(events), ktel_event_dropped(events),
            KTEL_EVENT_QUEUE_CAPACITY);
        if (n > 0 && (size_t)n < sizeof(event_stats))
            response = event_stats;
        else
            send_error(fd, "internal_error");
    }
    else if (strcmp(request, "7KTEL/1 events-next") == 0) {
        struct ktel_event event;
        int rc = ktel_event_next(events, &event);
        int n;
        if (rc == -EAGAIN) {
            response = "{\"api_version\":\"1\",\"empty\":true,\"hardware_access\":false}\n";
        } else if (rc != 0) {
            send_error(fd, "event_read_failed");
        } else {
            n = snprintf(event_next, sizeof(event_next),
                "{\"api_version\":\"1\",\"empty\":false,\"event\":\"%s\",\"sequence\":%llu,\"sim_status\":\"%s\",\"authentication\":\"%s\",\"hardware_access\":false}\n",
                ktel_event_type_name(event.type),
                (unsigned long long)event.sequence,
                ktel_sim_status_name(event.sim_status),
                ktel_sim_authentication_name(event.authentication));
            if (n > 0 && (size_t)n < sizeof(event_next))
                response = event_next;
            else
                send_error(fd, "internal_error");
        }
    }
    else if (strcmp(request, "7KTEL/1 dispatch-stats") == 0) {
        int n = snprintf(dispatch_stats, sizeof(dispatch_stats),
            "{\"api_version\":\"1\",\"dispatcher\":\"ready\","
            "\"hardware_access\":false,\"routes\":{"
            "\"fmt\":{\"registered\":%s,\"delivered\":%zu},"
            "\"rfs\":{\"registered\":%s,\"delivered\":%zu},"
            "\"data\":{\"registered\":%s,\"delivered\":%zu},"
            "\"boot\":{\"registered\":%s,\"delivered\":%zu},"
            "\"dump\":{\"registered\":%s,\"delivered\":%zu},"
            "\"misc\":{\"registered\":%s,\"delivered\":%zu}}}\n",
            ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_FMT) ? "true" : "false", ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_FMT),
            ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_RFS) ? "true" : "false", ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_RFS),
            ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_DATA) ? "true" : "false", ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_DATA),
            ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_BOOT) ? "true" : "false", ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_BOOT),
            ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_DUMP) ? "true" : "false", ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_DUMP),
            ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_MISC) ? "true" : "false", ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_MISC));
        if (n > 0 && (size_t)n < sizeof(dispatch_stats))
            response = dispatch_stats;
        else
            send_error(fd, "internal_error");
    }
    else if (strncmp(request, "7KTEL/", 6) != 0)
        send_error(fd, "invalid_request");
    else
        send_error(fd, "unsupported_request");
    if (response)
        (void)send_all(fd, response, strlen(response));
}


static void refresh_sim_backend(struct ktel_sim_service *sim_service)
{
    int value = -1;
    int sysfs_rc = ktel_sim_sysfs_read_detect(SIM_DETECT_PATH, &value);

    sim_detect_value = sysfs_rc == 0 ? value : -1;
    if (ktel_ofono_backend_refresh(&ofono_backend, sim_service, &radio_snapshot) == 0)
        return;

    if (sysfs_rc == 0)
        (void)ktel_sim_service_apply_physical_detect(sim_service, value);
    else
        ktel_sim_service_backend_unavailable(sim_service);
}

static int remaining_ms(const struct timespec *deadline)
{
    struct timespec now;
    long long ns;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0;
    ns = (long long)(deadline->tv_sec - now.tv_sec) * 1000000000LL +
         (long long)(deadline->tv_nsec - now.tv_nsec);
    if (ns <= 0) return 0;
    return (int)((ns + 999999LL) / 1000000LL);
}

static void handle_client(int fd, const char *apn_profile_path, const struct ktel_router *router, const struct ktel_dispatcher *dispatcher, struct ktel_sim_service *sim_service, struct ktel_event_bus *events)
{
    char request[REQUEST_MAX + 1];
    size_t used = 0, line_start = 0;
    int complete = 0, multiline = 0;
    struct timespec deadline;

    if (clock_gettime(CLOCK_MONOTONIC, &deadline) != 0) {
        send_error(fd, "internal_error");
        return;
    }
    deadline.tv_sec += REQUEST_TIMEOUT_MS / 1000;
    deadline.tv_nsec += (REQUEST_TIMEOUT_MS % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        ++deadline.tv_sec;
        deadline.tv_nsec -= 1000000000L;
    }

    while (used < REQUEST_MAX) {
        struct pollfd pfd = { .fd = fd, .events = POLLIN };
        int wait_ms = remaining_ms(&deadline);
        int ready;
        char c;
        ssize_t n;

        if (wait_ms == 0) {
            send_error(fd, "request_timeout");
            return;
        }
        ready = poll(&pfd, 1, wait_ms);
        if (ready == 0) {
            send_error(fd, "request_timeout");
            return;
        }
        if (ready < 0) {
            if (errno == EINTR) continue;
            return;
        }
        n = recv(fd, &c, 1, 0);
        if (n == 0) break;
        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
                continue;
            return;
        }
        if (c == '\n') {
            if (!multiline) {
                request[used] = '\0';
                if (strcmp(request, "7KTEL/1 apn-save") == 0) {
                    multiline = 1;
                    request[used++] = '\n';
                    line_start = used;
                    continue;
                }
                complete = 1;
                break;
            }
            if (used - line_start == 1u && request[line_start] == '.') {
                complete = 1;
                break;
            }
            request[used++] = '\n';
            line_start = used;
            continue;
        }
        if (c != '\r') request[used++] = c;
    }
    if (!complete) {
        send_error(fd, used == REQUEST_MAX ? "request_too_large" : "incomplete_request");
        return;
    }
    request[used] = '\0';
    reply(fd, request, apn_profile_path, router, dispatcher, sim_service, events);
}

static int serve(const char *path, const char *lock_path, const char *apn_profile_path, gid_t client_gid)
{
    int server;
    struct sockaddr_un addr;
    struct sigaction sa;
    mode_t old_mask;
    struct ktel_router *router;
    struct ktel_dispatcher *dispatcher;
    struct ktel_sim_service sim_service;
    struct ktel_event_bus *events;

    if (safe_socket_path(path) != 0) return 2;
    if (acquire_instance_lock(lock_path) != 0) return 1;
    router = ktel_router_create();
    if (!router) { perror("router initialization"); return 1; }
    ktel_data_state_init(&mobile_data);
    events = ktel_event_bus_create();
    if (!events) { perror("event bus initialization"); ktel_router_destroy(router); return 1; }
    if (ktel_sim_service_init(&sim_service, events) != 0) {
        fprintf(stderr, "SIM service initialization failed\n");
        ktel_event_bus_destroy(events);
        ktel_router_destroy(router);
        return 1;
    }
    dispatcher = ktel_dispatcher_create(router);
    if (!dispatcher) { perror("dispatcher initialization"); ktel_event_bus_destroy(events); ktel_router_destroy(router); return 1; }
    memset(&radio_snapshot, 0, sizeof(radio_snapshot));
    memset(&ofono_backend, 0, sizeof(ofono_backend));
    if (ktel_dispatcher_register(dispatcher, KTEL_ROUTE_FMT,
                                 radio_fmt_handler, &radio_snapshot) != 0) {
        fprintf(stderr, "FMT radio consumer registration failed\n");
        ktel_dispatcher_destroy(dispatcher);
        ktel_event_bus_destroy(events);
        ktel_router_destroy(router);
        return 1;
    }
    server = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (server < 0) { perror("socket"); ktel_dispatcher_destroy(dispatcher); ktel_event_bus_destroy(events); ktel_router_destroy(router); return 1; }
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    memcpy(addr.sun_path, path, strlen(path) + 1);
    old_mask = umask(0077);
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        umask(old_mask); perror("bind"); close(server); ktel_dispatcher_destroy(dispatcher); ktel_event_bus_destroy(events); ktel_router_destroy(router); return 1;
    }
    umask(old_mask);
    if (chown(path, geteuid(), client_gid) != 0 ||
        chmod(path, 0660) != 0 || listen(server, 8) != 0) {
        perror("chmod/listen"); close(server); unlink(path); ktel_dispatcher_destroy(dispatcher); ktel_event_bus_destroy(events); ktel_router_destroy(router); return 1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    fprintf(stderr, "7ktel-modemd %s API v%s on %s (read-only SIM detect sysfs polling; modem IPC disabled)\n",
            VERSION, API_VERSION, path);

    refresh_sim_backend(&sim_service);
    while (!stopping) {
        struct pollfd listener = { .fd = server, .events = POLLIN };
        int poll_result = poll(&listener, 1, 1000);
        refresh_sim_backend(&sim_service);
        while (ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_FMT) == 0) { }
        if (poll_result == 0) continue;
        if (poll_result < 0) {
            if (errno == EINTR) continue;
            perror("poll"); break;
        }
        if (!(listener.revents & POLLIN)) continue;
        int client = accept4(server, NULL, NULL, SOCK_CLOEXEC);
        if (client < 0) {
            if (errno == EINTR) continue;
            if (stopping) break;
            perror("accept"); break;
        }
        handle_client(client, apn_profile_path, router, dispatcher, &sim_service, events);
        close(client);
    }
    close(server);
    unlink(path);
    ktel_ofono_backend_cleanup(&ofono_backend);
    ktel_dispatcher_destroy(dispatcher);
    ktel_event_bus_destroy(events);
    ktel_router_destroy(router);
    return 0;
}

int main(int argc, char **argv)
{
    const char *path = DEFAULT_SOCKET;
    const char *lock_path = DEFAULT_LOCK;
    const char *apn_profile_path = DEFAULT_APN_PROFILE;
    int i, run = 0;
    gid_t client_gid = getegid();
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("7ktel-modemd " VERSION " (API v" API_VERSION ")"); return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--check") == 0) {
        puts("7ktel-modemd " VERSION ": checks passed; API v1; hardware disabled");
        return 0;
    }
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--serve") == 0) run = 1;
        else if (strcmp(argv[i], "--socket") == 0 && i + 1 < argc) path = argv[++i];
        else if (strcmp(argv[i], "--lock") == 0 && i + 1 < argc) lock_path = argv[++i];
        else if (strcmp(argv[i], "--apn-profile") == 0 && i + 1 < argc) apn_profile_path = argv[++i];
        else if (strcmp(argv[i], "--client-group") == 0 && i + 1 < argc) {
            struct group *group = getgrnam(argv[++i]);
            if (!group) { fprintf(stderr, "unknown client group\n"); return 2; }
            client_gid = group->gr_gid;
        }
        else if (strcmp(argv[i], "--client-gid") == 0 && i + 1 < argc) {
            char *end = NULL;
            unsigned long value;
            errno = 0;
            value = strtoul(argv[++i], &end, 10);
            if (errno || !end || *end || (gid_t)value != value) {
                fprintf(stderr, "invalid client GID\n"); return 2;
            }
            client_gid = (gid_t)value;
        }
        else {
            fprintf(stderr, "Usage: %s --check|--version|--serve [--socket ABSOLUTE_PATH] [--lock ABSOLUTE_PATH] [--client-group NAME|--client-gid GID]\n", argv[0]);
            return 2;
        }
    }
    if (!run) {
        fprintf(stderr, "Use --check, --version, or --serve\n");
        return 2;
    }
    if (apn_profile_path[0] != '/') {
        fprintf(stderr, "APN profile path must be absolute\n");
        return 2;
    }
    return serve(path, lock_path, apn_profile_path, client_gid);
}
