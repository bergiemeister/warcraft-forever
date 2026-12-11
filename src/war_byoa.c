#include "war_byoa.h"

#include "war_archive.h"
#include "war_dialog.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <direct.h>
#include <windows.h>
#endif

static const char *k_war_files[WAR_BYOA_WAR_FILE_COUNT] = {
    "DATA.WAR",
    "TITLE.WAR",
    "CAVE1.WAR",
    "CAVE2.WAR",
    "CAVE3.WAR",
    "HINTRO1.WAR",
    "HINTRO2.WAR",
    "OINTRO1.WAR",
    "OINTRO2.WAR",
    "OINTRO3.WAR",
    "HFINALE.WAR",
    "OFINALE.WAR",
    "WIN1.WAR",
    "WIN2.WAR",
    "LOSE1.WAR",
    "LOSE2.WAR",
    "HMAP01.WAR",
    "HMAP02.WAR",
    "HMAP03.WAR",
    "HMAP04.WAR",
    "HMAP05.WAR",
    "HMAP06.WAR",
    "HMAP07.WAR",
    "HMAP08.WAR",
    "HMAP09.WAR",
    "HMAP10.WAR",
    "HMAP11.WAR",
    "HMAP12.WAR",
    "OMAP01.WAR",
    "OMAP02.WAR",
    "OMAP03.WAR",
    "OMAP04.WAR",
    "OMAP05.WAR",
    "OMAP06.WAR",
    "OMAP07.WAR",
    "OMAP08.WAR",
    "OMAP09.WAR",
    "OMAP10.WAR",
    "OMAP11.WAR",
    "OMAP12.WAR"
};

static const char *k_driver_files[WAR_BYOA_DRIVER_FILE_COUNT] = {
    "WARCRAFT.OPL",
    "WARCRAFT.AD",
    "ADLIB.MDI",
    "ADLIBG.MDI",
    "JAMMER.DIG",
    "MPU401.MDI",
    "PAS.MDI",
    "PASPLUS.MDI",
    "PROAUDIO.DIG",
    "RAP10.DIG",
    "SB16.DIG",
    "SBAWE32.MDI",
    "SBLASTER.DIG",
    "SBLASTER.MDI",
    "SBPRO.DIG",
    "SBPRO1.MDI",
    "SBPRO2.MDI",
    "ULTRA.DIG",
    "ULTRA.MDI"
};

const char *war_byoa_source_kind_name(WarByoaSourceKind kind)
{
    switch (kind) {
    case WAR_BYOA_SOURCE_GOG:
        return "GOG";
    case WAR_BYOA_SOURCE_BATTLENET:
        return "Battle.net";
    case WAR_BYOA_SOURCE_MANUAL:
        return "DOS / Manual";
    default:
        return "Unknown";
    }
}

const char *war_byoa_data_status_name(WarByoaDataStatus status)
{
    switch (status) {
    case WAR_BYOA_DATA_ORIGINAL_122H:
        return "Original CD v1.22h (4-button menu, needs Multiplayer patch)";
    case WAR_BYOA_DATA_PATCHED_5BTN:
        return "Patched 5-button Multiplayer menu";
    case WAR_BYOA_DATA_CUSTOM_VALID:
        return "Valid DATA.WAR archive";
    default:
        return "Invalid";
    }
}

const char *war_byoa_war_filename(int index)
{
    if (index < 0 || index >= WAR_BYOA_WAR_FILE_COUNT) {
        return NULL;
    }
    return k_war_files[index];
}

const char *war_byoa_driver_filename(int index)
{
    if (index < 0 || index >= WAR_BYOA_DRIVER_FILE_COUNT) {
        return NULL;
    }
    return k_driver_files[index];
}

static void emit_log(WarByoaLogFn cb, void *user, int level,
                     const char *fmt, ...)
{
    char buf[1024];
    va_list ap;

    if (!cb || !fmt) {
        return;
    }
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    cb(user, level, buf);
}

static uint16_t rd16le(const unsigned char *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd32le(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wr16le(unsigned char *p, uint16_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
}

static void wr32le(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
    p[2] = (unsigned char)((v >> 16) & 0xffu);
    p[3] = (unsigned char)((v >> 24) & 0xffu);
}

static void str_copy_trim(char *dst, size_t cap, const char *src)
{
    size_t len;

    if (!dst || cap == 0) {
        return;
    }
    dst[0] = '\0';
    if (!src) {
        return;
    }
    while (*src == ' ' || *src == '\t' || *src == '"' || *src == '\'') {
        src++;
    }
    snprintf(dst, cap, "%s", src);
    len = strlen(dst);
    while (len > 0 && (dst[len - 1] == ' ' || dst[len - 1] == '\t' ||
                       dst[len - 1] == '"' || dst[len - 1] == '\'' ||
                       dst[len - 1] == '\r' || dst[len - 1] == '\n')) {
        dst[--len] = '\0';
    }
#ifdef _WIN32
    for (size_t i = 0; i < len; i++) {
        if (dst[i] == '/') {
            dst[i] = '\\';
        }
    }
#endif
    while (len > 1 && (dst[len - 1] == '\\' || dst[len - 1] == '/')) {
#ifdef _WIN32
        if (len == 3 && dst[1] == ':') {
            break;
        }
#endif
        dst[--len] = '\0';
    }
}

static int join_path(char *out, size_t cap, const char *base, const char *rel)
{
    size_t blen;
    int sep;

    if (!out || cap == 0 || !base || !*base || !rel || !*rel) {
        return 0;
    }
    blen = strlen(base);
    sep = (base[blen - 1] != '\\' && base[blen - 1] != '/');
#ifdef _WIN32
    if (sep) {
        return snprintf(out, cap, "%s\\%s", base, rel) < (int)cap;
    }
#else
    if (sep) {
        return snprintf(out, cap, "%s/%s", base, rel) < (int)cap;
    }
#endif
    return snprintf(out, cap, "%s%s", base, rel) < (int)cap;
}

static int file_exists_readable(const char *path, size_t *out_size)
{
    struct stat st;
    FILE *fp;

    if (!path || !*path) {
        return 0;
    }
    if (stat(path, &st) != 0) {
        return 0;
    }
    if ((st.st_mode & S_IFDIR) != 0) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    if (out_size) {
        *out_size = (size_t)st.st_size;
    }
    return 1;
}

static int dir_exists(const char *path)
{
    struct stat st;

    if (!path || !*path) {
        return 0;
    }
    if (stat(path, &st) != 0) {
        return 0;
    }
    return (st.st_mode & S_IFDIR) != 0;
}

static int ensure_dir_single(const char *path)
{
    if (!path || !*path) {
        return 0;
    }
    if (dir_exists(path)) {
        return 1;
    }
#ifdef _WIN32
    if (_mkdir(path) == 0 || errno == EEXIST) {
        return dir_exists(path);
    }
#else
    if (mkdir(path, 0755) == 0 || errno == EEXIST) {
        return dir_exists(path);
    }
#endif
    return 0;
}

static int ensure_dir_recursive(const char *path)
{
    char tmp[WAR_BYOA_MAX_PATH];
    size_t len;
    size_t i;

    if (!path || !*path) {
        return 0;
    }
    str_copy_trim(tmp, sizeof(tmp), path);
    len = strlen(tmp);
    if (len == 0) {
        return 0;
    }
    if (dir_exists(tmp)) {
        return 1;
    }
    for (i = 1; i < len; i++) {
        if (tmp[i] == '\\' || tmp[i] == '/') {
            char saved = tmp[i];
#ifdef _WIN32
            if (i == 2 && tmp[1] == ':') {
                continue;
            }
#endif
            tmp[i] = '\0';
            if (tmp[0] && !dir_exists(tmp)) {
                ensure_dir_single(tmp);
            }
            tmp[i] = saved;
        }
    }
    return ensure_dir_single(tmp);
}

static void canonicalize_path(const char *in, char *out, size_t cap)
{
#ifdef _WIN32
    char full[WAR_BYOA_MAX_PATH];

    if (_fullpath(full, in, sizeof(full))) {
        str_copy_trim(out, cap, full);
        return;
    }
#endif
    str_copy_trim(out, cap, in);
}

static int paths_equal_ci(const char *a, const char *b)
{
    if (!a || !b) {
        return 0;
    }
    while (*a && *b) {
        unsigned char ca = (unsigned char)tolower((unsigned char)*a);
        unsigned char cb = (unsigned char)tolower((unsigned char)*b);

        if (ca == '/') {
            ca = '\\';
        }
        if (cb == '/') {
            cb = '\\';
        }
        if (ca != cb) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

/* --- FIPS 180-4 SHA-256 --- */

static const uint32_t k_sha256_k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

typedef struct {
    uint32_t state[8];
    uint64_t bitlen;
    unsigned char data[64];
    size_t datalen;
} Sha256Ctx;

static uint32_t rotr32(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32u - n));
}

static void sha256_transform(Sha256Ctx *ctx, const unsigned char block[64])
{
    uint32_t m[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t i;

    for (i = 0; i < 16; i++) {
        size_t j = i * 4;

        m[i] = ((uint32_t)block[j] << 24) | ((uint32_t)block[j + 1] << 16) |
               ((uint32_t)block[j + 2] << 8) | (uint32_t)block[j + 3];
    }
    for (; i < 64; i++) {
        uint32_t s0 = rotr32(m[i - 15], 7) ^ rotr32(m[i - 15], 18) ^
                      (m[i - 15] >> 3);
        uint32_t s1 = rotr32(m[i - 2], 17) ^ rotr32(m[i - 2], 19) ^
                      (m[i - 2] >> 10);

        m[i] = m[i - 16] + s0 + m[i - 7] + s1;
    }
    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];
    f = ctx->state[5];
    g = ctx->state[6];
    h = ctx->state[7];
    for (i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + S1 + ch + k_sha256_k[i] + m[i];
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }
    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
    ctx->state[5] += f;
    ctx->state[6] += g;
    ctx->state[7] += h;
}

static void sha256_init(Sha256Ctx *ctx)
{
    ctx->datalen = 0;
    ctx->bitlen = 0;
    ctx->state[0] = 0x6a09e667u;
    ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u;
    ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu;
    ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu;
    ctx->state[7] = 0x5be0cd19u;
}

static void sha256_update(Sha256Ctx *ctx, const unsigned char *data, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        ctx->data[ctx->datalen++] = data[i];
        if (ctx->datalen == 64) {
            sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
}

static void sha256_final(Sha256Ctx *ctx, uint8_t hash[32])
{
    size_t i = ctx->datalen;

    if (ctx->datalen < 56) {
        ctx->data[i++] = 0x80u;
        while (i < 56) {
            ctx->data[i++] = 0x00u;
        }
    } else {
        ctx->data[i++] = 0x80u;
        while (i < 64) {
            ctx->data[i++] = 0x00u;
        }
        sha256_transform(ctx, ctx->data);
        memset(ctx->data, 0, 56);
    }
    ctx->bitlen += (uint64_t)ctx->datalen * 8u;
    ctx->data[63] = (unsigned char)(ctx->bitlen & 0xffu);
    ctx->data[62] = (unsigned char)((ctx->bitlen >> 8) & 0xffu);
    ctx->data[61] = (unsigned char)((ctx->bitlen >> 16) & 0xffu);
    ctx->data[60] = (unsigned char)((ctx->bitlen >> 24) & 0xffu);
    ctx->data[59] = (unsigned char)((ctx->bitlen >> 32) & 0xffu);
    ctx->data[58] = (unsigned char)((ctx->bitlen >> 40) & 0xffu);
    ctx->data[57] = (unsigned char)((ctx->bitlen >> 48) & 0xffu);
    ctx->data[56] = (unsigned char)((ctx->bitlen >> 56) & 0xffu);
    sha256_transform(ctx, ctx->data);
    for (i = 0; i < 8; i++) {
        hash[i * 4] = (uint8_t)((ctx->state[i] >> 24) & 0xffu);
        hash[i * 4 + 1] = (uint8_t)((ctx->state[i] >> 16) & 0xffu);
        hash[i * 4 + 2] = (uint8_t)((ctx->state[i] >> 8) & 0xffu);
        hash[i * 4 + 3] = (uint8_t)(ctx->state[i] & 0xffu);
    }
}

void war_byoa_sha256_bytes(const unsigned char *data, size_t len,
                           uint8_t out_hash[32])
{
    Sha256Ctx ctx;

    sha256_init(&ctx);
    if (data && len > 0) {
        sha256_update(&ctx, data, len);
    }
    sha256_final(&ctx, out_hash);
}

void war_byoa_sha256_to_hex(const uint8_t hash[32], char out_hex[65])
{
    static const char hex[] = "0123456789ABCDEF";
    size_t i;

    for (i = 0; i < 32; i++) {
        out_hex[i * 2] = hex[(hash[i] >> 4) & 0x0fu];
        out_hex[i * 2 + 1] = hex[hash[i] & 0x0fu];
    }
    out_hex[64] = '\0';
}

int war_byoa_sha256_file(const char *path, char out_hex[65], size_t *out_size)
{
    FILE *fp;
    unsigned char buf[16384];
    Sha256Ctx ctx;
    uint8_t hash[32];
    size_t total = 0;
    size_t n;

    if (!path || !out_hex) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    sha256_init(&ctx);
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        sha256_update(&ctx, buf, n);
        total += n;
    }
    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    sha256_final(&ctx, hash);
    war_byoa_sha256_to_hex(hash, out_hex);
    if (out_size) {
        *out_size = total;
    }
    return 1;
}

/* --- Source Detection --- */

static int has_gog_markers(const char *dir)
{
    char probe[WAR_BYOA_MAX_PATH];

    if (join_path(probe, sizeof(probe), dir, "goggame-1706049527.info") &&
        file_exists_readable(probe, NULL)) {
        return 1;
    }
    if (join_path(probe, sizeof(probe), dir, "gog.ico") &&
        file_exists_readable(probe, NULL)) {
        return 1;
    }
    if (join_path(probe, sizeof(probe), dir, "WAR1.CUE") &&
        file_exists_readable(probe, NULL)) {
        return 1;
    }
    return 0;
}

static int has_bnet_parent_markers(const char *game_dir)
{
    char parent1[WAR_BYOA_MAX_PATH];
    char parent2[WAR_BYOA_MAX_PATH];
    char probe[WAR_BYOA_MAX_PATH];
    size_t len;

    str_copy_trim(parent1, sizeof(parent1), game_dir);
    len = strlen(parent1);
    while (len > 0 && parent1[len - 1] != '\\' && parent1[len - 1] != '/') {
        parent1[--len] = '\0';
    }
    while (len > 1 && (parent1[len - 1] == '\\' || parent1[len - 1] == '/')) {
        parent1[--len] = '\0';
    }
    if (!parent1[0]) {
        return 0;
    }
    str_copy_trim(parent2, sizeof(parent2), parent1);
    len = strlen(parent2);
    while (len > 0 && parent2[len - 1] != '\\' && parent2[len - 1] != '/') {
        parent2[--len] = '\0';
    }
    while (len > 1 && (parent2[len - 1] == '\\' || parent2[len - 1] == '/')) {
        parent2[--len] = '\0';
    }
    if (!parent2[0]) {
        return 0;
    }
    if (join_path(probe, sizeof(probe), parent2, "Warcraft.bat") &&
        file_exists_readable(probe, NULL)) {
        return 1;
    }
    if (join_path(probe, sizeof(probe), parent2, "Data\\war1\\.residency") &&
        file_exists_readable(probe, NULL)) {
        return 1;
    }
    return 0;
}

int war_byoa_probe_path(const char *path, WarByoaDetectedSource *out)
{
    char cleaned[WAR_BYOA_MAX_PATH];
    char canon_root[WAR_BYOA_MAX_PATH];
    char candidate[WAR_BYOA_MAX_PATH];
    char probe[WAR_BYOA_MAX_PATH];

    if (!path || !*path || !out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    str_copy_trim(cleaned, sizeof(cleaned), path);
    if (!dir_exists(cleaned)) {
        return 0;
    }
    canonicalize_path(cleaned, canon_root, sizeof(canon_root));

    /* Case 1: Battle.net root (<root>\dos\WARCRAFT\DATA\DATA.WAR) */
    if (join_path(candidate, sizeof(candidate), canon_root, "dos\\WARCRAFT") &&
        join_path(probe, sizeof(probe), candidate, "DATA\\DATA.WAR") &&
        file_exists_readable(probe, NULL)) {
        out->kind = WAR_BYOA_SOURCE_BATTLENET;
        snprintf(out->root_path, sizeof(out->root_path), "%s", canon_root);
        snprintf(out->game_dir, sizeof(out->game_dir), "%s", candidate);
        snprintf(out->label, sizeof(out->label),
                 "Battle.net Edition (dos\\WARCRAFT)");
        return 1;
    }

    /* Case 2: Direct root (<root>\DATA\DATA.WAR) */
    if (join_path(probe, sizeof(probe), canon_root, "DATA\\DATA.WAR") &&
        file_exists_readable(probe, NULL)) {
        if (has_gog_markers(canon_root)) {
            out->kind = WAR_BYOA_SOURCE_GOG;
            snprintf(out->label, sizeof(out->label), "GOG.com Edition");
        } else if (has_bnet_parent_markers(canon_root)) {
            out->kind = WAR_BYOA_SOURCE_BATTLENET;
            snprintf(out->label, sizeof(out->label), "Battle.net Edition");
        } else {
            out->kind = WAR_BYOA_SOURCE_MANUAL;
            snprintf(out->label, sizeof(out->label), "DOS CD / Manual Folder");
        }
        snprintf(out->root_path, sizeof(out->root_path), "%s", canon_root);
        snprintf(out->game_dir, sizeof(out->game_dir), "%s", canon_root);
        return 1;
    }

    /* Case 3: Wrapped WARCRAFT subdir (<root>\WARCRAFT\DATA\DATA.WAR) */
    if (join_path(candidate, sizeof(candidate), canon_root, "WARCRAFT") &&
        join_path(probe, sizeof(probe), candidate, "DATA\\DATA.WAR") &&
        file_exists_readable(probe, NULL)) {
        out->kind = has_bnet_parent_markers(candidate)
                        ? WAR_BYOA_SOURCE_BATTLENET
                        : WAR_BYOA_SOURCE_MANUAL;
        snprintf(out->root_path, sizeof(out->root_path), "%s", canon_root);
        snprintf(out->game_dir, sizeof(out->game_dir), "%s", candidate);
        snprintf(out->label, sizeof(out->label), "%s (WARCRAFT)",
                 war_byoa_source_kind_name(out->kind));
        return 1;
    }

    /* Case 4: User pointed directly to the DATA folder (<root>\DATA.WAR) */
    if (join_path(probe, sizeof(probe), canon_root, "DATA.WAR") &&
        file_exists_readable(probe, NULL)) {
        char parent[WAR_BYOA_MAX_PATH];
        size_t len;

        str_copy_trim(parent, sizeof(parent), canon_root);
        len = strlen(parent);
        while (len > 0 && parent[len - 1] != '\\' && parent[len - 1] != '/') {
            parent[--len] = '\0';
        }
        while (len > 1 && (parent[len - 1] == '\\' || parent[len - 1] == '/')) {
            parent[--len] = '\0';
        }
        if (parent[0] &&
            join_path(probe, sizeof(probe), parent, "DATA\\DATA.WAR") &&
            file_exists_readable(probe, NULL)) {
            return war_byoa_probe_path(parent, out);
        }
    }

    return 0;
}

static void add_discovered(WarByoaDetectedSource *out, int *count, int max_out,
                           const char *candidate)
{
    WarByoaDetectedSource found;
    int i;

    if (!out || !count || *count >= max_out || !candidate || !*candidate) {
        return;
    }
    if (!war_byoa_probe_path(candidate, &found)) {
        return;
    }
    for (i = 0; i < *count; i++) {
        if (paths_equal_ci(out[i].game_dir, found.game_dir)) {
            return;
        }
    }
    out[*count] = found;
    (*count)++;
}

#ifdef _WIN32
typedef LONG(WINAPI *RegOpenKeyExAFn)(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
typedef LONG(WINAPI *RegQueryValueExAFn)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE,
                                         LPDWORD);
typedef LONG(WINAPI *RegCloseKeyFn)(HKEY);

static void query_reg_path(HMODULE advapi, HKEY root, const char *subkey,
                           const char *val_name, char *out, size_t cap)
{
    RegOpenKeyExAFn pOpen;
    RegQueryValueExAFn pQuery;
    RegCloseKeyFn pClose;
    HKEY hk = NULL;
    DWORD type = 0;
    DWORD sz = (DWORD)cap;

    if (!advapi || !out || cap == 0) {
        return;
    }
    out[0] = '\0';
    pOpen = (RegOpenKeyExAFn)(void *)GetProcAddress(advapi, "RegOpenKeyExA");
    pQuery =
        (RegQueryValueExAFn)(void *)GetProcAddress(advapi, "RegQueryValueExA");
    pClose = (RegCloseKeyFn)(void *)GetProcAddress(advapi, "RegCloseKey");
    if (!pOpen || !pQuery || !pClose) {
        return;
    }
    if (pOpen(root, subkey, 0, KEY_READ, &hk) == ERROR_SUCCESS) {
        if (pQuery(hk, val_name, NULL, &type, (LPBYTE)out, &sz) ==
                ERROR_SUCCESS &&
            (type == REG_SZ || type == REG_EXPAND_SZ)) {
            out[cap - 1] = '\0';
        } else {
            out[0] = '\0';
        }
        pClose(hk);
    }
}
#endif

int war_byoa_discover_sources(WarByoaDetectedSource *out, int max_out)
{
    int count = 0;
    const char *env_src;
    static const char *const rel_fallbacks[] = {
        "OriginalInstalls\\GOG Games\\Warcraft Orcs & Humans",
        "OriginalInstalls\\Battlenet\\Warcraft Orcs & Humans",
        "..\\OriginalInstalls\\GOG Games\\Warcraft Orcs & Humans",
        "..\\OriginalInstalls\\Battlenet\\Warcraft Orcs & Humans",
        "..\\..\\OriginalInstalls\\GOG Games\\Warcraft Orcs & Humans",
        "..\\..\\OriginalInstalls\\Battlenet\\Warcraft Orcs & Humans",
        "..\\..\\..\\OriginalInstalls\\GOG Games\\Warcraft Orcs & Humans",
        "..\\..\\..\\OriginalInstalls\\Battlenet\\Warcraft Orcs & Humans",
        "..\\coop-anything\\local\\test-install\\game\\dos\\WARCRAFT",
        "..\\..\\coop-anything\\local\\test-install\\game\\dos\\WARCRAFT"
    };
    size_t i;

    if (!out || max_out <= 0) {
        return 0;
    }

    env_src = getenv("WAR_BYOA_SOURCE");
    if (env_src && *env_src) {
        add_discovered(out, &count, max_out, env_src);
    }

#ifdef _WIN32
    {
        HMODULE advapi = LoadLibraryA("advapi32.dll");
        char reg_val[WAR_BYOA_MAX_PATH];
        static const char *const reg_keys[][2] = {
            {"SOFTWARE\\WOW6432Node\\GOG.com\\Games\\1706049527", "path"},
            {"SOFTWARE\\GOG.com\\Games\\1706049527", "path"},
            {"SOFTWARE\\WOW6432Node\\GOG.com\\Games\\1706049527",
             "workingDir"},
            {"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft",
             "InstallLocation"},
            {"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft: Orcs & Humans",
             "InstallLocation"},
            {"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft: Orcs & Humans",
             "InstallLocation"}
        };
        const char *pf86 = getenv("ProgramFiles(x86)");
        const char *pf = getenv("ProgramFiles");
        const char *user_prof = getenv("USERPROFILE");
        char buf[WAR_BYOA_MAX_PATH];

        if (advapi) {
            for (i = 0; i < sizeof(reg_keys) / sizeof(reg_keys[0]); i++) {
                query_reg_path(advapi, HKEY_LOCAL_MACHINE, reg_keys[i][0],
                               reg_keys[i][1], reg_val, sizeof(reg_val));
                if (reg_val[0]) {
                    add_discovered(out, &count, max_out, reg_val);
                }
            }
            FreeLibrary(advapi);
        }

        /* Standard GOG & Battle.net Windows install paths */
        add_discovered(out, &count, max_out,
                       "C:\\GOG Games\\Warcraft Orcs & Humans");
        add_discovered(out, &count, max_out,
                       "D:\\GOG Games\\Warcraft Orcs & Humans");
        add_discovered(out, &count, max_out,
                       "E:\\GOG Games\\Warcraft Orcs & Humans");
        add_discovered(out, &count, max_out,
                       "C:\\Games\\Warcraft Orcs & Humans");
        add_discovered(out, &count, max_out,
                       "D:\\Games\\Warcraft Orcs & Humans");
        add_discovered(out, &count, max_out,
                       "C:\\Games\\Warcraft");
        if (pf86 && *pf86) {
            if (join_path(buf, sizeof(buf), pf86,
                          "GOG Galaxy\\Games\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
            if (join_path(buf, sizeof(buf), pf86,
                          "Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
            if (join_path(buf, sizeof(buf), pf86,
                          "Battle.net\\Games\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
            if (join_path(buf, sizeof(buf), pf86,
                          "Blizzard\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
        }
        if (pf && *pf) {
            if (join_path(buf, sizeof(buf), pf,
                          "GOG Galaxy\\Games\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
            if (join_path(buf, sizeof(buf), pf, "Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
        }
        if (user_prof && *user_prof) {
            if (join_path(buf, sizeof(buf), user_prof,
                          "Games\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
            if (join_path(buf, sizeof(buf), user_prof,
                          "Documents\\COOP\\Projects\\Warcraft\\OriginalInstalls\\GOG Games\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
            if (join_path(buf, sizeof(buf), user_prof,
                          "Documents\\COOP\\Projects\\Warcraft\\OriginalInstalls\\Battlenet\\Warcraft Orcs & Humans")) {
                add_discovered(out, &count, max_out, buf);
            }
        }

        /* Also probe relative to executable directory */
        {
            char exe_path[WAR_BYOA_MAX_PATH];
            DWORD elen = GetModuleFileNameA(NULL, exe_path, sizeof(exe_path));

            if (elen > 0 && elen < sizeof(exe_path)) {
                size_t k = elen;

                while (k > 0 && exe_path[k - 1] != '\\' &&
                       exe_path[k - 1] != '/') {
                    exe_path[--k] = '\0';
                }
                while (k > 1 && (exe_path[k - 1] == '\\' ||
                                 exe_path[k - 1] == '/')) {
                    exe_path[--k] = '\0';
                }
                for (i = 0; i < sizeof(rel_fallbacks) / sizeof(rel_fallbacks[0]);
                     i++) {
                    if (join_path(buf, sizeof(buf), exe_path,
                                  rel_fallbacks[i])) {
                        add_discovered(out, &count, max_out, buf);
                    }
                }
            }
        }
    }
#endif

    for (i = 0; i < sizeof(rel_fallbacks) / sizeof(rel_fallbacks[0]); i++) {
        add_discovered(out, &count, max_out, rel_fallbacks[i]);
    }
    return count;
}

/* --- Validation & Integrity Checks --- */

static int check_flic_header(const char *path, size_t *out_size)
{
    FILE *fp;
    unsigned char hdr[16];
    size_t fsz = 0;

    if (!file_exists_readable(path, &fsz) || fsz < 128u) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    if (out_size) {
        *out_size = fsz;
    }
    /* FLIC magic: 0xAF12 at offset 4 (0xAF11 for FLI) */
    {
        uint16_t magic = rd16le(hdr + 4);
        uint32_t declared = rd32le(hdr);

        if ((magic != 0xAF12u && magic != 0xAF11u) || declared > fsz + 64u) {
            return 0;
        }
    }
    return 1;
}

static int validate_data_war(const char *path, WarByoaValidation *val,
                             int verbose, WarByoaLogFn log_cb, void *log_user)
{
    size_t war_size = 0;
    unsigned char *raw;
    uint32_t version;
    uint32_t count;
    uint32_t i;
    uint8_t hash[32];
    WarDialog dlg;

    raw = war_read_file(path, &war_size);
    if (!raw || war_size < 16u) {
        free(raw);
        snprintf(val->first_issue, sizeof(val->first_issue),
                 "Cannot read DATA\\DATA.WAR");
        return 0;
    }
    val->data_war_size = war_size;
    war_byoa_sha256_bytes(raw, war_size, hash);
    war_byoa_sha256_to_hex(hash, val->data_war_sha256);

    version = rd32le(raw);
    count = rd32le(raw + 4);
    if (version != 0x18u || count < 583u ||
        (uint64_t)count * 4u > (uint64_t)war_size - 8u) {
        free(raw);
        snprintf(val->first_issue, sizeof(val->first_issue),
                 "DATA.WAR header invalid (ver=0x%x count=%u)",
                 (unsigned)version, (unsigned)count);
        return 0;
    }
    for (i = 0; i < count; i++) {
        uint32_t off = rd32le(raw + 8u + (size_t)i * 4u);

        if (off != 0xFFFFFFFFu && (uint64_t)off + 4u > (uint64_t)war_size) {
            free(raw);
            snprintf(val->first_issue, sizeof(val->first_issue),
                     "DATA.WAR offset[%u]=0x%x exceeds file size",
                     (unsigned)i, (unsigned)off);
            return 0;
        }
    }
    val->data_war_entries = count;

    if (!war_dialog_load(raw, war_size, 0x105u, &dlg)) {
        free(raw);
        snprintf(val->first_issue, sizeof(val->first_issue),
                 "DATA.WAR resource 0x105 (main menu) failed LZSS decode");
        return 0;
    }
    if (dlg.count == 5 && dlg.items[0].code == 0 && dlg.items[1].code == 4) {
        val->data_war_status = WAR_BYOA_DATA_PATCHED_5BTN;
    } else if (strcmp(val->data_war_sha256, WAR_BYOA_ORIG_DATA_WAR_SHA256) ==
               0) {
        val->data_war_status = WAR_BYOA_DATA_ORIGINAL_122H;
    } else {
        val->data_war_status = WAR_BYOA_DATA_CUSTOM_VALID;
    }
    war_dialog_free(&dlg);

    /* Spot-check font 0xd7 and scenario 0x77 */
    {
        size_t sz = 0;
        unsigned char *font = war_load_resource(raw, war_size, 0xd7u, &sz);
        unsigned char *scn = war_load_resource(raw, war_size, 0x77u, &sz);

        if (!font || !scn) {
            free(font);
            free(scn);
            free(raw);
            snprintf(val->first_issue, sizeof(val->first_issue),
                     "DATA.WAR core resources (0xd7 / 0x77) failed to decode");
            return 0;
        }
        free(font);
        free(scn);
    }

    free(raw);
    if (verbose) {
        emit_log(log_cb, log_user, 0,
                 "  [OK] DATA\\DATA.WAR (%u bytes, %u entries, %s)",
                 (unsigned)val->data_war_size,
                 (unsigned)val->data_war_entries,
                 war_byoa_data_status_name(val->data_war_status));
    }
    return 1;
}

int war_byoa_validate_source(const char *path, WarByoaValidation *out,
                             int verbose, WarByoaLogFn log_cb, void *log_user)
{
    WarByoaDetectedSource det;
    char file_path[WAR_BYOA_MAX_PATH];
    char rel[128];
    int i;

    if (!path || !*path || !out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->war_files_total = WAR_BYOA_WAR_FILE_COUNT;
    out->driver_files_total = WAR_BYOA_DRIVER_FILE_COUNT;

    if (!war_byoa_probe_path(path, &det)) {
        snprintf(out->first_issue, sizeof(out->first_issue),
                 "No Warcraft installation (DATA\\DATA.WAR) found under '%s'",
                 path);
        return 0;
    }
    out->kind = det.kind;
    snprintf(out->game_dir, sizeof(out->game_dir), "%s", det.game_dir);

    /* Optional WAR.EXE check */
    if (join_path(file_path, sizeof(file_path), det.game_dir, "WAR.EXE") &&
        war_byoa_sha256_file(file_path, out->war_exe_sha256,
                             &out->war_exe_size)) {
        out->war_exe_present = 1;
        out->war_exe_v122h =
            (out->war_exe_size == WAR_BYOA_ORIG_WAR_EXE_SIZE &&
             strcmp(out->war_exe_sha256, WAR_BYOA_ORIG_WAR_EXE_SHA256) == 0);
        if (verbose) {
            emit_log(log_cb, log_user, 0,
                     "  [OK] WAR.EXE (%u bytes, %s)",
                     (unsigned)out->war_exe_size,
                     out->war_exe_v122h ? "DOS CD v1.22h verified"
                                        : "custom/other version");
        }
    } else if (verbose) {
        emit_log(log_cb, log_user, 1,
                 "  [INFO] WAR.EXE not found (optional if importing DATA + DRIVERS)");
    }

    /* Check DATA.WAR + 39 FLIC .WAR files */
    for (i = 0; i < WAR_BYOA_WAR_FILE_COUNT; i++) {
        const char *name = k_war_files[i];
        size_t fsz = 0;

        snprintf(rel, sizeof(rel), "DATA\\%s", name);
        if (!join_path(file_path, sizeof(file_path), det.game_dir, rel) ||
            !file_exists_readable(file_path, &fsz)) {
            out->missing_count++;
            if (!out->first_issue[0]) {
                snprintf(out->first_issue, sizeof(out->first_issue),
                         "Missing required file: %s", rel);
            }
            if (verbose) {
                emit_log(log_cb, log_user, 2, "  [MISS] %s", rel);
            }
            continue;
        }
        out->war_files_present++;
        if (i == 0) {
            if (validate_data_war(file_path, out, verbose, log_cb, log_user)) {
                out->data_war_ok = 1;
                out->war_files_valid++;
            } else {
                out->corrupt_count++;
            }
        } else {
            if (check_flic_header(file_path, &fsz)) {
                out->war_files_valid++;
                if (verbose) {
                    emit_log(log_cb, log_user, 0, "  [OK] %s (%u bytes, FLIC)",
                             rel, (unsigned)fsz);
                }
            } else {
                out->corrupt_count++;
                if (!out->first_issue[0]) {
                    snprintf(out->first_issue, sizeof(out->first_issue),
                             "Corrupt or invalid FLIC header: %s", rel);
                }
                if (verbose) {
                    emit_log(log_cb, log_user, 2,
                             "  [BAD] %s (invalid FLIC header)", rel);
                }
            }
        }
    }

    /* Check DRIVERS\* */
    for (i = 0; i < WAR_BYOA_DRIVER_FILE_COUNT; i++) {
        const char *name = k_driver_files[i];
        size_t fsz = 0;

        snprintf(rel, sizeof(rel), "DRIVERS\\%s", name);
        if (!join_path(file_path, sizeof(file_path), det.game_dir, rel) ||
            !file_exists_readable(file_path, &fsz)) {
            out->missing_count++;
            if (!out->first_issue[0]) {
                snprintf(out->first_issue, sizeof(out->first_issue),
                         "Missing required driver file: %s", rel);
            }
            if (verbose) {
                emit_log(log_cb, log_user, 2, "  [MISS] %s", rel);
            }
            continue;
        }
        out->driver_files_present++;
        if (fsz > 0) {
            out->driver_files_valid++;
            if (i == 0) {
                out->opl_present = 1;
            }
            if (verbose) {
                emit_log(log_cb, log_user, 0, "  [OK] %s (%u bytes)",
                         rel, (unsigned)fsz);
            }
        } else {
            out->corrupt_count++;
            if (!out->first_issue[0]) {
                snprintf(out->first_issue, sizeof(out->first_issue),
                         "Empty driver file: %s", rel);
            }
        }
    }

    out->valid = (out->data_war_ok && out->opl_present &&
                  out->war_files_valid == WAR_BYOA_WAR_FILE_COUNT &&
                  out->driver_files_valid == WAR_BYOA_DRIVER_FILE_COUNT &&
                  out->missing_count == 0 && out->corrupt_count == 0);
    return out->valid;
}

/* --- LZSS Encoder & DATA.WAR 5-Button Multiplayer Patcher --- */

unsigned char *war_byoa_lzss_encode(const unsigned char *data, size_t size,
                                     size_t *out_size)
{
    unsigned char ring[0x1000];
    size_t r = 0;
    size_t i = 0;
    size_t cap;
    size_t len = 0;
    unsigned char *out;

    if (!out_size) {
        return NULL;
    }
    *out_size = 0;
    if (!data && size > 0) {
        return NULL;
    }
    cap = size + (size / 8u) + 32u;
    out = (unsigned char *)malloc(cap);
    if (!out) {
        return NULL;
    }
    memset(ring, 0, sizeof(ring));

    while (i < size) {
        size_t flag_pos = len++;
        unsigned char flags = 0;
        int bit;

        out[flag_pos] = 0;
        for (bit = 0; bit < 8 && i < size; bit++) {
            size_t best_len = 0;
            size_t best_off = 0;
            size_t maxlen = size - i;
            size_t off;

            if (maxlen > 18u) {
                maxlen = 18u;
            }
            if (maxlen >= 3u) {
                for (off = 0; off < 0x1000u; off++) {
                    unsigned char tmp_ring[0x1000];
                    unsigned char tmp_used[0x1000];
                    size_t rr = r;
                    size_t oo = off;
                    size_t ln = 0;

                    if (ring[off] != data[i]) {
                        continue;
                    }
                    /* Fast probe up to maxlen with overlap simulation */
                    memset(tmp_used, 0, sizeof(tmp_used));
                    while (ln < maxlen) {
                        unsigned char c =
                            tmp_used[oo] ? tmp_ring[oo] : ring[oo];

                        if (c != data[i + ln]) {
                            break;
                        }
                        tmp_ring[rr] = c;
                        tmp_used[rr] = 1;
                        rr = (rr + 1u) & 0xFFFu;
                        oo = (oo + 1u) & 0xFFFu;
                        ln++;
                    }
                    if (ln > best_len) {
                        best_len = ln;
                        best_off = off;
                        if (ln == maxlen) {
                            break;
                        }
                    }
                }
            }

            if (best_len >= 3u) {
                uint16_t w =
                    (uint16_t)(best_off | ((best_len - 3u) << 12));
                size_t k;

                if (len + 2u > cap) {
                    free(out);
                    return NULL;
                }
                out[len++] = (unsigned char)(w & 0xffu);
                out[len++] = (unsigned char)((w >> 8) & 0xffu);
                off = best_off;
                for (k = 0; k < best_len; k++) {
                    ring[r] = ring[off];
                    r = (r + 1u) & 0xFFFu;
                    off = (off + 1u) & 0xFFFu;
                }
                i += best_len;
            } else {
                if (len + 1u > cap) {
                    free(out);
                    return NULL;
                }
                flags |= (unsigned char)(1u << bit);
                out[len++] = data[i];
                ring[r] = data[i];
                r = (r + 1u) & 0xFFFu;
                i++;
            }
        }
        out[flag_pos] = flags;
    }

    *out_size = len;
    return out;
}

typedef struct {
    uint16_t kind;
    uint16_t flags;
    int16_t x;
    int16_t y;
    uint16_t result;
    uint32_t art;
    uint32_t pressed;
    uint32_t text;
    uint16_t code;
    uint16_t unused;
    uint16_t hotkey;
} RawDialogItem;

static int build_patched_main_menu_res(const unsigned char *res, size_t res_size,
                                       unsigned char **out_res,
                                       size_t *out_size)
{
    static const char sp_text[] = "@1S@2ingle Player";
    static const char mp_text[] = "@1M@2ultiplayer";
    uint32_t items_start;
    uint32_t off;
    RawDialogItem raw_items[8];
    int count = 0;
    RawDialogItem ordered[5];
    int idx_by_code[4] = {-1, -1, -1, -1};
    size_t new_size;
    unsigned char *buf;
    uint32_t sp_off;
    uint32_t mp_off;
    int i;

    if (!res || res_size < 0x30u) {
        return 0;
    }
    items_start = rd32le(res + 0x26);
    if (items_start >= res_size) {
        return 0;
    }
    off = items_start;
    while (count < 8 && (uint64_t)off + 2u <= (uint64_t)res_size) {
        uint16_t kind = rd16le(res + off);

        if (kind == 0xffffu) {
            break;
        }
        if ((uint64_t)off + 0x1cu > (uint64_t)res_size) {
            return 0;
        }
        raw_items[count].kind = kind;
        raw_items[count].flags = rd16le(res + off + 2);
        raw_items[count].x = (int16_t)rd16le(res + off + 4);
        raw_items[count].y = (int16_t)rd16le(res + off + 6);
        raw_items[count].result = rd16le(res + off + 8);
        raw_items[count].art = rd32le(res + off + 0x0a);
        raw_items[count].pressed = rd32le(res + off + 0x0e);
        raw_items[count].text = rd32le(res + off + 0x12);
        raw_items[count].code = rd16le(res + off + 0x16);
        raw_items[count].unused = rd16le(res + off + 0x18);
        raw_items[count].hotkey = rd16le(res + off + 0x1a);
        count++;
        off += 0x1cu;
    }
    if (count != 4) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (raw_items[i].code >= 4u) {
            return 0;
        }
        idx_by_code[raw_items[i].code] = i;
    }
    for (i = 0; i < 4; i++) {
        if (idx_by_code[i] < 0) {
            return 0;
        }
    }

    sp_off = items_start + 5u * 0x1cu + 2u;
    mp_off = sp_off + (uint32_t)sizeof(sp_text);
    new_size = (size_t)mp_off + sizeof(mp_text);

    ordered[0] = raw_items[idx_by_code[0]];
    ordered[0].y = 23;
    ordered[0].text = sp_off;

    memset(&ordered[1], 0, sizeof(ordered[1]));
    ordered[1].kind = 0;
    ordered[1].flags = 0;
    ordered[1].x = 0x68;
    ordered[1].y = 40;
    ordered[1].result = 0;
    ordered[1].art = 0x32u;
    ordered[1].pressed = 0x3au;
    ordered[1].text = mp_off;
    ordered[1].code = 4;
    ordered[1].unused = 0;
    ordered[1].hotkey = 'M';

    ordered[2] = raw_items[idx_by_code[1]];
    ordered[2].y = 57;
    ordered[3] = raw_items[idx_by_code[2]];
    ordered[3].y = 74;
    ordered[4] = raw_items[idx_by_code[3]];
    ordered[4].y = 93;

    buf = (unsigned char *)malloc(new_size);
    if (!buf) {
        return 0;
    }
    memcpy(buf, res, items_start);
    off = items_start;
    for (i = 0; i < 5; i++) {
        wr16le(buf + off, ordered[i].kind);
        wr16le(buf + off + 2, ordered[i].flags);
        wr16le(buf + off + 4, (uint16_t)ordered[i].x);
        wr16le(buf + off + 6, (uint16_t)ordered[i].y);
        wr16le(buf + off + 8, ordered[i].result);
        wr32le(buf + off + 0x0a, ordered[i].art);
        wr32le(buf + off + 0x0e, ordered[i].pressed);
        wr32le(buf + off + 0x12, ordered[i].text);
        wr16le(buf + off + 0x16, ordered[i].code);
        wr16le(buf + off + 0x18, ordered[i].unused);
        wr16le(buf + off + 0x1a, ordered[i].hotkey);
        off += 0x1cu;
    }
    wr16le(buf + off, 0xffffu);
    memcpy(buf + sp_off, sp_text, sizeof(sp_text));
    memcpy(buf + mp_off, mp_text, sizeof(mp_text));

    *out_res = buf;
    *out_size = new_size;
    return 1;
}

static int build_patched_game_type_res(const unsigned char *res, size_t res_size,
                                       unsigned char **out_res,
                                       size_t *out_size)
{
    static const char orig_title[] = "Select Game Type";
    static const char new_title[] = "Multiplayer";
    static const char new_caption[] = "@1Coop @2Game";
    uint32_t items_start;
    uint32_t off;
    uint32_t title_off;
    uint32_t cap_off;
    size_t cap_len;
    RawDialogItem raw_items[8];
    int count = 0;
    unsigned char *buf;
    int i;

    if (!res || res_size < 0x16eu) {
        return 0;
    }
    items_start = rd32le(res + 0x26);
    if (items_start >= res_size) {
        return 0;
    }
    off = items_start;
    while (count < 8 && (uint64_t)off + 2u <= (uint64_t)res_size) {
        uint16_t kind = rd16le(res + off);

        if (kind == 0xffffu) {
            break;
        }
        if ((uint64_t)off + 0x1cu > (uint64_t)res_size) {
            return 0;
        }
        raw_items[count].kind = kind;
        raw_items[count].flags = rd16le(res + off + 2);
        raw_items[count].x = (int16_t)rd16le(res + off + 4);
        raw_items[count].y = (int16_t)rd16le(res + off + 6);
        raw_items[count].result = rd16le(res + off + 8);
        raw_items[count].art = rd32le(res + off + 0x0a);
        raw_items[count].pressed = rd32le(res + off + 0x0e);
        raw_items[count].text = rd32le(res + off + 0x12);
        raw_items[count].code = rd16le(res + off + 0x16);
        raw_items[count].unused = rd16le(res + off + 0x18);
        raw_items[count].hotkey = rd16le(res + off + 0x1a);
        count++;
        off += 0x1cu;
    }
    if (count != 5 || off != 0x16cu) {
        return 0;
    }
    for (i = 0; i < 5; i++) {
        if (raw_items[i].code != (uint16_t)i) {
            return 0;
        }
    }
    title_off = rd32le(res + 0xda);
    if ((uint64_t)title_off + sizeof(orig_title) > (uint64_t)res_size ||
        memcmp(res + title_off, orig_title, sizeof(orig_title)) != 0) {
        return 0;
    }
    cap_off = raw_items[0].text;
    if (cap_off >= res_size) {
        return 0;
    }
    cap_len = 0;
    while (cap_off + cap_len < res_size && res[cap_off + cap_len] != '\0') {
        cap_len++;
    }
    if (cap_off + cap_len >= res_size || cap_len + 1u < sizeof(new_caption)) {
        return 0;
    }

    buf = (unsigned char *)malloc(res_size);
    if (!buf) {
        return 0;
    }
    memcpy(buf, res, res_size);
    memset(buf + title_off, 0, sizeof(orig_title));
    memcpy(buf + title_off, new_title, sizeof(new_title));
    memset(buf + cap_off, 0, cap_len + 1u);
    memcpy(buf + cap_off, new_caption, sizeof(new_caption));

    raw_items[0].code = 5;
    raw_items[0].hotkey = 0x47u; /* 'G' */

    off = items_start;
    for (i = 0; i < 5; i++) {
        wr16le(buf + off, raw_items[i].kind);
        wr16le(buf + off + 2, raw_items[i].flags);
        wr16le(buf + off + 4, (uint16_t)raw_items[i].x);
        wr16le(buf + off + 6, (uint16_t)raw_items[i].y);
        wr16le(buf + off + 8, raw_items[i].result);
        wr32le(buf + off + 0x0a, raw_items[i].art);
        wr32le(buf + off + 0x0e, raw_items[i].pressed);
        wr32le(buf + off + 0x12, raw_items[i].text);
        wr16le(buf + off + 0x16, raw_items[i].code);
        wr16le(buf + off + 0x18, raw_items[i].unused);
        wr16le(buf + off + 0x1a, raw_items[i].hotkey);
        off += 0x1cu;
    }
    wr16le(buf + off, 0xffffu);

    *out_res = buf;
    *out_size = res_size;
    return 1;
}

static unsigned char *build_lobby_res(size_t *out_size)
{
    static const char s_title[] = "Co-op Lobby";
    static const char s_lan[] = "@1L@2AN";
    static const char s_online[] = "@1O@2NLINE";
    static const char s_cancel[] = "@1C@2ANCEL";
    static const char s_name_cap[] = "@1N@2AME>>";
    unsigned char *d = (unsigned char *)calloc(1u, 0x144u);
    uint32_t cursor = 0x44u;
    uint32_t off_title, off_lan, off_online, off_cancel, off_name_cap,
        off_name_buf;
    uint32_t off;
    int i;
    RawDialogItem items[5];

    if (!d) {
        return NULL;
    }
    wr32le(d + 0x12, 0x2au);
    wr32le(d + 0x16, 0x44u);
    wr32le(d + 0x1a, 0x99u);
    wr32le(d + 0x1e, 0x9eu);
    wr32le(d + 0x22, 0x8au);
    wr32le(d + 0x26, 0xb6u);

    wr16le(d + 0x2a, 0xf5u);
    wr16le(d + 0x32, 0xf3u);
    wr16le(d + 0x3a, 0xf4u);
    wr16le(d + 0x42, 0xffffu);

    off_title = cursor;
    memcpy(d + cursor, s_title, sizeof(s_title));
    cursor += (uint32_t)sizeof(s_title);
    off_lan = cursor;
    memcpy(d + cursor, s_lan, sizeof(s_lan));
    cursor += (uint32_t)sizeof(s_lan);
    off_online = cursor;
    memcpy(d + cursor, s_online, sizeof(s_online));
    cursor += (uint32_t)sizeof(s_online);
    off_cancel = cursor;
    memcpy(d + cursor, s_cancel, sizeof(s_cancel));
    cursor += (uint32_t)sizeof(s_cancel);
    off_name_cap = cursor;
    memcpy(d + cursor, s_name_cap, sizeof(s_name_cap));
    cursor += (uint32_t)sizeof(s_name_cap);
    off_name_buf = cursor;
    memset(d + cursor, ' ', 16u);
    d[cursor + 16u] = '\0';
    cursor += 17u;
    (void)cursor;

    wr16le(d + 0x8a, 0u);
    wr16le(d + 0x8c, 160u);
    wr16le(d + 0x8e, 5u);
    wr32le(d + 0x90, off_title);
    wr16le(d + 0x94, 0xffffu);
    wr32le(d + 0x96, 0xffffffffu);
    wr32le(d + 0x9a, 0xffffffffu);
    wr32le(d + 0x9e, 0x2au);
    wr32le(d + 0xa2, 0x00030000u);
    wr32le(d + 0xa6, 0xffffffffu);
    wr32le(d + 0xaa, 0xffffffffu);
    wr32le(d + 0xae, 0xffffffffu);
    wr32le(d + 0xb2, 0xffffffffu);

    memset(items, 0, sizeof(items));
    items[0].kind = 7;
    items[0].x = 25;
    items[0].y = 25;
    items[0].art = 0x32u;
    items[0].pressed = 0x3au;
    items[0].text = off_name_cap;
    items[0].hotkey = 0x4eu;

    items[1].kind = 8;
    items[1].x = 95;
    items[1].y = 28;
    items[1].text = off_name_buf;
    items[1].code = 16;

    items[2].kind = 6;
    items[2].x = 25;
    items[2].y = 60;
    items[2].art = 0x32u;
    items[2].pressed = 0x3au;
    items[2].text = off_lan;
    items[2].code = 0;
    items[2].hotkey = 0x4cu;

    items[3].kind = 6;
    items[3].x = 25;
    items[3].y = 90;
    items[3].art = 0x32u;
    items[3].pressed = 0x3au;
    items[3].text = off_online;
    items[3].code = 1;
    items[3].hotkey = 0x4fu;

    items[4].kind = 0;
    items[4].x = 25;
    items[4].y = 110;
    items[4].art = 0x32u;
    items[4].pressed = 0x3au;
    items[4].text = off_cancel;
    items[4].code = 3;
    items[4].hotkey = 0x43u;

    off = 0xb6u;
    for (i = 0; i < 5; i++) {
        wr16le(d + off, items[i].kind);
        wr16le(d + off + 2, items[i].flags);
        wr16le(d + off + 4, (uint16_t)items[i].x);
        wr16le(d + off + 6, (uint16_t)items[i].y);
        wr16le(d + off + 8, items[i].result);
        wr32le(d + off + 0x0a, items[i].art);
        wr32le(d + off + 0x0e, items[i].pressed);
        wr32le(d + off + 0x12, items[i].text);
        wr16le(d + off + 0x16, items[i].code);
        wr16le(d + off + 0x18, items[i].unused);
        wr16le(d + off + 0x1a, items[i].hotkey);
        off += 0x1cu;
    }
    wr16le(d + off, 0xffffu);
    *out_size = 0x144u;
    return d;
}

typedef struct {
    uint32_t orig_off;
    uint32_t orig_idx;
} ArchiveSpan;

static int cmp_archive_span(const void *a, const void *b)
{
    const ArchiveSpan *sa = (const ArchiveSpan *)a;
    const ArchiveSpan *sb = (const ArchiveSpan *)b;

    if (sa->orig_off < sb->orig_off) {
        return -1;
    }
    if (sa->orig_off > sb->orig_off) {
        return 1;
    }
    return 0;
}

int war_byoa_patch_data_war_bytes(const unsigned char *raw, size_t raw_size,
                                  unsigned char **out_buf, size_t *out_size,
                                  int *out_already_patched)
{
    uint32_t version;
    uint32_t count;
    uint32_t out_count;
    WarDialog dlg;
    WarDialog gtdlg;
    int menu_patched = 0;
    int gt_patched = 0;
    int add_lobby = 0;
    unsigned char *menu_res = NULL;
    size_t menu_size = 0;
    unsigned char *new_menu = NULL;
    size_t new_menu_size = 0;
    unsigned char *lzss_menu = NULL;
    size_t lzss_menu_size = 0;
    unsigned char *gt_res = NULL;
    size_t gt_size = 0;
    unsigned char *new_gt = NULL;
    size_t new_gt_size = 0;
    unsigned char *lzss_gt = NULL;
    size_t lzss_gt_size = 0;
    unsigned char *lobby_res = NULL;
    size_t lobby_size = 0;
    unsigned char *lzss_lobby = NULL;
    size_t lzss_lobby_size = 0;
    ArchiveSpan *spans = NULL;
    uint32_t *entry_end = NULL;
    size_t present_count = 0;
    size_t total_out_size;
    unsigned char *out = NULL;
    size_t cursor;
    uint32_t i;

    if (!raw || raw_size < 16u || !out_buf || !out_size) {
        return 0;
    }
    *out_buf = NULL;
    *out_size = 0;
    if (out_already_patched) {
        *out_already_patched = 0;
    }

    version = rd32le(raw);
    count = rd32le(raw + 4);
    if (version != 0x18u || count < 583u ||
        (uint64_t)count * 4u > (uint64_t)raw_size - 8u) {
        return 0;
    }

    if (!war_dialog_load(raw, raw_size, 0x105u, &dlg)) {
        return 0;
    }
    menu_patched =
        (dlg.count == 5 && dlg.items[0].code == 0 && dlg.items[1].code == 4);
    war_dialog_free(&dlg);

    if (war_dialog_load(raw, raw_size, 0x17cu, &gtdlg)) {
        gt_patched = (gtdlg.count == 5 && gtdlg.items[0].code == 5 &&
                      gtdlg.items[0].hotkey == 'G');
        war_dialog_free(&gtdlg);
    }

    if (menu_patched && gt_patched && count >= 584u) {
        out = (unsigned char *)malloc(raw_size);
        if (!out) {
            return 0;
        }
        memcpy(out, raw, raw_size);
        *out_buf = out;
        *out_size = raw_size;
        if (out_already_patched) {
            *out_already_patched = 1;
        }
        return 1;
    }

    if (!menu_patched) {
        menu_res = war_load_resource(raw, raw_size, 0x105u, &menu_size);
        if (!menu_res ||
            !build_patched_main_menu_res(menu_res, menu_size, &new_menu,
                                         &new_menu_size)) {
            free(menu_res);
            return 0;
        }
        free(menu_res);
        lzss_menu =
            war_byoa_lzss_encode(new_menu, new_menu_size, &lzss_menu_size);
        if (!lzss_menu) {
            free(new_menu);
            return 0;
        }
    }

    if (!gt_patched) {
        gt_res = war_load_resource(raw, raw_size, 0x17cu, &gt_size);
        if (gt_res && build_patched_game_type_res(gt_res, gt_size, &new_gt,
                                                  &new_gt_size)) {
            lzss_gt = war_byoa_lzss_encode(new_gt, new_gt_size, &lzss_gt_size);
        }
        free(gt_res);
    }

    if (count == 583u) {
        lobby_res = build_lobby_res(&lobby_size);
        if (lobby_res) {
            lzss_lobby =
                war_byoa_lzss_encode(lobby_res, lobby_size, &lzss_lobby_size);
            if (lzss_lobby) {
                add_lobby = 1;
            }
        }
    }

    out_count = add_lobby ? (count + 1u) : count;

    spans = (ArchiveSpan *)calloc(count, sizeof(ArchiveSpan));
    entry_end = (uint32_t *)calloc(count, sizeof(uint32_t));
    if (!spans || !entry_end) {
        free(spans);
        free(entry_end);
        free(lzss_menu);
        free(new_menu);
        free(lzss_gt);
        free(new_gt);
        free(lzss_lobby);
        free(lobby_res);
        return 0;
    }
    for (i = 0; i < count; i++) {
        uint32_t off = rd32le(raw + 8u + (size_t)i * 4u);

        if (off != 0xFFFFFFFFu) {
            if ((uint64_t)off + 4u > (uint64_t)raw_size) {
                free(spans);
                free(entry_end);
                free(lzss_menu);
                free(new_menu);
                free(lzss_gt);
                free(new_gt);
                free(lzss_lobby);
                free(lobby_res);
                return 0;
            }
            spans[present_count].orig_off = off;
            spans[present_count].orig_idx = i;
            present_count++;
        }
    }
    qsort(spans, present_count, sizeof(ArchiveSpan), cmp_archive_span);
    for (i = 0; i < (uint32_t)present_count; i++) {
        uint32_t nxt = (i + 1u < (uint32_t)present_count)
                           ? spans[i + 1u].orig_off
                           : (uint32_t)raw_size;

        entry_end[spans[i].orig_idx] = nxt;
    }

    total_out_size = 8u + (size_t)out_count * 4u;
    for (i = 0; i < count; i++) {
        uint32_t off = rd32le(raw + 8u + (size_t)i * 4u);

        if (off == 0xFFFFFFFFu) {
            continue;
        }
        if (i == 0x103u && lzss_menu) {
            total_out_size += 4u + lzss_menu_size;
        } else if (i == 0x17au && lzss_gt) {
            total_out_size += 4u + lzss_gt_size;
        } else {
            if (entry_end[i] < off + 4u || entry_end[i] > raw_size) {
                free(spans);
                free(entry_end);
                free(lzss_menu);
                free(new_menu);
                free(lzss_gt);
                free(new_gt);
                free(lzss_lobby);
                free(lobby_res);
                return 0;
            }
            total_out_size += (size_t)(entry_end[i] - off);
        }
    }
    if (add_lobby) {
        total_out_size += 4u + lzss_lobby_size;
    }

    out = (unsigned char *)malloc(total_out_size);
    if (!out) {
        free(spans);
        free(entry_end);
        free(lzss_menu);
        free(new_menu);
        free(lzss_gt);
        free(new_gt);
        free(lzss_lobby);
        free(lobby_res);
        return 0;
    }
    wr32le(out, version);
    wr32le(out + 4, out_count);
    cursor = 8u + (size_t)out_count * 4u;

    for (i = 0; i < count; i++) {
        uint32_t off = rd32le(raw + 8u + (size_t)i * 4u);

        if (off == 0xFFFFFFFFu) {
            wr32le(out + 8u + (size_t)i * 4u, 0xFFFFFFFFu);
            continue;
        }
        wr32le(out + 8u + (size_t)i * 4u, (uint32_t)cursor);
        if (i == 0x103u && lzss_menu) {
            uint32_t hdr =
                ((uint32_t)new_menu_size & 0x1FFFFFFFu) | (1u << 29);

            wr32le(out + cursor, hdr);
            memcpy(out + cursor + 4u, lzss_menu, lzss_menu_size);
            cursor += 4u + lzss_menu_size;
        } else if (i == 0x17au && lzss_gt) {
            uint32_t hdr =
                ((uint32_t)new_gt_size & 0x1FFFFFFFu) | (1u << 29);

            wr32le(out + cursor, hdr);
            memcpy(out + cursor + 4u, lzss_gt, lzss_gt_size);
            cursor += 4u + lzss_gt_size;
        } else {
            size_t span_sz = (size_t)(entry_end[i] - off);

            memcpy(out + cursor, raw + off, span_sz);
            cursor += span_sz;
        }
    }
    if (add_lobby) {
        uint32_t hdr = ((uint32_t)lobby_size & 0x1FFFFFFFu) | (1u << 29);

        wr32le(out + 8u + (size_t)count * 4u, (uint32_t)cursor);
        wr32le(out + cursor, hdr);
        memcpy(out + cursor + 4u, lzss_lobby, lzss_lobby_size);
        cursor += 4u + lzss_lobby_size;
    }

    free(spans);
    free(entry_end);
    free(lzss_menu);
    free(new_menu);
    free(lzss_gt);
    free(new_gt);
    free(lzss_lobby);
    free(lobby_res);

    /* Self-verify rebuilt DATA.WAR via war_dialog_load */
    if (!war_dialog_load(out, total_out_size, 0x105u, &dlg)) {
        free(out);
        return 0;
    }
    if (dlg.count != 5 || dlg.items[0].code != 0 ||
        dlg.items[0].hotkey != 'S' || dlg.items[1].code != 4 ||
        dlg.items[1].hotkey != 'M') {
        war_dialog_free(&dlg);
        free(out);
        return 0;
    }
    war_dialog_free(&dlg);

    *out_buf = out;
    *out_size = total_out_size;
    return 1;
}

/* --- File Operations & Install --- */

static int write_bytes_atomic(const char *dst_path, const unsigned char *buf,
                              size_t size)
{
    char tmp_path[WAR_BYOA_MAX_PATH + 8];
    FILE *fp;

    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", dst_path);
    fp = fopen(tmp_path, "wb");
    if (!fp) {
        return 0;
    }
    if (size > 0 && fwrite(buf, 1, size, fp) != size) {
        fclose(fp);
        remove(tmp_path);
        return 0;
    }
    if (fclose(fp) != 0) {
        remove(tmp_path);
        return 0;
    }
#ifdef _WIN32
    remove(dst_path);
#endif
    if (rename(tmp_path, dst_path) != 0) {
        remove(tmp_path);
        return 0;
    }
    return 1;
}

static int copy_file_atomic(const char *src_path, const char *dst_path,
                            size_t *out_bytes)
{
    char tmp_path[WAR_BYOA_MAX_PATH + 8];
    FILE *in;
    FILE *out;
    unsigned char buf[65536];
    size_t n;
    size_t total = 0;

    in = fopen(src_path, "rb");
    if (!in) {
        return 0;
    }
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", dst_path);
    out = fopen(tmp_path, "wb");
    if (!out) {
        fclose(in);
        return 0;
    }
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            remove(tmp_path);
            return 0;
        }
        total += n;
    }
    if (ferror(in)) {
        fclose(in);
        fclose(out);
        remove(tmp_path);
        return 0;
    }
    fclose(in);
    if (fclose(out) != 0) {
        remove(tmp_path);
        return 0;
    }
#ifdef _WIN32
    remove(dst_path);
#endif
    if (rename(tmp_path, dst_path) != 0) {
        remove(tmp_path);
        return 0;
    }
    if (out_bytes) {
        *out_bytes = total;
    }
    return 1;
}

static int check_dir_writable(const char *dir_path)
{
    char test_path[WAR_BYOA_MAX_PATH + 32];
    FILE *fp;

    if (!dir_exists(dir_path)) {
        /* Try parent writability check if dir doesn't exist yet */
        char parent[WAR_BYOA_MAX_PATH];
        size_t len;

        str_copy_trim(parent, sizeof(parent), dir_path);
        len = strlen(parent);
        while (len > 0 && parent[len - 1] != '\\' && parent[len - 1] != '/') {
            parent[--len] = '\0';
        }
        while (len > 1 && (parent[len - 1] == '\\' || parent[len - 1] == '/')) {
            parent[--len] = '\0';
        }
        if (parent[0] && dir_exists(parent)) {
            return check_dir_writable(parent);
        }
        return 1;
    }
    snprintf(test_path, sizeof(test_path), "%s\\.byoa-write-test.tmp",
             dir_path);
    fp = fopen(test_path, "wb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    remove(test_path);
    return 1;
}

static void write_manifest(const WarByoaInstallReport *rep,
                           const WarByoaOptions *opts)
{
    char buf[4096];
    time_t now = time(NULL);
    struct tm *tm_utc = gmtime(&now);
    char ts[64] = "unknown";

    if (tm_utc) {
        snprintf(ts, sizeof(ts), "%04u-%02u-%02uT%02u:%02u:%02uZ",
                 (unsigned)(tm_utc->tm_year + 1900) % 10000u,
                 (unsigned)(tm_utc->tm_mon + 1) % 100u,
                 (unsigned)tm_utc->tm_mday % 100u,
                 (unsigned)tm_utc->tm_hour % 100u,
                 (unsigned)tm_utc->tm_min % 100u,
                 (unsigned)tm_utc->tm_sec % 100u);
    }
    snprintf(buf, sizeof(buf),
             "{\n"
             "  \"installer_version\": \"%s\",\n"
             "  \"imported_at_utc\": \"%s\",\n"
             "  \"source_edition\": \"%s\",\n"
             "  \"war_files\": %d,\n"
             "  \"driver_files\": %d,\n"
             "  \"source_data_war_sha256\": \"%s\",\n"
             "  \"installed_data_war_sha256\": \"%s\",\n"
             "  \"multiplayer_menu_patched\": %s,\n"
             "  \"war_exe_v122h_verified\": %s\n"
             "}\n",
             WAR_BYOA_VERSION,
             ts,
             war_byoa_source_kind_name(rep->source_val.kind),
             rep->target_val.war_files_valid,
             rep->target_val.driver_files_valid,
             rep->source_val.data_war_sha256,
             rep->target_val.data_war_sha256,
             (rep->target_val.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN &&
              !opts->no_patch)
                 ? "true"
                 : "false",
             rep->source_val.war_exe_v122h ? "true" : "false");
    write_bytes_atomic(rep->manifest_path, (const unsigned char *)buf,
                       strlen(buf));
}

WarByoaResult war_byoa_install(const WarByoaOptions *opts,
                               WarByoaInstallReport *report)
{
    char out_canon[WAR_BYOA_MAX_PATH];
    char out_data_dir[WAR_BYOA_MAX_PATH];
    char out_drivers_dir[WAR_BYOA_MAX_PATH];
    char out_data_war[WAR_BYOA_MAX_PATH];
    char src_file[WAR_BYOA_MAX_PATH];
    char dst_file[WAR_BYOA_MAX_PATH];
    int i;

    if (!opts || !report || !opts->source_path || !*opts->source_path) {
        if (report) {
            memset(report, 0, sizeof(*report));
            report->code = WAR_BYOA_ERR_INVALID_ARG;
            snprintf(report->message, sizeof(report->message),
                     "Missing source path.");
        }
        return WAR_BYOA_ERR_INVALID_ARG;
    }

    memset(report, 0, sizeof(*report));
    str_copy_trim(out_canon, sizeof(out_canon),
                  (opts->output_dir && *opts->output_dir) ? opts->output_dir
                                                          : ".");
    canonicalize_path(out_canon, report->output_dir,
                      sizeof(report->output_dir));

    emit_log(opts->log_cb, opts->log_user, 0,
             "Validating source installation: %s", opts->source_path);
    if (!war_byoa_validate_source(opts->source_path, &report->source_val,
                                  opts->verbose, opts->log_cb,
                                  opts->log_user)) {
        report->code =
            report->source_val.game_dir[0] ? WAR_BYOA_ERR_VALIDATION
                                           : WAR_BYOA_ERR_NOT_FOUND;
        snprintf(report->message, sizeof(report->message), "%s",
                 report->source_val.first_issue[0]
                     ? report->source_val.first_issue
                     : "Source validation failed.");
        return report->code;
    }

    if (paths_equal_ci(report->source_val.game_dir, report->output_dir)) {
        report->code = WAR_BYOA_ERR_INVALID_ARG;
        snprintf(report->message, sizeof(report->message),
                 "Source and output directory must not be identical (%s).",
                 report->output_dir);
        return report->code;
    }

    if (!join_path(out_data_dir, sizeof(out_data_dir), report->output_dir,
                   "DATA") ||
        !join_path(out_drivers_dir, sizeof(out_drivers_dir),
                   report->output_dir, "DRIVERS") ||
        !join_path(out_data_war, sizeof(out_data_war), out_data_dir,
                   "DATA.WAR") ||
        !join_path(report->manifest_path, sizeof(report->manifest_path),
                   out_data_dir, ".byoa-manifest.json")) {
        report->code = WAR_BYOA_ERR_INVALID_ARG;
        snprintf(report->message, sizeof(report->message),
                 "Output path too long.");
        return report->code;
    }

    if (file_exists_readable(out_data_war, NULL)) {
        report->target_existed = 1;
        if (!opts->force && !opts->dry_run) {
            WarByoaValidation existing;

            if (war_byoa_validate_source(report->output_dir, &existing, 0,
                                         NULL, NULL) &&
                (opts->no_patch ||
                 existing.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN)) {
                report->target_val = existing;
                report->code = WAR_BYOA_ERR_EXISTS;
                snprintf(report->message, sizeof(report->message),
                         "Target already contains valid Warcraft assets at '%s'. Use --force to re-import.",
                         report->output_dir);
                return report->code;
            }
        }
    }

    if (opts->dry_run) {
        if (!check_dir_writable(report->output_dir)) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Output directory is not writable: %s",
                     report->output_dir);
            return report->code;
        }
        report->data_war_already_patched =
            (report->source_val.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN);
        report->data_war_patched =
            (!opts->no_patch && !report->data_war_already_patched);
        report->code = WAR_BYOA_OK;
        snprintf(report->message, sizeof(report->message),
                 "Dry run succeeded: %d DATA/*.WAR + %d DRIVERS/* validated (%s) -> ready for %s",
                 report->source_val.war_files_valid,
                 report->source_val.driver_files_valid,
                 war_byoa_source_kind_name(report->source_val.kind),
                 report->output_dir);
        return WAR_BYOA_OK;
    }

    if (!ensure_dir_recursive(out_data_dir) ||
        !ensure_dir_recursive(out_drivers_dir)) {
        report->code = WAR_BYOA_ERR_IO;
        snprintf(report->message, sizeof(report->message),
                 "Failed to create DATA/ and DRIVERS/ under '%s'.",
                 report->output_dir);
        return report->code;
    }

    /* Copy & optionally patch DATA.WAR first */
    {
        size_t raw_size = 0;
        unsigned char *raw;

        if (!join_path(src_file, sizeof(src_file), report->source_val.game_dir,
                       "DATA\\DATA.WAR")) {
            report->code = WAR_BYOA_ERR_INVALID_ARG;
            snprintf(report->message, sizeof(report->message),
                     "Source path too long.");
            return report->code;
        }
        raw = war_read_file(src_file, &raw_size);
        if (!raw) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to read source DATA\\DATA.WAR.");
            return report->code;
        }
        if (opts->no_patch) {
            if (!write_bytes_atomic(out_data_war, raw, raw_size)) {
                free(raw);
                report->code = WAR_BYOA_ERR_IO;
                snprintf(report->message, sizeof(report->message),
                         "Failed to write DATA\\DATA.WAR to target.");
                return report->code;
            }
        } else {
            unsigned char *patched = NULL;
            size_t patched_size = 0;
            int already = 0;

            if (!war_byoa_patch_data_war_bytes(raw, raw_size, &patched,
                                               &patched_size, &already)) {
                free(raw);
                report->code = WAR_BYOA_ERR_PATCH;
                snprintf(report->message, sizeof(report->message),
                         "Failed to patch DATA\\DATA.WAR main menu (0x105).");
                return report->code;
            }
            if (!write_bytes_atomic(out_data_war, patched, patched_size)) {
                free(patched);
                free(raw);
                report->code = WAR_BYOA_ERR_IO;
                snprintf(report->message, sizeof(report->message),
                         "Failed to write patched DATA\\DATA.WAR to target.");
                return report->code;
            }
            report->data_war_already_patched = already;
            report->data_war_patched = !already;
            free(patched);
        }
        free(raw);
        report->files_copied++;
        if (opts->verbose) {
            emit_log(opts->log_cb, opts->log_user, 0,
                     "  [IMPORT] DATA\\DATA.WAR (%s)",
                     report->data_war_patched
                         ? "patched 5-button Multiplayer menu"
                         : (report->data_war_already_patched
                                ? "already patched"
                                : "copied unpatched"));
        }
    }

    /* Copy remaining 39 FLIC .WAR files */
    for (i = 1; i < WAR_BYOA_WAR_FILE_COUNT; i++) {
        char rel[128];
        size_t copied = 0;

        snprintf(rel, sizeof(rel), "DATA\\%s", k_war_files[i]);
        if (!join_path(src_file, sizeof(src_file), report->source_val.game_dir,
                       rel) ||
            !join_path(dst_file, sizeof(dst_file), report->output_dir, rel) ||
            !copy_file_atomic(src_file, dst_file, &copied)) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to copy %s", rel);
            return report->code;
        }
        report->files_copied++;
        if (opts->verbose) {
            emit_log(opts->log_cb, opts->log_user, 0,
                     "  [IMPORT] %s (%u bytes)", rel, (unsigned)copied);
        }
    }

    /* Copy 19 DRIVERS\* files */
    for (i = 0; i < WAR_BYOA_DRIVER_FILE_COUNT; i++) {
        char rel[128];
        size_t copied = 0;

        snprintf(rel, sizeof(rel), "DRIVERS\\%s", k_driver_files[i]);
        if (!join_path(src_file, sizeof(src_file), report->source_val.game_dir,
                       rel) ||
            !join_path(dst_file, sizeof(dst_file), report->output_dir, rel) ||
            !copy_file_atomic(src_file, dst_file, &copied)) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to copy %s", rel);
            return report->code;
        }
        report->files_copied++;
        if (opts->verbose) {
            emit_log(opts->log_cb, opts->log_user, 0,
                     "  [IMPORT] %s (%u bytes)", rel, (unsigned)copied);
        }
    }

    if (!war_byoa_validate_source(report->output_dir, &report->target_val, 0,
                                  NULL, NULL)) {
        report->code = WAR_BYOA_ERR_VALIDATION;
        snprintf(report->message, sizeof(report->message),
                 "Post-install verification failed: %s",
                 report->target_val.first_issue);
        return report->code;
    }
    if (!opts->no_patch &&
        report->target_val.data_war_status != WAR_BYOA_DATA_PATCHED_5BTN) {
        report->code = WAR_BYOA_ERR_PATCH;
        snprintf(report->message, sizeof(report->message),
                 "Post-install verification: DATA.WAR does not expose 5-button menu.");
        return report->code;
    }

    write_manifest(report, opts);
    report->code = WAR_BYOA_OK;
    snprintf(report->message, sizeof(report->message),
             "Imported %d files (%d DATA + %d DRIVERS) from %s to '%s'.",
             report->files_copied,
             report->target_val.war_files_valid,
             report->target_val.driver_files_valid,
             war_byoa_source_kind_name(report->source_val.kind),
             report->output_dir);
    return WAR_BYOA_OK;
}
