#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Owned by the corresponding monitor under its snapshot lock. A row token
// survives label changes and reordering, but never a replacement endpoint.
#define MAX_CHOICES 32
typedef struct {
    char key[256], label[256];
    uint32_t token;
    int selected;
} Choice;
typedef struct { Choice items[MAX_CHOICES]; unsigned count, serial; } Choices;

static inline void add_choice(Choices *list, const char *key, const char *label, int selected) {
    if (list->count == MAX_CHOICES || strlen(key) >= sizeof list->items[0].key) return;
    Choice *c = &list->items[list->count++];
    strcpy(c->key, key);
    snprintf(c->label, sizeof c->label, "%s", label);
    for (char *s = c->label; *s; ++s) if ((unsigned char)*s < 32) *s = ' ';
    c->selected = selected;
}

static inline int compare_choices(const void *a, const void *b) {
    const Choice *x = a, *y = b;
    if (!*x->key || !*y->key) return strcmp(x->key, y->key); // Automatic first.
    int order = strcmp(x->label, y->label);
    return order ? order : strcmp(x->key, y->key);
}

static inline void publish_choices(Choices *list, Choices *next) {
    qsort(next->items, next->count, sizeof(Choice), compare_choices);
    next->serial = list->serial;
    for (unsigned i = 0; i < next->count; ++i) {
        Choice *row = &next->items[i];
        for (unsigned j = 0; j < list->count; ++j)
            if (!strcmp(row->key, list->items[j].key)) row->token = list->items[j].token;
        if (!row->token) {
            if (++next->serial == 0) ++next->serial;
            row->token = next->serial;
        }
    }
    *list = *next;
}

static inline uint32_t choice_at(const Choices *list, unsigned i, char *label, size_t n, int *selected) {
    if (i >= list->count) return 0;
    const Choice *row = &list->items[i];
    snprintf(label, n, "%s", row->label);
    *selected = row->selected;
    return row->token;
}
