// Linux host for a single, short-lived control transaction. No audio profile calls.
#include <systemd/sd-bus.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define BLUEZ "org.bluez"
#define DEVICE BLUEZ ".Device1"
#define UUID "aeac4a03-dff5-498f-843a-34487cf133eb"
#define PROFILE "/io/github/zzwong/NothingAudio/Control"
static sd_bus *bus, *session;
static char device[256], owner[256];
static int stream = -1, ready, failed, legacy;
// Private window-to-worker correlation only; not a hardware identifier or credential.
uint32_t nb_target(void) {
    uint32_t tag = 2166136261u;
    for (const char *p = device; *p; ++p) tag = (tag ^ (uint8_t)*p) * 16777619u;
    return tag ? tag : 1;
}
int nb_legacy(void) { return legacy; }
static uint64_t now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000;
}

static int matches(sd_bus_message *m) {
    const char *key, *type, *name = "";
    int paired = 0, connected = 0, service = 0;
    if (sd_bus_message_enter_container(m, 'a', "{sv}") < 0) return -1;
    while (sd_bus_message_enter_container(m, 'e', "sv") > 0) {
        if (sd_bus_message_read(m, "s", &key) < 0 || sd_bus_message_peek_type(m, NULL, &type) <= 0 ||
            sd_bus_message_enter_container(m, 'v', type) <= 0) return -1;
        if (!strcmp(key, "Name")) sd_bus_message_read(m, "s", &name);
        else if (!strcmp(key, "Connected")) sd_bus_message_read(m, "b", &connected);
        else if (!strcmp(key, "Paired")) sd_bus_message_read(m, "b", &paired);
        else if (!strcmp(key, "UUIDs")) {
            const char *id;
            if (sd_bus_message_enter_container(m, 'a', "s") <= 0) return -1;
            while (sd_bus_message_read(m, "s", &id) > 0) service |= !strcasecmp(id, UUID);
            sd_bus_message_exit_container(m);
        } else sd_bus_message_skip(m, type);
        if (sd_bus_message_exit_container(m) < 0 || sd_bus_message_exit_container(m) < 0) return -1;
    }
    if (sd_bus_message_exit_container(m) < 0) return -1;
    if (!paired || !connected || !service) return 0;
    // The first-generation Ear uses a different frame header. The name is
    // only a framing hint: no settings are sent until the product ID agrees.
    legacy = !strcasecmp(name, "Nothing Ear (1)") || !strcasecmp(name, "ear (1)");
    return 1;
}

static int discover(sd_bus_message *m) {
    const char *path, *iface;
    int count = 0;
    snprintf(owner, sizeof owner, "%s", sd_bus_message_get_sender(m));
    if (sd_bus_message_enter_container(m, 'a', "{oa{sa{sv}}}") <= 0) return -1;
    while (sd_bus_message_enter_container(m, 'e', "oa{sa{sv}}") > 0) {
        if (sd_bus_message_read(m, "o", &path) <= 0 || sd_bus_message_enter_container(m, 'a', "{sa{sv}}") <= 0) return -1;
        while (sd_bus_message_enter_container(m, 'e', "sa{sv}") > 0) {
            if (sd_bus_message_read(m, "s", &iface) <= 0) return -1;
            if (!strcmp(iface, DEVICE)) {
                int ok = matches(m);
                if (ok < 0) return -1;
                if (ok) { ++count; snprintf(device, sizeof device, "%s", path); }
            } else sd_bus_message_skip(m, "a{sv}");
            if (sd_bus_message_exit_container(m) < 0) return -1;
        }
        sd_bus_message_exit_container(m);
        sd_bus_message_exit_container(m);
    }
    return count;
}

int nb_discover(void) {
    sd_bus_message *reply = NULL;
    if (sd_bus_open_system(&bus) < 0) return -1;
    sd_bus_set_method_call_timeout(bus, 3000000);
    if (sd_bus_call_method(bus, BLUEZ, "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", NULL, &reply, "") < 0) return -1;
    int count = discover(reply);
    sd_bus_message_unref(reply);
    if (count != 1) return count < 0 ? -1 : count ? -3 : -2;
    uint8_t pct;
    return sd_bus_get_property_trivial(bus, owner, device, BLUEZ ".Battery1", "Percentage", NULL, 'y', &pct) >= 0 && pct <= 100 ? pct : 101;
}

static int profile(sd_bus_message *m, void *data, sd_bus_error *err) {
    (void)data; (void)err;
    const char *path;
    if (strcmp(sd_bus_message_get_sender(m), owner)) return -EACCES;
    if (sd_bus_message_is_method_call(m, BLUEZ ".Profile1", "NewConnection")) {
        int fd;
        if (stream >= 0 || sd_bus_message_read(m, "oh", &path, &fd) <= 0 || strcmp(path, device)) return -EINVAL;
        stream = fcntl(fd, F_DUPFD_CLOEXEC, 3);
        if (stream < 0) return -errno;
    } else failed = 1;
    return sd_bus_reply_method_return(m, "");
}
static const sd_bus_vtable methods[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("NewConnection", "oha{sv}", "", profile, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("RequestDisconnection", "o", "", profile, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Release", "", "", profile, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END
};
static int connected(sd_bus_message *m, void *data, sd_bus_error *err) {
    (void)data; (void)err;
    if (sd_bus_message_is_method_error(m, NULL)) failed = 1;
    else ready = 1;
    return 1;
}
int nb_open(void) {
    if (sd_bus_open_user(&session) < 0 || sd_bus_request_name(session, "io.github.zzwong.NothingAudio.Control", 0) < 0) return -4;
    if (sd_bus_add_object_vtable(bus, NULL, PROFILE, BLUEZ ".Profile1", methods, NULL) < 0) return -5;
    if (sd_bus_call_method(bus, owner, "/org/bluez", BLUEZ ".ProfileManager1", "RegisterProfile", NULL, NULL,
        "osa{sv}", PROFILE, UUID, 2, "Role", "s", "client", "AutoConnect", "b", 0) < 0) return -5;
    // BlueZ waits for NewConnection to return before completing ConnectProfile.
    if (sd_bus_call_method_async(bus, NULL, owner, device, DEVICE, "ConnectProfile", connected, NULL, "s", UUID) < 0) return -6;
    uint64_t deadline = now_us() + 4000000;
    while (!failed && (!ready || stream < 0)) {
        uint64_t now = now_us();
        if (now >= deadline) return -6;
        int r = sd_bus_process(bus, NULL);
        if (r < 0 || (!r && sd_bus_wait(bus, deadline - now) < 0)) return -6;
    }
    sd_bus_flush(bus);
    return failed ? -6 : 0;
}
void nb_close(void) {
    if (stream >= 0) close(stream);
    stream = -1;
    // BlueZ unregisters the client profile when this private bus connection closes.
    bus = sd_bus_flush_close_unref(bus);
    session = sd_bus_flush_close_unref(session);
    ready = failed = 0;
}
// The desktop's audio monitor only discovers the paired device. The CLI
// performs control transactions in its own process, never on this bus.
int nb_output_path(char *out, size_t cap) {
    int ok = nb_discover() >= 0;
    if (ok) snprintf(out, cap, "%s", device);
    nb_close();
    return ok;
}
static uint64_t deadline;
int nb_send(const uint8_t *data, size_t size) {
    deadline = now_us() + 1500000;
    return send(stream, data, size, MSG_DONTWAIT | MSG_NOSIGNAL) == (ssize_t)size;
}
int nb_receive(uint8_t *data, size_t size) {
    struct pollfd p = { .fd = stream, .events = POLLIN };
    uint64_t now = now_us();
    if (now >= deadline || poll(&p, 1, (deadline - now + 999) / 1000) <= 0) return -1;
    return recv(stream, data, size, MSG_DONTWAIT);
}
