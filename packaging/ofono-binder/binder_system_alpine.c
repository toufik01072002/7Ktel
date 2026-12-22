/*
 * Alpine system-state adapter for the Sailfish oFono Binder plugin.
 * Uses Linux power_supply and backlight sysfs; it does not touch radio IPC.
 */
#include "binder_system_impl.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct binder_system_alpine {
    BinderSystem parent;
    guint poll_id;
} BinderSystemAlpine;

typedef struct binder_system_alpine_class {
    BinderSystemClass parent_class;
} BinderSystemAlpineClass;

#define THIS_TYPE binder_system_alpine_get_type()
#define THIS(obj) G_TYPE_CHECK_INSTANCE_CAST(obj, THIS_TYPE, BinderSystemAlpine)

G_DEFINE_TYPE(BinderSystemAlpine, binder_system_alpine, BINDER_SYSTEM_TYPE)

static gboolean
read_text(const char* path, char* value, size_t size)
{
    FILE* file = fopen(path, "r");

    if (!file) return FALSE;
    if (!fgets(value, size, file)) {
        fclose(file);
        return FALSE;
    }
    fclose(file);
    g_strstrip(value);
    return TRUE;
}

static gboolean
read_number(const char* path, long* value)
{
    char text[64];
    char* end = NULL;
    long parsed;

    if (!read_text(path, text, sizeof(text))) return FALSE;
    parsed = strtol(text, &end, 10);
    if (end == text || *end) return FALSE;
    *value = parsed;
    return TRUE;
}

static void
update_power_supply(BinderSystemAlpine* self)
{
    DIR* dir = opendir("/sys/class/power_supply");
    BINDER_BATTERY_STATE battery = BINDER_BATTERY_STATE_UNKNOWN;
    BINDER_CHARGER_STATE charger = BINDER_CHARGER_STATE_UNKNOWN;
    struct dirent* entry;
    gboolean have_battery = FALSE;
    gboolean have_charger = FALSE;

    if (dir) {
        while ((entry = readdir(dir)) != NULL) {
            char path[512];
            char type[64];
            long value;

            if (entry->d_name[0] == '.') continue;
            snprintf(path, sizeof(path),
                "/sys/class/power_supply/%s/type", entry->d_name);
            if (!read_text(path, type, sizeof(type))) continue;

            if (!strcmp(type, "Battery")) {
                have_battery = TRUE;
                snprintf(path, sizeof(path),
                    "/sys/class/power_supply/%s/capacity", entry->d_name);
                if (read_number(path, &value)) {
                    battery = value <= 1 ? BINDER_BATTERY_STATE_EMPTY :
                        value < 15 ? BINDER_BATTERY_STATE_LOW :
                        BINDER_BATTERY_STATE_OK;
                }
            } else if (!strcmp(type, "Mains") || !strcmp(type, "USB") ||
                       !strcmp(type, "USB_C") || !strcmp(type, "USB_PD")) {
                have_charger = TRUE;
                snprintf(path, sizeof(path),
                    "/sys/class/power_supply/%s/online", entry->d_name);
                if (read_number(path, &value) && value > 0) {
                    charger = BINDER_CHARGER_STATE_ON;
                } else if (charger != BINDER_CHARGER_STATE_ON) {
                    charger = BINDER_CHARGER_STATE_OFF;
                }
            }
        }
        closedir(dir);
    }

    if (!have_battery) battery = BINDER_BATTERY_STATE_UNKNOWN;
    if (!have_charger) charger = BINDER_CHARGER_STATE_UNKNOWN;

    if (self->parent.battery_state != battery) {
        self->parent.battery_state = battery;
        binder_system_impl_battery_state_changed(&self->parent);
    }
    if (self->parent.charger_state != charger) {
        self->parent.charger_state = charger;
        binder_system_impl_charger_state_changed(&self->parent);
    }
}

static void
update_display(BinderSystemAlpine* self)
{
    DIR* dir = opendir("/sys/class/backlight");
    BINDER_DISPLAY_STATE state = BINDER_DISPLAY_STATE_UNKNOWN;
    struct dirent* entry;

    if (dir) {
        while ((entry = readdir(dir)) != NULL) {
            char path[512];
            long value;

            if (entry->d_name[0] == '.') continue;
            snprintf(path, sizeof(path),
                "/sys/class/backlight/%s/bl_power", entry->d_name);
            if (read_number(path, &value) && value > 0) {
                state = BINDER_DISPLAY_STATE_OFF;
            } else {
                snprintf(path, sizeof(path),
                    "/sys/class/backlight/%s/brightness", entry->d_name);
                if (read_number(path, &value)) {
                    state = value > 0 ? BINDER_DISPLAY_STATE_ON :
                        BINDER_DISPLAY_STATE_OFF;
                }
            }
            break;
        }
        closedir(dir);
    }

    if (self->parent.display_state != state) {
        self->parent.display_state = state;
        binder_system_impl_display_state_changed(&self->parent);
    }
}

static void
update_state(BinderSystemAlpine* self)
{
    update_power_supply(self);
    update_display(self);
}

static gboolean
poll_state(gpointer data)
{
    update_state(THIS(data));
    return G_SOURCE_CONTINUE;
}

static void
binder_system_alpine_finalize(GObject* object)
{
    BinderSystemAlpine* self = THIS(object);

    if (self->poll_id) {
        g_source_remove(self->poll_id);
        self->poll_id = 0;
    }
    G_OBJECT_CLASS(binder_system_alpine_parent_class)->finalize(object);
}

static void
binder_system_alpine_init(BinderSystemAlpine* self)
{
    self->parent.battery_state = BINDER_BATTERY_STATE_UNKNOWN;
    self->parent.charger_state = BINDER_CHARGER_STATE_UNKNOWN;
    self->parent.display_state = BINDER_DISPLAY_STATE_UNKNOWN;
    update_state(self);
    self->poll_id = g_timeout_add_seconds(5, poll_state, self);
}

static void
binder_system_alpine_class_init(BinderSystemAlpineClass* klass)
{
    G_OBJECT_CLASS(klass)->finalize = binder_system_alpine_finalize;
}

GType
binder_system_impl_get_type(void)
{
    return THIS_TYPE;
}
