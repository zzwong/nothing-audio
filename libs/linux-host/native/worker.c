// Keep potentially slow BlueZ calls out of the window loop. Spawn the same
// executable directly; the CLI is the only owner of the serial connection.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include "jobs.h"
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define SETTINGS "/usr/bin/gnome-control-center"
int nb_has_settings(void) { return access(SETTINGS, X_OK) == 0; }

static void *open_settings(void *unused) {
    (void)unused;
    char *args[] = {SETTINGS, "bluetooth", NULL};
    nb_run(args, -1, -1);
    return NULL;
}
void nb_settings(void) {
    pthread_t thread;
    if (!pthread_create(&thread, NULL, open_settings, NULL)) pthread_detach(thread);
}

static pid_t child;
static int output = -1;
int nb_start(const char *cmd, size_t n, const char *value, size_t len, uint32_t expected) {
    char command[24] = {0}, arg[1536] = {0};
    if (!n || n >= sizeof command || len >= sizeof arg) return 0;
    memcpy(command, cmd, n);
    if (len) memcpy(arg, value, len);
    int fd[2];
    if (output >= 0 || pipe2(fd, O_CLOEXEC) < 0) return 0;
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions)) goto fail;
    char target[16];
    snprintf(target, sizeof target, "%u", expected);
    char *argv[] = {"nothing-audio", "--window", target, command, *arg ? arg : "--json", *arg ? "--json" : NULL, NULL};
    int rc = posix_spawn_file_actions_adddup2(&actions, fd[1], STDOUT_FILENO);
    if (!rc) rc = posix_spawn(&child, "/proc/self/exe", &actions, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    if (rc) goto fail;
    close(fd[1]);
    output = fd[0];
    return 1;
fail:
    close(fd[0]);
    close(fd[1]);
    return 0;
}

// A status is one bounded JSON line, smaller than PIPE_BUF.
int nb_result(char *data, size_t cap) {
    if (output < 0) return -1;
    int status;
    pid_t done = waitpid(child, &status, WNOHANG);
    if (!done || (done < 0 && errno == EINTR)) return 0;
    int n = done > 0 && WIFEXITED(status) ? read(output, data, cap) : -1;
    close(output);
    output = -1;
    return n > 0 ? n : -1;
}
