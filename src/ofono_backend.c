#define _GNU_SOURCE
#include <dbus/dbus.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "7ktel/ofono_backend.h"
#include "7ktel/sim_service.h"

#define OFONO_SERVICE "org.ofono"
#define OFONO_MANAGER_PATH "/"
#define OFONO_MANAGER_IFACE "org.ofono.Manager"
#define OFONO_SIM_IFACE "org.ofono.SimManager"
#define OFONO_CALL_TIMEOUT_MS 350

static DBusMessage *ofono_call(DBusConnection *connection,
                               const char *path,
                               const char *interface,
                               const char *method)
{
    DBusMessage *request;
    DBusMessage *reply;
    DBusError error;

    request = dbus_message_new_method_call(OFONO_SERVICE, path, interface,
                                           method);
    if (!request)
        return NULL;

    dbus_error_init(&error);
    reply = dbus_connection_send_with_reply_and_block(
        connection, request, OFONO_CALL_TIMEOUT_MS, &error);
    dbus_message_unref(request);
    if (dbus_error_is_set(&error)) {
        dbus_error_free(&error);
        if (reply)
            dbus_message_unref(reply);
        return NULL;
    }
    return reply;
}

static int ensure_connection(struct ktel_ofono_backend *backend)
{
    DBusError error;
    DBusConnection *connection;
    long now = (long)time(NULL);

    if (backend->connection) {
        connection = backend->connection;
        if (dbus_connection_get_is_connected(connection))
            return 0;
        ktel_ofono_backend_cleanup(backend);
    }
    if (now < backend->next_retry)
        return -EAGAIN;

    dbus_error_init(&error);
    connection = dbus_bus_get_private(DBUS_BUS_SYSTEM, &error);
    if (!connection) {
        if (dbus_error_is_set(&error))
            dbus_error_free(&error);
        backend->next_retry = now + 5;
        return -ENOTCONN;
    }
    dbus_connection_set_exit_on_disconnect(connection, FALSE);
    backend->connection = connection;
    return 0;
}

static int discover_modem(struct ktel_ofono_backend *backend)
{
    DBusMessage *reply;
    DBusMessageIter iter, array, structure;
    const char *path = NULL;
    size_t length;

    reply = ofono_call(backend->connection, OFONO_MANAGER_PATH,
                       OFONO_MANAGER_IFACE, "GetModems");
    if (!reply)
        return -ENODEV;

    if (!dbus_message_iter_init(reply, &iter) ||
        dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_ARRAY) {
        dbus_message_unref(reply);
        return -EPROTO;
    }
    dbus_message_iter_recurse(&iter, &array);
    while (dbus_message_iter_get_arg_type(&array) == DBUS_TYPE_STRUCT) {
        dbus_message_iter_recurse(&array, &structure);
        if (dbus_message_iter_get_arg_type(&structure) == DBUS_TYPE_OBJECT_PATH)
            dbus_message_iter_get_basic(&structure, &path);
        if (path && path[0])
            break;
        path = NULL;
        dbus_message_iter_next(&array);
    }
    if (!path || !path[0]) {
        dbus_message_unref(reply);
        return -ENODEV;
    }
    length = strlen(path);
    if (length >= sizeof(backend->modem_path)) {
        dbus_message_unref(reply);
        return -ENAMETOOLONG;
    }
    memcpy(backend->modem_path, path, length + 1);
    dbus_message_unref(reply);
    return 0;
}

static int dict_get_string(DBusMessageIter *array, const char *wanted,
                           char *out, size_t capacity)
{
    DBusMessageIter entry;
    const char *key;
    const char *value;
    size_t length;

    if (!array || !wanted || !out || capacity == 0)
        return -EINVAL;
    out[0] = '\0';
    if (dbus_message_iter_get_arg_type(array) != DBUS_TYPE_ARRAY)
        return -EPROTO;

    dbus_message_iter_recurse(array, &entry);
    while (dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_DICT_ENTRY) {
        DBusMessageIter fields, variant;
        dbus_message_iter_recurse(&entry, &fields);
        if (dbus_message_iter_get_arg_type(&fields) != DBUS_TYPE_STRING)
            goto next;
        dbus_message_iter_get_basic(&fields, &key);
        if (!dbus_message_iter_next(&fields) ||
            dbus_message_iter_get_arg_type(&fields) != DBUS_TYPE_VARIANT)
            goto next;
        dbus_message_iter_recurse(&fields, &variant);
        if (strcmp(key, wanted) == 0 &&
            dbus_message_iter_get_arg_type(&variant) == DBUS_TYPE_STRING) {
            dbus_message_iter_get_basic(&variant, &value);
            length = strlen(value);
            if (length >= capacity)
                return -ENOSPC;
            memcpy(out, value, length + 1);
            return 1;
        }
next:
        dbus_message_iter_next(&entry);
    }
    return 0;
}

static int dict_get_boolean(DBusMessageIter *array, const char *wanted,
                            int *out)
{
    DBusMessageIter entry;
    const char *key;

    if (!array || !wanted || !out)
        return -EINVAL;
    if (dbus_message_iter_get_arg_type(array) != DBUS_TYPE_ARRAY)
        return -EPROTO;

    dbus_message_iter_recurse(array, &entry);
    while (dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_DICT_ENTRY) {
        DBusMessageIter fields, variant;
        dbus_bool_t value = FALSE;
        dbus_message_iter_recurse(&entry, &fields);
        if (dbus_message_iter_get_arg_type(&fields) != DBUS_TYPE_STRING)
            goto next;
        dbus_message_iter_get_basic(&fields, &key);
        if (!dbus_message_iter_next(&fields) ||
            dbus_message_iter_get_arg_type(&fields) != DBUS_TYPE_VARIANT)
            goto next;
        dbus_message_iter_recurse(&fields, &variant);
        if (strcmp(key, wanted) == 0 &&
            dbus_message_iter_get_arg_type(&variant) == DBUS_TYPE_BOOLEAN) {
            dbus_message_iter_get_basic(&variant, &value);
            *out = value ? 1 : 0;
            return 1;
        }
next:
        dbus_message_iter_next(&entry);
    }
    return 0;
}

enum ktel_sim_status
ktel_ofono_map_sim_status(int present, const char *pin_required,
                          const char *imsi)
{
    if (!present)
        return KTEL_SIM_ABSENT;
    if (pin_required && !strcmp(pin_required, "pin"))
        return KTEL_SIM_PIN_REQUIRED;
    if (pin_required && !strcmp(pin_required, "puk"))
        return KTEL_SIM_PUK_REQUIRED;
    if (imsi && imsi[0])
        return KTEL_SIM_READY;
    return KTEL_SIM_NOT_READY;
}

int ktel_ofono_backend_refresh(struct ktel_ofono_backend *backend,
                               struct ktel_sim_service *sim_service)
{
    DBusMessage *reply;
    DBusMessageIter properties;
    struct ktel_sim_snapshot snapshot = {0};
    char iccid[KTEL_SIM_ICCID_MAX + 2u];
    char imsi[KTEL_SIM_IMSI_MAX + 2u];
    char pin_required[32];
    int present = 0;
    int rc;

    if (!backend || !sim_service)
        return -EINVAL;
    rc = ensure_connection(backend);
    if (rc != 0)
        return rc;
    if (!backend->modem_path[0]) {
        rc = discover_modem(backend);
        if (rc != 0)
            goto retry;
    }

    reply = ofono_call(backend->connection, backend->modem_path,
                       OFONO_SIM_IFACE, "GetProperties");
    if (!reply) {
        backend->modem_path[0] = '\0';
        rc = -EIO;
        goto retry;
    }
    if (!dbus_message_iter_init(reply, &properties)) {
        dbus_message_unref(reply);
        rc = -EPROTO;
        goto retry;
    }

    iccid[0] = '\0';
    imsi[0] = '\0';
    pin_required[0] = '\0';
    rc = dict_get_boolean(&properties, "Present", &present);
    if (rc != 1) {
        dbus_message_unref(reply);
        rc = -EPROTO;
        goto retry;
    }
    (void)dict_get_string(&properties, "CardIdentifier", iccid,
                          sizeof(iccid));
    (void)dict_get_string(&properties, "SubscriberIdentity", imsi,
                          sizeof(imsi));
    (void)dict_get_string(&properties, "PinRequired", pin_required,
                          sizeof(pin_required));
    dbus_message_unref(reply);

    snapshot.status = ktel_ofono_map_sim_status(present, pin_required, imsi);
    snapshot.iccid = snapshot.status == KTEL_SIM_READY &&
                     strlen(iccid) <= KTEL_SIM_ICCID_MAX && iccid[0] ?
                     iccid : NULL;
    snapshot.imsi = snapshot.status == KTEL_SIM_READY &&
                    strlen(imsi) <= KTEL_SIM_IMSI_MAX && imsi[0] ?
                    imsi : NULL;
    snapshot.authentication = KTEL_SIM_AUTH_UNKNOWN;
    rc = ktel_sim_service_apply_backend_snapshot(sim_service, &snapshot);
    if (rc != 0)
        goto retry;
    backend->next_retry = 0;
    return 0;

retry:
    backend->next_retry = (long)time(NULL) + 3;
    return rc;
}

void ktel_ofono_backend_cleanup(struct ktel_ofono_backend *backend)
{
    DBusConnection *connection;

    if (!backend)
        return;
    connection = backend->connection;
    backend->connection = NULL;
    backend->modem_path[0] = '\0';
    if (connection) {
        dbus_connection_close(connection);
        dbus_connection_unref(connection);
    }
}
