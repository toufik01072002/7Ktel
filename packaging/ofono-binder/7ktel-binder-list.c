#include <stdio.h>
#include <string.h>
#include <string.h>
#include <unistd.h>
#include <gbinder_servicemanager.h>
#include <glib.h>

static int relevant_service(const char *name)
{
    char *lower;
    int match;

    if (!name)
        return 0;
    lower = g_ascii_strdown(name, -1);
    match = strstr(lower, "radio") || strstr(lower, "modem") ||
            strstr(lower, "sim");
    g_free(lower);
    return match;
}

int main(int argc, char **argv)
{
    const char *device = argc > 1 ? argv[1] : "/dev/hwbinder";
    GBinderServiceManager *manager;
    char **services;
    char **item;
    unsigned int matches = 0;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [BINDER_DEVICE]\n", argv[0]);
        return 2;
    }
    if (access(device, R_OK | W_OK) != 0) {
        fprintf(stderr, "Binder device is not accessible: %s\n", device);
        return 2;
    }

    manager = gbinder_servicemanager_new(device);
    if (!manager) {
        fprintf(stderr, "Unable to create Binder service manager for %s\n",
                device);
        return 2;
    }
    if (!gbinder_servicemanager_is_present(manager)) {
        fprintf(stderr, "No Binder service manager is present on %s\n",
                device);
        gbinder_servicemanager_unref(manager);
        return 2;
    }

    services = gbinder_servicemanager_list_sync(manager);
    if (!services) {
        fprintf(stderr, "Binder service enumeration failed on %s\n", device);
        gbinder_servicemanager_unref(manager);
        return 2;
    }

    for (item = services; *item; ++item) {
        if (relevant_service(*item)) {
            puts(*item);
            ++matches;
        }
    }
    if (!matches)
        puts("No radio, modem or SIM HIDL services found.");

    g_strfreev(services);
    gbinder_servicemanager_unref(manager);
    return 0;
}
