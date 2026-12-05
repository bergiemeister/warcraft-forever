#include "war_loc.h"

#include <SDL.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static WarLocCatalog g_base_en;
static WarLocCatalog g_active;
static int g_loc_ready;
static char g_lang_code[16] = "en";

static char *loc_strdup(const char *s)
{
    size_t len;
    char *copy;

    if (!s) {
        s = "";
    }
    len = strlen(s);
    copy = (char *)malloc(len + 1u);
    if (copy) {
        memcpy(copy, s, len + 1u);
    }
    return copy;
}

static void free_entry(WarLocEntry *e)
{
    if (!e) {
        return;
    }
    free(e->key);
    free(e->en);
    free(e->translation);
    memset(e, 0, sizeof(*e));
}

void war_loc_catalog_init(WarLocCatalog *cat)
{
    if (!cat) {
        return;
    }
    memset(cat, 0, sizeof(*cat));
}

void war_loc_catalog_free(WarLocCatalog *cat)
{
    size_t i;

    if (!cat) {
        return;
    }
    for (i = 0; i < cat->count; i++) {
        free_entry(&cat->entries[i]);
    }
    free(cat->entries);
    memset(cat, 0, sizeof(*cat));
}

static int catalog_upsert(WarLocCatalog *cat, const char *key, const char *en,
                          const char *translation, const char *hotkey,
                          int max_chars, int cmd_kind, int cmd_arg)
{
    size_t i;
    WarLocEntry *e;

    if (!cat || !key || !key[0]) {
        return 0;
    }
    for (i = 0; i < cat->count; i++) {
        if (cat->entries[i].key && strcmp(cat->entries[i].key, key) == 0) {
            e = &cat->entries[i];
            if (en) {
                free(e->en);
                e->en = loc_strdup(en);
            }
            if (translation) {
                free(e->translation);
                e->translation = loc_strdup(translation);
            }
            if (hotkey && hotkey[0]) {
                snprintf(e->hotkey, sizeof(e->hotkey), "%s", hotkey);
            }
            if (max_chars > 0) {
                e->max_chars = max_chars;
            }
            if (cmd_kind >= 0) {
                e->cmd_kind = cmd_kind;
            }
            if (cmd_arg >= 0) {
                e->cmd_arg = cmd_arg;
            }
            return 1;
        }
    }
    if (cat->count >= cat->capacity) {
        size_t new_cap = cat->capacity ? cat->capacity * 2u : 128u;
        WarLocEntry *next = (WarLocEntry *)realloc(
            cat->entries, new_cap * sizeof(WarLocEntry));

        if (!next) {
            return 0;
        }
        cat->entries = next;
        cat->capacity = new_cap;
    }
    e = &cat->entries[cat->count];
    memset(e, 0, sizeof(*e));
    e->key = loc_strdup(key);
    e->en = loc_strdup(en ? en : "");
    e->translation = loc_strdup(translation ? translation : "");
    if (!e->key || !e->en || !e->translation) {
        free_entry(e);
        return 0;
    }
    if (hotkey && hotkey[0]) {
        snprintf(e->hotkey, sizeof(e->hotkey), "%s", hotkey);
    }
    e->max_chars = max_chars;
    e->cmd_kind = cmd_kind;
    e->cmd_arg = cmd_arg;
    cat->count++;
    return 1;
}

typedef struct {
    const char *p;
    const char *end;
} JsonCursor;

static void skip_ws(JsonCursor *c)
{
    while (c->p < c->end) {
        unsigned char ch = (unsigned char)*c->p;

        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            c->p++;
        } else {
            break;
        }
    }
}

static int parse_hex4(const char *s, unsigned int *out)
{
    unsigned int val = 0;
    int i;

    for (i = 0; i < 4; i++) {
        unsigned char ch = (unsigned char)s[i];
        unsigned int d;

        if (ch >= '0' && ch <= '9') {
            d = (unsigned int)(ch - '0');
        } else if (ch >= 'a' && ch <= 'f') {
            d = (unsigned int)(ch - 'a' + 10);
        } else if (ch >= 'A' && ch <= 'F') {
            d = (unsigned int)(ch - 'A' + 10);
        } else {
            return 0;
        }
        val = (val << 4) | d;
    }
    *out = val;
    return 1;
}

static int append_utf8(char **buf, size_t *len, size_t *cap, unsigned int cp)
{
    unsigned char tmp[4];
    size_t n = 0;

    if (cp <= 0x7fu) {
        tmp[0] = (unsigned char)cp;
        n = 1;
    } else if (cp <= 0x7ffu) {
        tmp[0] = (unsigned char)(0xc0u | (cp >> 6));
        tmp[1] = (unsigned char)(0x80u | (cp & 0x3fu));
        n = 2;
    } else if (cp <= 0xffffu) {
        tmp[0] = (unsigned char)(0xe0u | (cp >> 12));
        tmp[1] = (unsigned char)(0x80u | ((cp >> 6) & 0x3fu));
        tmp[2] = (unsigned char)(0x80u | (cp & 0x3fu));
        n = 3;
    } else if (cp <= 0x10ffffu) {
        tmp[0] = (unsigned char)(0xf0u | (cp >> 18));
        tmp[1] = (unsigned char)(0x80u | ((cp >> 12) & 0x3fu));
        tmp[2] = (unsigned char)(0x80u | ((cp >> 6) & 0x3fu));
        tmp[3] = (unsigned char)(0x80u | (cp & 0x3fu));
        n = 4;
    } else {
        return 0;
    }
    if (*len + n + 1u > *cap) {
        size_t new_cap = (*cap ? *cap : 64u);
        char *next;

        while (new_cap < *len + n + 1u) {
            new_cap *= 2u;
        }
        next = (char *)realloc(*buf, new_cap);
        if (!next) {
            return 0;
        }
        *buf = next;
        *cap = new_cap;
    }
    memcpy(*buf + *len, tmp, n);
    *len += n;
    (*buf)[*len] = '\0';
    return 1;
}

static char *parse_json_string(JsonCursor *c)
{
    char *buf = NULL;
    size_t len = 0;
    size_t cap = 0;

    skip_ws(c);
    if (c->p >= c->end || *c->p != '"') {
        return NULL;
    }
    c->p++;
    buf = (char *)malloc(64);
    if (!buf) {
        return NULL;
    }
    cap = 64;
    buf[0] = '\0';

    while (c->p < c->end) {
        unsigned char ch = (unsigned char)*c->p++;

        if (ch == '"') {
            return buf;
        }
        if (ch == '\\') {
            unsigned char esc;

            if (c->p >= c->end) {
                free(buf);
                return NULL;
            }
            esc = (unsigned char)*c->p++;
            if (esc == '"' || esc == '\\' || esc == '/') {
                if (!append_utf8(&buf, &len, &cap, esc)) {
                    free(buf);
                    return NULL;
                }
            } else if (esc == 'b') {
                if (!append_utf8(&buf, &len, &cap, '\b')) {
                    free(buf);
                    return NULL;
                }
            } else if (esc == 'f') {
                if (!append_utf8(&buf, &len, &cap, '\f')) {
                    free(buf);
                    return NULL;
                }
            } else if (esc == 'n') {
                if (!append_utf8(&buf, &len, &cap, '\n')) {
                    free(buf);
                    return NULL;
                }
            } else if (esc == 'r') {
                if (!append_utf8(&buf, &len, &cap, '\r')) {
                    free(buf);
                    return NULL;
                }
            } else if (esc == 't') {
                if (!append_utf8(&buf, &len, &cap, '\t')) {
                    free(buf);
                    return NULL;
                }
            } else if (esc == 'u') {
                unsigned int cp = 0;

                if (c->end - c->p < 4 || !parse_hex4(c->p, &cp)) {
                    free(buf);
                    return NULL;
                }
                c->p += 4;
                if (cp >= 0xd800u && cp <= 0xdbffu &&
                    c->end - c->p >= 6 && c->p[0] == '\\' && c->p[1] == 'u') {
                    unsigned int low = 0;

                    if (parse_hex4(c->p + 2, &low) &&
                        low >= 0xdc00u && low <= 0xdfffu) {
                        cp = 0x10000u +
                             (((cp - 0xd800u) << 10) | (low - 0xdc00u));
                        c->p += 6;
                    }
                }
                if (!append_utf8(&buf, &len, &cap, cp)) {
                    free(buf);
                    return NULL;
                }
            } else {
                free(buf);
                return NULL;
            }
        } else if (ch < 0x20u) {
            free(buf);
            return NULL;
        } else {
            if (!append_utf8(&buf, &len, &cap, ch)) {
                free(buf);
                return NULL;
            }
        }
    }
    free(buf);
    return NULL;
}

static int parse_json_int(JsonCursor *c, int *out)
{
    int sign = 1;
    long val = 0;
    int digits = 0;

    skip_ws(c);
    if (c->p >= c->end) {
        return 0;
    }
    if (*c->p == '-') {
        sign = -1;
        c->p++;
    }
    while (c->p < c->end && isdigit((unsigned char)*c->p)) {
        val = val * 10 + (*c->p - '0');
        c->p++;
        digits++;
    }
    if (digits == 0) {
        return 0;
    }
    if (c->p < c->end && (*c->p == '.' || *c->p == 'e' || *c->p == 'E')) {
        while (c->p < c->end &&
               (isdigit((unsigned char)*c->p) || *c->p == '.' ||
                *c->p == 'e' || *c->p == 'E' || *c->p == '+' || *c->p == '-')) {
            c->p++;
        }
    }
    if (out) {
        *out = (int)(val * sign);
    }
    return 1;
}

static int skip_json_value(JsonCursor *c, int depth);

static int skip_json_array(JsonCursor *c, int depth)
{
    c->p++;
    skip_ws(c);
    if (c->p < c->end && *c->p == ']') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        if (!skip_json_value(c, depth + 1)) {
            return 0;
        }
        skip_ws(c);
        if (c->p >= c->end) {
            return 0;
        }
        if (*c->p == ',') {
            c->p++;
            continue;
        }
        if (*c->p == ']') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int skip_json_object(JsonCursor *c, int depth)
{
    c->p++;
    skip_ws(c);
    if (c->p < c->end && *c->p == '}') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        char *key = parse_json_string(c);

        if (!key) {
            return 0;
        }
        free(key);
        skip_ws(c);
        if (c->p >= c->end || *c->p != ':') {
            return 0;
        }
        c->p++;
        if (!skip_json_value(c, depth + 1)) {
            return 0;
        }
        skip_ws(c);
        if (c->p >= c->end) {
            return 0;
        }
        if (*c->p == ',') {
            c->p++;
            continue;
        }
        if (*c->p == '}') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int skip_json_value(JsonCursor *c, int depth)
{
    if (depth > 32) {
        return 0;
    }
    skip_ws(c);
    if (c->p >= c->end) {
        return 0;
    }
    if (*c->p == '"') {
        char *s = parse_json_string(c);

        if (!s) {
            return 0;
        }
        free(s);
        return 1;
    }
    if (*c->p == '{') {
        return skip_json_object(c, depth);
    }
    if (*c->p == '[') {
        return skip_json_array(c, depth);
    }
    if (*c->p == '-' || isdigit((unsigned char)*c->p)) {
        return parse_json_int(c, NULL);
    }
    if (c->end - c->p >= 4 && memcmp(c->p, "true", 4) == 0) {
        c->p += 4;
        return 1;
    }
    if (c->end - c->p >= 5 && memcmp(c->p, "false", 5) == 0) {
        c->p += 5;
        return 1;
    }
    if (c->end - c->p >= 4 && memcmp(c->p, "null", 4) == 0) {
        c->p += 4;
        return 1;
    }
    return 0;
}

static int parse_command_meta(JsonCursor *c, int *cmd_kind, int *cmd_arg,
                              char *hotkey, size_t hotkey_cap)
{
    skip_ws(c);
    if (c->p >= c->end || *c->p != '{') {
        return 0;
    }
    c->p++;
    skip_ws(c);
    if (c->p < c->end && *c->p == '}') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        char *field = parse_json_string(c);

        if (!field) {
            return 0;
        }
        skip_ws(c);
        if (c->p >= c->end || *c->p != ':') {
            free(field);
            return 0;
        }
        c->p++;
        skip_ws(c);
        if (strcmp(field, "kind") == 0 && c->p < c->end &&
            (*c->p == '-' || isdigit((unsigned char)*c->p))) {
            int v = -1;

            if (!parse_json_int(c, &v)) {
                free(field);
                return 0;
            }
            if (cmd_kind) {
                *cmd_kind = v;
            }
        } else if (strcmp(field, "arg") == 0 && c->p < c->end &&
                   (*c->p == '-' || isdigit((unsigned char)*c->p))) {
            int v = -1;

            if (!parse_json_int(c, &v)) {
                free(field);
                return 0;
            }
            if (cmd_arg) {
                *cmd_arg = v;
            }
        } else if (strcmp(field, "hotkey") == 0 && c->p < c->end &&
                   *c->p == '"') {
            char *s = parse_json_string(c);

            if (!s) {
                free(field);
                return 0;
            }
            if (hotkey && hotkey_cap > 0 && s[0] && !hotkey[0]) {
                snprintf(hotkey, hotkey_cap, "%s", s);
            }
            free(s);
        } else if (!skip_json_value(c, 2)) {
            free(field);
            return 0;
        }
        free(field);
        skip_ws(c);
        if (c->p >= c->end) {
            return 0;
        }
        if (*c->p == ',') {
            c->p++;
            continue;
        }
        if (*c->p == '}') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int parse_entry_object(WarLocCatalog *cat, const char *entry_key,
                              JsonCursor *c)
{
    char *en_str = NULL;
    char *tr_str = NULL;
    char hotkey[8];
    int max_chars = 0;
    int cmd_kind = -1;
    int cmd_arg = -1;

    hotkey[0] = '\0';
    skip_ws(c);
    if (c->p >= c->end || *c->p != '{') {
        return 0;
    }
    c->p++;
    skip_ws(c);
    if (c->p < c->end && *c->p == '}') {
        c->p++;
        return catalog_upsert(cat, entry_key, "", "", hotkey, 0, -1, -1);
    }
    while (c->p < c->end) {
        char *field = parse_json_string(c);

        if (!field) {
            free(en_str);
            free(tr_str);
            return 0;
        }
        skip_ws(c);
        if (c->p >= c->end || *c->p != ':') {
            free(field);
            free(en_str);
            free(tr_str);
            return 0;
        }
        c->p++;
        skip_ws(c);
        if (strcmp(field, "en") == 0 && c->p < c->end && *c->p == '"') {
            free(en_str);
            en_str = parse_json_string(c);
            if (!en_str) {
                free(field);
                free(tr_str);
                return 0;
            }
        } else if (strcmp(field, "translation") == 0 && c->p < c->end &&
                   *c->p == '"') {
            free(tr_str);
            tr_str = parse_json_string(c);
            if (!tr_str) {
                free(field);
                free(en_str);
                return 0;
            }
        } else if (strcmp(field, "hotkey") == 0 && c->p < c->end &&
                   *c->p == '"') {
            char *s = parse_json_string(c);

            if (!s) {
                free(field);
                free(en_str);
                free(tr_str);
                return 0;
            }
            snprintf(hotkey, sizeof(hotkey), "%s", s);
            free(s);
        } else if (strcmp(field, "max_chars") == 0 && c->p < c->end &&
                   (*c->p == '-' || isdigit((unsigned char)*c->p))) {
            if (!parse_json_int(c, &max_chars)) {
                free(field);
                free(en_str);
                free(tr_str);
                return 0;
            }
        } else if (strcmp(field, "command") == 0 && c->p < c->end &&
                   *c->p == '{') {
            if (!parse_command_meta(c, &cmd_kind, &cmd_arg, hotkey,
                                    sizeof(hotkey))) {
                free(field);
                free(en_str);
                free(tr_str);
                return 0;
            }
        } else if (!skip_json_value(c, 1)) {
            free(field);
            free(en_str);
            free(tr_str);
            return 0;
        }
        free(field);
        skip_ws(c);
        if (c->p >= c->end) {
            free(en_str);
            free(tr_str);
            return 0;
        }
        if (*c->p == ',') {
            c->p++;
            continue;
        }
        if (*c->p == '}') {
            int ok;

            c->p++;
            ok = catalog_upsert(cat, entry_key, en_str, tr_str, hotkey,
                                max_chars, cmd_kind, cmd_arg);
            free(en_str);
            free(tr_str);
            return ok;
        }
        free(en_str);
        free(tr_str);
        return 0;
    }
    free(en_str);
    free(tr_str);
    return 0;
}

static int parse_meta_object(WarLocCatalog *cat, JsonCursor *c)
{
    skip_ws(c);
    if (c->p >= c->end || *c->p != '{') {
        return 0;
    }
    c->p++;
    skip_ws(c);
    if (c->p < c->end && *c->p == '}') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        char *field = parse_json_string(c);

        if (!field) {
            return 0;
        }
        skip_ws(c);
        if (c->p >= c->end || *c->p != ':') {
            free(field);
            return 0;
        }
        c->p++;
        skip_ws(c);
        if (strcmp(field, "language") == 0 && c->p < c->end && *c->p == '"') {
            char *lang = parse_json_string(c);

            if (!lang) {
                free(field);
                return 0;
            }
            if (cat) {
                snprintf(cat->language, sizeof(cat->language), "%s", lang);
            }
            free(lang);
        } else if (!skip_json_value(c, 1)) {
            free(field);
            return 0;
        }
        free(field);
        skip_ws(c);
        if (c->p >= c->end) {
            return 0;
        }
        if (*c->p == ',') {
            c->p++;
            continue;
        }
        if (*c->p == '}') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int parse_entries_object(WarLocCatalog *cat, JsonCursor *c)
{
    skip_ws(c);
    if (c->p >= c->end || *c->p != '{') {
        return 0;
    }
    c->p++;
    skip_ws(c);
    if (c->p < c->end && *c->p == '}') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        char *entry_key = parse_json_string(c);

        if (!entry_key) {
            return 0;
        }
        skip_ws(c);
        if (c->p >= c->end || *c->p != ':') {
            free(entry_key);
            return 0;
        }
        c->p++;
        if (!parse_entry_object(cat, entry_key, c)) {
            free(entry_key);
            return 0;
        }
        free(entry_key);
        skip_ws(c);
        if (c->p >= c->end) {
            return 0;
        }
        if (*c->p == ',') {
            c->p++;
            continue;
        }
        if (*c->p == '}') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int parse_root_json(WarLocCatalog *cat, const char *buf, size_t size)
{
    JsonCursor cur;

    if (!cat || !buf) {
        return 0;
    }
    if (size >= 3 && (unsigned char)buf[0] == 0xefu &&
        (unsigned char)buf[1] == 0xbbu && (unsigned char)buf[2] == 0xbfu) {
        buf += 3;
        size -= 3;
    }
    cur.p = buf;
    cur.end = buf + size;
    skip_ws(&cur);
    if (cur.p >= cur.end || *cur.p != '{') {
        return 0;
    }
    cur.p++;
    skip_ws(&cur);
    if (cur.p < cur.end && *cur.p == '}') {
        return 1;
    }
    while (cur.p < cur.end) {
        char *field = parse_json_string(&cur);

        if (!field) {
            return 0;
        }
        skip_ws(&cur);
        if (cur.p >= cur.end || *cur.p != ':') {
            free(field);
            return 0;
        }
        cur.p++;
        if (strcmp(field, "meta") == 0) {
            if (!parse_meta_object(cat, &cur)) {
                free(field);
                return 0;
            }
        } else if (strcmp(field, "entries") == 0) {
            if (!parse_entries_object(cat, &cur)) {
                free(field);
                return 0;
            }
        } else if (!skip_json_value(&cur, 0)) {
            free(field);
            return 0;
        }
        free(field);
        skip_ws(&cur);
        if (cur.p >= cur.end) {
            return 0;
        }
        if (*cur.p == ',') {
            cur.p++;
            continue;
        }
        if (*cur.p == '}') {
            cur.p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

int war_loc_catalog_load_file(WarLocCatalog *cat, const char *path)
{
    FILE *fp;
    long file_size;
    char *buf;
    size_t read_bytes;
    int ok;

    if (!cat || !path || !path[0]) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    file_size = ftell(fp);
    if (file_size <= 0 || file_size > 4 * 1024 * 1024) {
        fclose(fp);
        return 0;
    }
    rewind(fp);
    buf = (char *)malloc((size_t)file_size + 1u);
    if (!buf) {
        fclose(fp);
        return 0;
    }
    read_bytes = fread(buf, 1u, (size_t)file_size, fp);
    fclose(fp);
    if (read_bytes != (size_t)file_size) {
        free(buf);
        return 0;
    }
    buf[read_bytes] = '\0';
    ok = parse_root_json(cat, buf, read_bytes);
    free(buf);
    return ok;
}

const WarLocEntry *war_loc_catalog_find(const WarLocCatalog *cat,
                                        const char *key)
{
    size_t i;

    if (!cat || !key || !key[0]) {
        return NULL;
    }
    for (i = 0; i < cat->count; i++) {
        if (cat->entries[i].key && strcmp(cat->entries[i].key, key) == 0) {
            return &cat->entries[i];
        }
    }
    return NULL;
}

const char *war_loc_catalog_get(const WarLocCatalog *cat, const char *key,
                                const char *fallback)
{
    const WarLocEntry *e = war_loc_catalog_find(cat, key);

    if (e) {
        if (e->translation && e->translation[0] != '\0') {
            return e->translation;
        }
        if (e->en && e->en[0] != '\0') {
            return e->en;
        }
    }
    return fallback ? fallback : "";
}

static int file_exists(const char *path)
{
    FILE *fp;

    if (!path || !path[0]) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    return 1;
}

static int find_loc_file(const char *data_dir, const char *lang_code,
                         char *out, size_t cap)
{
    char *base;
    const char *candidates[6];
    char buf0[1024];
    char buf1[1024];
    char buf2[1024];
    char buf3[1024];
    char buf4[1024];
    char buf5[1024];
    int count = 0;
    int i;

    if (!lang_code || !lang_code[0] || !out || cap == 0) {
        return 0;
    }
    base = SDL_GetBasePath();
    if (base) {
        snprintf(buf0, sizeof(buf0), "%slocalization\\%s.json", base, lang_code);
        candidates[count++] = buf0;
        snprintf(buf1, sizeof(buf1), "%s..\\localization\\%s.json", base,
                 lang_code);
        candidates[count++] = buf1;
        SDL_free(base);
    }
    if (data_dir && data_dir[0]) {
        snprintf(buf2, sizeof(buf2), "%s\\localization\\%s.json", data_dir,
                 lang_code);
        candidates[count++] = buf2;
        snprintf(buf3, sizeof(buf3), "%s\\..\\localization\\%s.json", data_dir,
                 lang_code);
        candidates[count++] = buf3;
    }
    snprintf(buf4, sizeof(buf4), "localization\\%s.json", lang_code);
    candidates[count++] = buf4;
    snprintf(buf5, sizeof(buf5), "..\\localization\\%s.json", lang_code);
    candidates[count++] = buf5;

    for (i = 0; i < count; i++) {
        if (file_exists(candidates[i])) {
            snprintf(out, cap, "%s", candidates[i]);
            return 1;
        }
    }
    return 0;
}

int war_loc_init(const char *data_dir, const char *lang_code)
{
    return war_loc_set_language(data_dir, lang_code);
}

int war_loc_set_language(const char *data_dir, const char *lang_code)
{
    char path[1024];
    int base_ok = 0;
    int active_ok = 0;

    if (!lang_code || !lang_code[0]) {
        lang_code = "en";
    }
    snprintf(g_lang_code, sizeof(g_lang_code), "%s", lang_code);

    war_loc_catalog_free(&g_base_en);
    war_loc_catalog_init(&g_base_en);
    war_loc_catalog_free(&g_active);
    war_loc_catalog_init(&g_active);
    g_loc_ready = 1;

    if (find_loc_file(data_dir, "en", path, sizeof(path))) {
        base_ok = war_loc_catalog_load_file(&g_base_en, path);
        if (base_ok) {
            fprintf(stderr, "localization: loaded base en (%u entries) from %s\n",
                    (unsigned)g_base_en.count, path);
        } else {
            fprintf(stderr, "localization: failed to parse %s\n", path);
        }
    }
    if (strcmp(g_lang_code, "en") != 0 &&
        find_loc_file(data_dir, g_lang_code, path, sizeof(path))) {
        active_ok = war_loc_catalog_load_file(&g_active, path);
        if (active_ok) {
            fprintf(stderr,
                    "localization: loaded '%s' (%u entries) from %s\n",
                    g_lang_code, (unsigned)g_active.count, path);
        } else {
            fprintf(stderr, "localization: failed to parse %s\n", path);
        }
    }
    return base_ok || active_ok;
}

void war_loc_shutdown(void)
{
    war_loc_catalog_free(&g_base_en);
    war_loc_catalog_free(&g_active);
    g_loc_ready = 0;
    snprintf(g_lang_code, sizeof(g_lang_code), "en");
}

const char *war_loc_current_language(void)
{
    return g_lang_code;
}

size_t war_loc_entry_count(void)
{
    return g_base_en.count > g_active.count ? g_base_en.count : g_active.count;
}

const WarLocEntry *war_loc_find(const char *key)
{
    const WarLocEntry *e;

    if (!g_loc_ready || !key || !key[0]) {
        return NULL;
    }
    e = war_loc_catalog_find(&g_active, key);
    if (e) {
        return e;
    }
    return war_loc_catalog_find(&g_base_en, key);
}

const char *war_loc_get(const char *key, const char *fallback)
{
    const WarLocEntry *e;

    if (!g_loc_ready || !key || !key[0]) {
        return fallback ? fallback : "";
    }
    e = war_loc_catalog_find(&g_active, key);
    if (e) {
        if (e->translation && e->translation[0] != '\0') {
            return e->translation;
        }
        if (e->en && e->en[0] != '\0') {
            return e->en;
        }
    }
    e = war_loc_catalog_find(&g_base_en, key);
    if (e && e->en && e->en[0] != '\0') {
        return e->en;
    }
    return fallback ? fallback : "";
}

const char *war_loc_translate_en(const char *en_text)
{
    size_t i;

    if (!g_loc_ready || !en_text || !en_text[0]) {
        return en_text ? en_text : "";
    }
    for (i = 0; i < g_active.count; i++) {
        const WarLocEntry *e = &g_active.entries[i];

        if (e->en && e->en[0] != '\0' && strcmp(e->en, en_text) == 0) {
            if (e->translation && e->translation[0] != '\0') {
                return e->translation;
            }
            return en_text;
        }
    }
    return en_text;
}
