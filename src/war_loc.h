#ifndef WAR_LOC_H
#define WAR_LOC_H

#include <stddef.h>

typedef struct {
    char *key;
    char *en;
    char *translation;
    char hotkey[8];
    int max_chars;
    int cmd_kind;
    int cmd_arg;
} WarLocEntry;

typedef struct {
    WarLocEntry *entries;
    size_t count;
    size_t capacity;
    char language[16];
} WarLocCatalog;

void war_loc_catalog_init(WarLocCatalog *cat);
void war_loc_catalog_free(WarLocCatalog *cat);
int war_loc_catalog_load_file(WarLocCatalog *cat, const char *path);
const WarLocEntry *war_loc_catalog_find(const WarLocCatalog *cat,
                                        const char *key);
const char *war_loc_catalog_get(const WarLocCatalog *cat, const char *key,
                                const char *fallback);

int war_loc_init(const char *data_dir, const char *lang_code);
int war_loc_set_language(const char *data_dir, const char *lang_code);
void war_loc_shutdown(void);
const char *war_loc_current_language(void);
size_t war_loc_entry_count(void);
const char *war_loc_get(const char *key, const char *fallback);
const char *war_loc_translate_en(const char *en_text);
const WarLocEntry *war_loc_find(const char *key);

#endif
