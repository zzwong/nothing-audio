// Read local MPRIS metadata off the UI thread, without activating players.
#include "jobs.h"
#include "choices.h"
#include <systemd/sd-bus.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SERVICE "org.mpris.MediaPlayer2."
#define PLAYER "org.mpris.MediaPlayer2.Player"
#define OBJECT "/org/mpris/MediaPlayer2"

enum { PLAYING = 1, PREV = 2, TOGGLE = 4, NEXT = 8, SEEK_TRACK = 16, RAISE = 32 };
typedef struct {
    char owner[256], title[512], artist[512], source[128];
    unsigned flags, rank;
    char id[512], cover[128];
    int64_t length, position;
} Player;

static void copy_line(char *out, size_t cap, const char *value) {
    snprintf(out, cap, "%s", value);
    for (; *out; ++out) if ((unsigned char)*out < 32) *out = ' ';
}

static int metadata(sd_bus_message *m, Player *p) {
    if (sd_bus_message_enter_container(m, 'a', "{sv}") <= 0) return -1;
    const char *key, *value;
    while (sd_bus_message_enter_container(m, 'e', "sv") > 0) {
        if (sd_bus_message_read(m, "s", &key) <= 0) return -1;
        if (!strcmp(key, "mpris:length") && sd_bus_message_verify_type(m, 'v', "x") > 0) {
            if (sd_bus_message_read(m, "v", "x", &p->length) <= 0) return -1;
        } else if (!strcmp(key, "mpris:length") && sd_bus_message_verify_type(m, 'v', "t") > 0) {
            uint64_t n;
            if (sd_bus_message_read(m, "v", "t", &n) <= 0) return -1;
            if (n <= INT64_MAX) p->length = (int64_t)n;
        } else if (!strcmp(key, "mpris:trackid") && (sd_bus_message_verify_type(m, 'v', "o") > 0 || sd_bus_message_verify_type(m, 'v', "s") > 0)) {
            const char *type = sd_bus_message_verify_type(m, 'v', "o") > 0 ? "o" : "s";
            if (sd_bus_message_read(m, "v", type, &value) <= 0) return -1;
            if (sd_bus_object_path_is_valid(value) && strlen(value) < sizeof p->id) strcpy(p->id, value);
        } else if (!strcmp(key, "mpris:artUrl") && sd_bus_message_verify_type(m, 'v', "s") > 0) {
            if (sd_bus_message_read(m, "v", "s", &value) <= 0) return -1;
            if (strlen(value) < sizeof p->cover) strcpy(p->cover, value);
        } else if (!strcmp(key, "xesam:title") && sd_bus_message_verify_type(m, 'v', "s") > 0) {
            if (sd_bus_message_read(m, "v", "s", &value) <= 0) return -1;
            copy_line(p->title, sizeof p->title, value);
        } else if (!strcmp(key, "xesam:artist") && sd_bus_message_verify_type(m, 'v', "as") > 0) {
            if (sd_bus_message_enter_container(m, 'v', "as") <= 0 || sd_bus_message_enter_container(m, 'a', "s") <= 0) return -1;
            while (sd_bus_message_read(m, "s", &value) > 0) {
                if (!*p->artist) copy_line(p->artist, sizeof p->artist, value);
            }
            if (sd_bus_message_exit_container(m) < 0 || sd_bus_message_exit_container(m) < 0) return -1;
        } else if (sd_bus_message_skip(m, "v") < 0) return -1;
        if (sd_bus_message_exit_container(m) < 0) return -1;
    }
    return sd_bus_message_exit_container(m);
}

static int parse_player(sd_bus_message *m, Player *p) {
    const char *name, *status = "";
    int control = 0, play = 0, pause = 0, next = 0, prev = 0, seek = 0;
    if (sd_bus_message_enter_container(m, 'a', "{sv}") <= 0) return 0;
    while (sd_bus_message_enter_container(m, 'e', "sv") > 0) {
        if (sd_bus_message_read(m, "s", &name) <= 0) return 0;
        if (!strcmp(name, "Metadata")) {
            if (sd_bus_message_enter_container(m, 'v', "a{sv}") <= 0 || metadata(m, p) < 0 || sd_bus_message_exit_container(m) < 0) return 0;
        } else if (!strcmp(name, "PlaybackStatus")) {
            if (sd_bus_message_read(m, "v", "s", &status) <= 0) return 0;
        } else if (sd_bus_message_verify_type(m, 'v', "b") > 0) {
            int value;
            if (sd_bus_message_read(m, "v", "b", &value) <= 0) return 0;
            if (!strcmp(name, "CanControl")) control = value;
            if (!strcmp(name, "CanSeek")) seek = value;
            if (!strcmp(name, "CanPlay")) play = value;
            if (!strcmp(name, "CanPause")) pause = value;
            if (!strcmp(name, "CanGoPrevious")) prev = value;
            if (!strcmp(name, "CanGoNext")) next = value;
        } else if (sd_bus_message_skip(m, "v") < 0) return 0;
        if (sd_bus_message_exit_container(m) < 0) return 0;
    }
    int playing = !strcmp(status, "Playing");
    if (!p->title[0] || (!playing && strcmp(status, "Paused"))) return 0;
    copy_line(p->owner, sizeof p->owner, sd_bus_message_get_sender(m));
    p->flags = playing ? PLAYING : 0;
    if (control) p->flags |= (prev ? PREV : 0) | ((playing ? pause : play) ? TOGGLE : 0) | (next ? NEXT : 0);
    if (control && seek && p->length > 0 && *p->id) p->flags |= SEEK_TRACK;
    p->rank = playing ? 4 : 1;
    return 1;
}

static void identify(sd_bus *bus, Player *p, const char *fallback) {
    const char *root = "org.mpris.MediaPlayer2";
    char *identity = NULL;
    int can_raise = 0;
    sd_bus_get_property_string(bus, p->owner, OBJECT, root, "Identity", NULL, &identity);
    copy_line(p->source, sizeof p->source, identity && *identity ? identity : fallback);
    free(identity);
    if (sd_bus_get_property_trivial(bus, p->owner, OBJECT, root, "CanRaise", NULL, 'b', &can_raise) >= 0 && can_raise)
        p->flags |= RAISE;
}

static Player find_player(sd_bus *bus, char *preferred, Choices *sources) {
    Player best = {0};
    char **names = NULL;
    if (sd_bus_list_names(bus, &names, NULL) < 0) return best;
    for (char **n = names; *n; ++n) {
        if (!strncmp(*n, SERVICE, strlen(SERVICE))) {
            sd_bus_message *call = NULL, *reply = NULL;
            Player p = {0};
            if (sd_bus_message_new_method_call(bus, &call, *n, OBJECT, "org.freedesktop.DBus.Properties", "GetAll") >= 0 &&
                sd_bus_message_set_auto_start(call, 0) >= 0 && sd_bus_message_append(call, "s", PLAYER) >= 0 &&
                sd_bus_call(bus, call, 300000, NULL, &reply) >= 0 && parse_player(reply, &p)) {
                identify(bus, &p, *n + strlen(SERVICE));
                if (!strcmp(*n, SERVICE "spotify")) ++p.rank;
                int chosen = !strcmp(p.owner, preferred);
                if (chosen) p.rank = 10;
                char label[256];
                snprintf(label, sizeof label, "%s  ·  %.116s", p.source, p.title);
                add_choice(sources, p.owner, label, chosen);
                if (p.rank > best.rank) best = p;
            }
            sd_bus_message_unref(reply);
            sd_bus_message_unref(call);
        }
        free(*n);
    }
    free(names);
    if (best.rank != 10) preferred[0] = 0;
    if (best.length > 0 && sd_bus_get_property_trivial(bus, best.owner, OBJECT, PLAYER, "Position", NULL, 'x', &best.position) < 0) {
        best.length = 0;
        best.flags &= ~SEEK_TRACK;
    }
    return best;
}

// At most one pending command, bound to the displayed track and unique bus
// owner. Explicit Play/Pause avoids reversing a change made by another client.
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static Player current;
static Choices sources;
static char selection[256];
static int selecting;
static unsigned pending, generation;
static int64_t target, sampled;
static int64_t micros(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
}
static void *media_loop(void *unused) {
    (void)unused;
    sd_bus *bus = NULL;
    char preferred[256] = "";
    // A player can acknowledge a command before its properties change. Only
    // retry reads, stopping at a new snapshot or after a short backoff.
    static const int delays_ms[] = {35, 70, 140, 280};
    size_t probe = 0;
    unsigned awaiting = 0;
    int64_t seek_to = 0;
    for (;;) {
        if (!bus && sd_bus_open_user(&bus) >= 0) sd_bus_set_method_call_timeout(bus, 400000);
        Choices next = {0};
        add_choice(&next, "", "Automatic", 0);
        Player fresh = bus ? find_player(bus, preferred, &next) : (Player){0};
        next.items[0].selected = !*preferred;
        pthread_mutex_lock(&lock);
        publish_choices(&sources, &next);
        sampled = micros();
        current.position = fresh.position;
        if (memcmp(&current, &fresh, sizeof fresh)) {
            current = fresh;
            awaiting = 0;
            nb_cover_request(fresh.cover);
            pending = 0; // A click racing the refresh belongs to the old snapshot.
            generation = (generation + 1) & 0xffffff;
        }
        struct timespec until;
        clock_gettime(CLOCK_REALTIME, &until);
        if (awaiting == SEEK_TRACK && fresh.position >= seek_to - 500000 && fresh.position <= seek_to + 500000)
            awaiting = 0;
        if (awaiting && probe < sizeof delays_ms / sizeof delays_ms[0]) {
            until.tv_nsec += delays_ms[probe++] * 1000000L;
            until.tv_sec += until.tv_nsec / 1000000000L;
            until.tv_nsec %= 1000000000L;
        } else {
            awaiting = 0;
            until.tv_sec += 2;
        }
        while (!pending && !selecting && pthread_cond_timedwait(&wake, &lock, &until) == 0) {}
        if (selecting) {
            strcpy(preferred, selection);
            selecting = 0;
            awaiting = 0;
        }
        unsigned op = pending;
        int64_t position = target;
        pending = 0;
        pthread_mutex_unlock(&lock);
        if (op) {
            probe = 0;
            awaiting = 0;
        }
        if (op == RAISE && bus && (fresh.flags & op)) {
            sd_bus_call_method(bus, fresh.owner, OBJECT, "org.mpris.MediaPlayer2", "Raise", NULL, NULL, "");
        } else if (op == SEEK_TRACK && bus && (fresh.flags & op)) {
            seek_to = position;
            if (sd_bus_call_method(bus, fresh.owner, OBJECT, PLAYER, "SetPosition", NULL, NULL, "ox", fresh.id, position) >= 0)
                awaiting = op;
        } else if (op && bus && (fresh.flags & op)) {
            const char *method = op == NEXT ? "Next" : op == PREV ? "Previous" :
                                 fresh.flags & PLAYING ? "Pause" : "Play";
            if (sd_bus_call_method(bus, fresh.owner, OBJECT, PLAYER, method, NULL, NULL, "") >= 0)
                awaiting = op;
        }
        if (bus && sd_bus_is_open(bus) <= 0) bus = sd_bus_flush_close_unref(bus);
    }
    return NULL;
}

void nb_media_start(void) {
    pthread_t thread;
    if (!pthread_create(&thread, NULL, media_loop, NULL)) pthread_detach(thread);
    nb_output_start();
}
uint32_t nb_media_snapshot(char *title, size_t n, char *artist, size_t m, char *source, size_t cap, int64_t *position, int64_t *length) {
    pthread_mutex_lock(&lock);
    copy_line(title, n, current.title);
    copy_line(artist, m, current.artist);
    copy_line(source, cap, current.source);
    *length = current.length > 0 && current.length < 604800000000LL ? current.length : 0;
    *position = current.position;
    if (*position < 0 || *position > *length) *position = 0;
    if ((current.flags & PLAYING) && *length) *position += micros() - sampled;
    if (*position > *length) *position = *length;
    uint32_t state = (generation << 8) | current.flags;
    pthread_mutex_unlock(&lock);
    return state;
}
uint32_t nb_source_at(unsigned i, char *label, size_t n, int *selected) {
    pthread_mutex_lock(&lock);
    uint32_t token = choice_at(&sources, i, label, n, selected);
    pthread_mutex_unlock(&lock);
    return token;
}
void nb_select_source(uint32_t token) {
    pthread_mutex_lock(&lock);
    for (unsigned i = 0; i < sources.count; ++i) {
        if (sources.items[i].token != token) continue;
        strcpy(selection, sources.items[i].key);
        selecting = 1;
        pthread_cond_signal(&wake);
        break;
    }
    pthread_mutex_unlock(&lock);
}
void nb_seek(uint32_t state, int64_t position) {
    pthread_mutex_lock(&lock);
    if ((state >> 8) == generation && (current.flags & SEEK_TRACK) && position >= 0 && position < current.length && !pending) {
        target = position;
        pending = SEEK_TRACK;
        pthread_cond_signal(&wake);
    }
    pthread_mutex_unlock(&lock);
}
void nb_media_command(uint32_t state, unsigned op) {
    if (op != PREV && op != NEXT && op != TOGGLE && op != RAISE) return;
    pthread_mutex_lock(&lock);
    if ((state >> 8) == generation && !pending && (op & current.flags)) {
        pending = op;
        pthread_cond_signal(&wake);
    }
    pthread_mutex_unlock(&lock);
}
