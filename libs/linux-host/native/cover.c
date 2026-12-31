#define _GNU_SOURCE
#include "jobs.h"
#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define PREFIX "https://i.scdn.co/image/"
#define PIXELS (96 * 96 * 4)
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t wake = PTHREAD_COND_INITIALIZER;
static char wanted[96];
static unsigned char pixels[PIXELS];
static int started, ready, pending;
static uint32_t revision;

// MPRIS metadata comes from arbitrary local applications. Never use it to
// read filesystem paths, follow redirects, or contact arbitrary hosts.
static int allowed(const char *url) {
    if (strncmp(url, PREFIX, sizeof PREFIX - 1)) return 0;
    const char *id = url + sizeof PREFIX - 1;
    return strlen(id) == 40 && strspn(id, "0123456789abcdef") == 40;
}

static int fetch(char *url, unsigned char *out) {
    char *get[] = {"/usr/bin/curl", "-qfs", "--max-filesize", "2097152", "--max-time", "5", url, NULL};
    char *convert[] = {"/usr/bin/timeout", "4", "/usr/bin/magick", "-limit", "memory", "48MiB", "-limit", "map", "0",
        "-limit", "disk", "0", "-limit", "width", "4096", "-limit", "height", "4096", "-define", "jpeg:size=192x192",
        "jpeg:-", "-resize", "96x96^", "-gravity", "center", "-extent", "96x96", "-depth", "8", "rgba:-", NULL};
    int input = memfd_create("nothing-jpeg", MFD_CLOEXEC), output = memfd_create("nothing-rgba", MFD_CLOEXEC);
    int ok = input >= 0 && output >= 0 && nb_run(get, -1, input) && lseek(input, 0, SEEK_SET) == 0 &&
        nb_run(convert, input, output) && pread(output, out, PIXELS, 0) == PIXELS;
    if (input >= 0) close(input);
    if (output >= 0) close(output);
    return ok;
}

static void *loader(void *unused) {
    (void)unused;
    pthread_mutex_lock(&lock);
    for (;;) {
        while (!pending) pthread_cond_wait(&wake, &lock);
        pending = 0;
        char url[sizeof wanted];
        strcpy(url, wanted);
        pthread_mutex_unlock(&lock);
        unsigned char data[PIXELS];
        int ok = *url && fetch(url, data);
        pthread_mutex_lock(&lock);
        if (ok && !strcmp(url, wanted)) {
            memcpy(pixels, data, PIXELS);
            ready = 1;
            ++revision;
        }
    }
    return NULL;
}

void nb_cover_request(const char *url) {
    if (!allowed(url)) url = "";
    pthread_mutex_lock(&lock);
    if (strcmp(url, wanted)) {
        strcpy(wanted, url);
        ready = 0;
        ++revision;
        pending = 1;
        if (!started) {
            pthread_t thread;
            if (!pthread_create(&thread, NULL, loader, NULL)) { pthread_detach(thread); started = 1; }
        }
        pthread_cond_signal(&wake);
    }
    pthread_mutex_unlock(&lock);
}

uint32_t nb_cover_revision(void) {
    pthread_mutex_lock(&lock);
    uint32_t rev = revision;
    pthread_mutex_unlock(&lock);
    return rev;
}
int nb_cover_copy(uint32_t rev, unsigned char *out, size_t size) {
    pthread_mutex_lock(&lock);
    int ok = rev == revision && ready && size == PIXELS;
    if (ok) memcpy(out, pixels, size);
    pthread_mutex_unlock(&lock);
    return ok;
}
