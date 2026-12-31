#include "jobs.h"
#include "choices.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

int nb_output_path(char *, size_t);
#define PACTL "/usr/bin/timeout", "2", "/usr/bin/env", "LC_ALL=C", "/usr/bin/pactl"
typedef struct {
    unsigned index;
    char name[128], codec[40];
    int volume, mute;
} Output;

// Match the BlueZ object path and an actual Bluetooth output. Never fall
// back to the default sink, including when the headset disappears mid-drag.
static Output parse_output(char *list, const char *path, Choices *sinks, const char *active) {
    Output result = {0}, item = {0};
    int matches = 0;
    char *save = NULL, address[256] = "", description[256] = "";
    for (char *line = strtok_r(list, "\n", &save); ; line = strtok_r(NULL, "\n", &save)) {
        if (!line || !strncmp(line, "Sink #", 6)) {
            if (sinks && *item.name && item.name[0] != '-') {
                char key[160];
                snprintf(key, sizeof key, "%u:%s", item.index, item.name);
                add_choice(sinks, key, *description ? description : item.name, !strcmp(active, item.name));
            }
            if (*path && !strcmp(address, path) && !strncmp(item.name, "bluez_output.", 13) && item.volume >= 0 && item.mute >= 0) {
                ++matches;
                result = item;
            }
            if (!line) break;
            item = (Output){.volume = -1, .mute = -1};
            address[0] = description[0] = 0;
            if (sscanf(line, "Sink #%u", &item.index) != 1) return (Output){0};
        } else if (!strncmp(line, "\tName: ", 7)) {
            // A truncated sink name could address a different output.
            const char *name = line + 7;
            if (strlen(name) < sizeof item.name && !strpbrk(name, " \t\r")) strcpy(item.name, name);
        } else if (sscanf(line, " Description: %255[^\n]", description) == 1) continue;
        else if (!strcmp(line, "\tMute: yes")) item.mute = 1;
        else if (!strcmp(line, "\tMute: no")) item.mute = 0;
        else if (!strncmp(line, "\tVolume:", 8)) {
            char *slash = strchr(line, '/');
            if (slash) sscanf(slash, "/ %d%%", &item.volume);
        } else if (sscanf(line, " api.bluez5.path = \"%255[^\"]", address) == 1) continue;
        else sscanf(line, " api.bluez5.codec = \"%39[^\"]", item.codec);
    }
    return matches == 1 ? result : (Output){0};
}

static Output read_output(Choices *sinks) {
    char path[256] = "", list[262144], active[256] = "";
    char *args[] = {PACTL, "list", "sinks", NULL};
    char *query[] = {PACTL, "get-default-sink", NULL};
    if (!nb_output_path(path, sizeof path)) path[0] = 0;
    if (!nb_capture(args, list, sizeof list)) return (Output){0};
    if (sinks && nb_capture(query, active, sizeof active)) active[strcspn(active, "\r\n")] = 0;
    return parse_output(list, path, sinks, active);
}

// Only change the default. Stream migration belongs to the session manager.
static int set_default(const char *key) {
    Choices live = {0};
    read_output(&live);
    for (unsigned i = 0; i < live.count; ++i) {
        if (strcmp(key, live.items[i].key)) continue;
        char *name = strchr(live.items[i].key, ':') + 1;
        char *args[] = {PACTL, "set-default-sink", name, NULL};
        return nb_run(args, -1, -1);
    }
    return 0;
}

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static Output current;
static Choices outputs;
static char requested[256];
static int route_failed;
static int pending = -1;
static uint32_t revision;
static int same_output(Output a, Output b) {
    return a.index == b.index && !strcmp(a.name, b.name);
}

static void *monitor(void *unused) {
    (void)unused;
    for (;;) {
        Choices sinks = {0};
        Output next = read_output(&sinks);
        pthread_mutex_lock(&lock);
        publish_choices(&outputs, &sinks);
        if (route_failed > 0) --route_failed;
        if (!same_output(next, current)) { ++revision; pending = -1; }
        current = next;
        struct timespec until;
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += 3;
        while (pending < 0 && !*requested && pthread_cond_timedwait(&wake, &lock, &until) == 0) {}
        char route[256];
        strcpy(route, requested);
        requested[0] = 0;
        int action = pending;
        pending = -1;
        pthread_mutex_unlock(&lock);
        if (*route) {
            int ok = set_default(route);
            pthread_mutex_lock(&lock);
            route_failed = ok ? 0 : 2;
            pthread_mutex_unlock(&lock);
        }
        if (action >= 0 && *next.name && same_output(next, read_output(NULL))) {
            char value[16];
            if (action <= 100) snprintf(value, sizeof value, "%d%%", action);
            else strcpy(value, action == 101 ? "1" : "0");
            char *args[] = {PACTL, action <= 100 ? "set-sink-volume" : "set-sink-mute", next.name, value, NULL};
            nb_run(args, -1, -1);
        }
    }
    return NULL;
}

void nb_output_start(void) {
    pthread_t thread;
    if (!pthread_create(&thread, NULL, monitor, NULL)) pthread_detach(thread);
}
uint32_t nb_output_snapshot(int *volume, int *mute, char *codec, size_t n, char *sink, size_t cap) {
    pthread_mutex_lock(&lock);
    *volume = *current.name ? current.volume : -1;
    *mute = current.mute;
    snprintf(codec, n, "%s", current.codec);
    const char *name = "Choose output";
    for (unsigned i = 0; i < outputs.count; ++i)
        if (outputs.items[i].selected) name = outputs.items[i].label;
    snprintf(sink, cap, "%s", route_failed ? "Switch failed" : name);
    uint32_t rev = revision;
    pthread_mutex_unlock(&lock);
    return rev;
}
uint32_t nb_sink_at(unsigned i, char *label, size_t n, int *selected) {
    pthread_mutex_lock(&lock);
    uint32_t token = choice_at(&outputs, i, label, n, selected);
    pthread_mutex_unlock(&lock);
    return token;
}
void nb_select_sink(uint32_t token) {
    pthread_mutex_lock(&lock);
    route_failed = 2;
    for (unsigned i = 0; i < outputs.count; ++i) {
        if (outputs.items[i].token != token) continue;
        strcpy(requested, outputs.items[i].key);
        route_failed = 0;
        pthread_cond_signal(&wake);
        break;
    }
    pthread_mutex_unlock(&lock);
}
void nb_output_change(uint32_t rev, int value) {
    pthread_mutex_lock(&lock);
    if (*current.name && rev == revision && value >= 0 && value <= 102) {
        pending = value;
        pthread_cond_signal(&wake);
    }
    pthread_mutex_unlock(&lock);
}
