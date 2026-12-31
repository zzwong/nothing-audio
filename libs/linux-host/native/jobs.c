#define _GNU_SOURCE
#include "jobs.h"
#include <errno.h>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

int nb_run(char *const argv[], int input, int output) {
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions)) return 0;
    int rc = 0;
    if (input >= 0) rc = posix_spawn_file_actions_adddup2(&actions, input, STDIN_FILENO);
    if (!rc && output >= 0) rc = posix_spawn_file_actions_adddup2(&actions, output, STDOUT_FILENO);
    pid_t pid;
    if (!rc) rc = posix_spawn(&pid, argv[0], &actions, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    if (rc) return 0;
    int status;
    while (waitpid(pid, &status, 0) < 0) if (errno != EINTR) return 0;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

int nb_capture(char *const argv[], char *out, size_t size) {
    int fd = memfd_create("nothing-output", MFD_CLOEXEC);
    if (fd < 0) return 0;
    ssize_t n = nb_run(argv, -1, fd) ? pread(fd, out, size, 0) : -1;
    close(fd);
    if (n < 0 || (size_t)n >= size) return 0;
    out[n] = 0;
    return 1;
}
