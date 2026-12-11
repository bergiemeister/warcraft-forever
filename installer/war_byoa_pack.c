#include "war_byoa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

typedef struct {
    char **items;
    int count;
    int cap;
} RelList;

static int rel_list_add(RelList *list, const char *rel)
{
    char *copy;
    size_t len;

    if (war_byoa_payload_is_forbidden_rel(rel)) {
        fprintf(stderr,
                "ABORTED: Forbidden copyrighted/runtime path in payload staging: %s\n",
                rel);
        return 0;
    }
    if (list->count >= list->cap) {
        int ncap = list->cap ? list->cap * 2 : 32;
        char **next = (char **)realloc(list->items, (size_t)ncap * sizeof(char *));

        if (!next) {
            return 0;
        }
        list->items = next;
        list->cap = ncap;
    }
    len = strlen(rel);
    copy = (char *)malloc(len + 1u);
    if (!copy) {
        return 0;
    }
    memcpy(copy, rel, len + 1u);
    list->items[list->count++] = copy;
    return 1;
}

static void rel_list_free(RelList *list)
{
    int i;

    for (i = 0; i < list->count; i++) {
        free(list->items[i]);
    }
    free(list->items);
    memset(list, 0, sizeof(*list));
}

static int cmp_str_ptr(const void *a, const void *b)
{
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;

    return _stricmp(sa, sb);
}

static int scan_dir_recursive(const char *root, const char *rel_prefix,
                              RelList *list)
{
#ifdef _WIN32
    char dir_path[WAR_BYOA_MAX_PATH];
    char pattern[WAR_BYOA_MAX_PATH + 16];
    WIN32_FIND_DATAA fd;
    HANDLE h;

    if (rel_prefix && *rel_prefix) {
        snprintf(dir_path, sizeof(dir_path), "%s\\%s", root, rel_prefix);
    } else {
        snprintf(dir_path, sizeof(dir_path), "%s", root);
    }
    snprintf(pattern, sizeof(pattern), "%s\\*", dir_path);
    h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return 0;
    }
    do {
        char rel[WAR_BYOA_MAX_PATH];

        if (strcmp(fd.cFileName, ".") == 0 ||
            strcmp(fd.cFileName, "..") == 0) {
            continue;
        }
        if (rel_prefix && *rel_prefix) {
            snprintf(rel, sizeof(rel), "%s\\%s", rel_prefix, fd.cFileName);
        } else {
            snprintf(rel, sizeof(rel), "%s", fd.cFileName);
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (war_byoa_payload_is_forbidden_rel(rel)) {
                fprintf(stderr,
                        "ABORTED: Forbidden directory in payload staging: %s\n",
                        rel);
                FindClose(h);
                return 0;
            }
            if (!scan_dir_recursive(root, rel, list)) {
                FindClose(h);
                return 0;
            }
        } else {
            if (!rel_list_add(list, rel)) {
                FindClose(h);
                return 0;
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return 1;
#else
    (void)root;
    (void)rel_prefix;
    (void)list;
    return 0;
#endif
}

int main(int argc, char **argv)
{
    const char *staging_dir;
    const char *out_bin;
    RelList list = {0};
    unsigned char *packed = NULL;
    size_t packed_size = 0;
    int file_count = 0;
    size_t raw_total = 0;
    FILE *fp;

    if (argc < 3) {
        fprintf(stderr, "Usage: %s <staging_dir> <out_payload.bin>\n",
                argv[0]);
        return 2;
    }
    staging_dir = argv[1];
    out_bin = argv[2];

    if (!scan_dir_recursive(staging_dir, "", &list) || list.count == 0) {
        fprintf(stderr, "Failed to scan staging directory '%s'.\n",
                staging_dir);
        rel_list_free(&list);
        return 1;
    }
    qsort(list.items, (size_t)list.count, sizeof(char *), cmp_str_ptr);

    if (!war_byoa_payload_pack(staging_dir, (const char **)list.items,
                               list.count, &packed, &packed_size)) {
        fprintf(stderr, "Payload packing failed.\n");
        rel_list_free(&list);
        return 1;
    }
    if (!war_byoa_payload_validate(packed, packed_size, &file_count,
                                   &raw_total)) {
        fprintf(stderr, "Payload self-validation failed.\n");
        free(packed);
        rel_list_free(&list);
        return 1;
    }

    fp = fopen(out_bin, "wb");
    if (!fp || fwrite(packed, 1, packed_size, fp) != packed_size ||
        fclose(fp) != 0) {
        fprintf(stderr, "Failed to write '%s'.\n", out_bin);
        if (fp) {
            fclose(fp);
        }
        free(packed);
        rel_list_free(&list);
        return 1;
    }

    printf("Packed %d asset-free port files (%u bytes -> %u bytes) into %s\n",
           file_count, (unsigned)raw_total, (unsigned)packed_size, out_bin);
    free(packed);
    rel_list_free(&list);
    return 0;
}
