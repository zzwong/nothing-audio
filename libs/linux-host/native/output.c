#include "jobs.h"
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
static Output parse_output(char *list, const char *path) {
    Output result = {0}, item = {0};
    char *save = NULL, address[256] = "";
    for (char *line = strtok_r(list, "\n", &save); ; line = strtok_r(NULL, "\n", &save)) {
        if (!line || !strncmp(line, "Sink #", 6)) {
            if (!strcmp(address, path) && !strncmp(item.name, "bluez_output.", 13) && item.volume >= 0 && item.mute >= 0) {
                if (*result.name) return (Output){0};
                result = item;
            }
            if (!line) break;
            item = (Output){.volume = -1, .mute = -1};
            address[0] = 0;
            if (sscanf(line, "Sink #%u", &item.index) != 1) return (Output){0};
        } else if (sscanf(line, " Name: %127s", item.name) == 1) continue;
        else if (!strcmp(line, "\tMute: yes")) item.mute = 1;
        else if (!strcmp(line, "\tMute: no")) item.mute = 0;
        else if (!strncmp(line, "\tVolume:", 8)) {
            char *slash = strchr(line, '/');
            if (slash) sscanf(slash, "/ %d%%", &item.volume);
        } else if (sscanf(line, " api.bluez5.path = \"%255[^\"]", address) == 1) continue;
        else sscanf(line, " api.bluez5.codec = \"%39[^\"]", item.codec);
    }
    return result;
}

static Output read_output(void) {
    char path[256], list[262144];
    char *args[] = {PACTL, "list", "sinks", NULL};
    if (!nb_output_path(path, sizeof path) || !nb_capture(args, list, sizeof list)) return (Output){0};
    return parse_output(list, path);
}

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static Output current;
static int pending = -1;
static uint32_t revision;
static int same_output(Output a, Output b) {
    return a.index == b.index && !strcmp(a.name, b.name);
}

static void *monitor(void *unused) {
    (void)unused;
    for (;;) {
        Output next = read_output();
        pthread_mutex_lock(&lock);
        if (!same_output(next, current)) { ++revision; pending = -1; }
        current = next;
        struct timespec until;
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += 3;
        while (pending < 0 && pthread_cond_timedwait(&wake, &lock, &until) == 0) {}
        int action = pending;
        pending = -1;
        pthread_mutex_unlock(&lock);
        if (action >= 0 && *next.name && same_output(next, read_output())) {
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
uint32_t nb_output_snapshot(int *volume, int *mute, char *codec, size_t n) {
    pthread_mutex_lock(&lock);
    *volume = *current.name ? current.volume : -1;
    *mute = current.mute;
    snprintf(codec, n, "%s", current.codec);
    uint32_t rev = revision;
    pthread_mutex_unlock(&lock);
    return rev;
}
void nb_output_change(uint32_t rev, int value) {
    pthread_mutex_lock(&lock);
    if (*current.name && rev == revision && value >= 0 && value <= 102) {
        pending = value;
        pthread_cond_signal(&wake);
    }
    pthread_mutex_unlock(&lock);
}
