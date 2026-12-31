#pragma once
#include <stddef.h>
// Off-thread helpers. No shell interpolation or temporary files.
int nb_run(char *const argv[], int input, int output);
int nb_capture(char *const argv[], char *out, size_t size);
void nb_cover_request(const char *url);
void nb_output_start(void);
