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

const char *war_byoa_install_mode_name(WarByoaInstallMode mode)
{
    switch (mode) {
    case WAR_BYOA_MODE_INTEGRATE:
        return "integrate";
    case WAR_BYOA_MODE_STANDALONE:
        return "standalone";
    default:
        return "auto";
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

static void parent_dir(const char *path, char *out, size_t cap)
{
    size_t len;

    str_copy_trim(out, cap, path);
    len = strlen(out);
    while (len > 0 && out[len - 1] != '\\' && out[len - 1] != '/') {
        out[--len] = '\0';
    }
    while (len > 1 && (out[len - 1] == '\\' || out[len - 1] == '/')) {
#ifdef _WIN32
        if (len == 3 && out[1] == ':') {
            break;
        }
#endif
        out[--len] = '\0';
    }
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

static int str_ends_with_ci(const char *s, const char *suffix)
{
    size_t slen;
    size_t suflen;

    if (!s || !suffix) {
        return 0;
    }
    slen = strlen(s);
    suflen = strlen(suffix);
    if (suflen > slen) {
        return 0;
    }
    return paths_equal_ci(s + (slen - suflen), suffix);
}

static int str_starts_with_ci(const char *s, const char *prefix)
{
    size_t i;

    if (!s || !prefix) {
        return 0;
    }
    for (i = 0; prefix[i]; i++) {
        unsigned char ca = (unsigned char)tolower((unsigned char)s[i]);
        unsigned char cb = (unsigned char)tolower((unsigned char)prefix[i]);

        if (ca == '/') {
            ca = '\\';
        }
        if (cb == '/') {
            cb = '\\';
        }
        if (ca == '\0' || ca != cb) {
            return 0;
        }
    }
    return 1;
}

static void compute_relative_path(const char *from_dir, const char *to_dir,
                                  char *out, size_t cap)
{
    char a[WAR_BYOA_MAX_PATH];
    char b[WAR_BYOA_MAX_PATH];
    const char *asegs[64];
    const char *bsegs[64];
    int ac = 0;
    int bc = 0;
    int common = 0;
    char *p;
    size_t pos = 0;
    int i;

    canonicalize_path(from_dir, a, sizeof(a));
    canonicalize_path(to_dir, b, sizeof(b));

    if (paths_equal_ci(a, b)) {
        snprintf(out, cap, ".");
        return;
    }
#ifdef _WIN32
    if (a[0] && a[1] == ':' && b[0] && b[1] == ':' &&
        tolower((unsigned char)a[0]) != tolower((unsigned char)b[0])) {
        snprintf(out, cap, "%s", b);
        return;
    }
#endif
    p = a;
    while (*p && ac < 64) {
        while (*p == '\\' || *p == '/') {
            p++;
        }
        if (!*p) {
            break;
        }
        asegs[ac++] = p;
        while (*p && *p != '\\' && *p != '/') {
            p++;
        }
        if (*p) {
            *p++ = '\0';
        }
    }
    p = b;
    while (*p && bc < 64) {
        while (*p == '\\' || *p == '/') {
            p++;
        }
        if (!*p) {
            break;
        }
        bsegs[bc++] = p;
        while (*p && *p != '\\' && *p != '/') {
            p++;
        }
        if (*p) {
            *p++ = '\0';
        }
    }

    while (common < ac && common < bc &&
           paths_equal_ci(asegs[common], bsegs[common])) {
        common++;
    }
    if (common == 0) {
        canonicalize_path(to_dir, out, cap);
        return;
    }

    out[0] = '\0';
    for (i = common; i < ac; i++) {
        if (pos > 0 && pos + 1 < cap) {
            out[pos++] = '\\';
        }
        if (pos + 2 < cap) {
            out[pos++] = '.';
            out[pos++] = '.';
        }
    }
    for (i = common; i < bc; i++) {
        size_t slen = strlen(bsegs[i]);

        if (pos > 0 && pos + 1 < cap) {
            out[pos++] = '\\';
        }
        if (pos + slen < cap) {
            memcpy(out + pos, bsegs[i], slen);
            pos += slen;
        }
    }
    out[pos] = '\0';
    if (!out[0]) {
        snprintf(out, cap, ".");
    }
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

static int find_bnet_root_from_game_dir(const char *game_dir, char *out_root,
                                        size_t cap)
{
    char p1[WAR_BYOA_MAX_PATH];
    char p2[WAR_BYOA_MAX_PATH];
    char probe[WAR_BYOA_MAX_PATH];

    parent_dir(game_dir, p1, sizeof(p1));
    if (!p1[0]) {
        return 0;
    }
    parent_dir(p1, p2, sizeof(p2));
    if (!p2[0]) {
        return 0;
    }
    if ((join_path(probe, sizeof(probe), p2, "Warcraft.bat") &&
         file_exists_readable(probe, NULL)) ||
        (join_path(probe, sizeof(probe), p2, "Data\\war1\\.residency") &&
         file_exists_readable(probe, NULL)) ||
        (join_path(probe, sizeof(probe), p2, "Launcher.db") &&
         file_exists_readable(probe, NULL))) {
        if (out_root && cap > 0) {
            snprintf(out_root, cap, "%s", p2);
        }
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
    char bnet_root[WAR_BYOA_MAX_PATH];

    if (!path || !*path || !out) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    str_copy_trim(cleaned, sizeof(cleaned), path);

    /* Allow pointing directly at WAR.EXE or DATA.WAR */
    if (!dir_exists(cleaned) && file_exists_readable(cleaned, NULL)) {
        if (str_ends_with_ci(cleaned, "\\DATA.WAR") ||
            str_ends_with_ci(cleaned, "/DATA.WAR") ||
            str_ends_with_ci(cleaned, "\\WAR.EXE") ||
            str_ends_with_ci(cleaned, "/WAR.EXE")) {
            char pdir[WAR_BYOA_MAX_PATH];

            parent_dir(cleaned, pdir, sizeof(pdir));
            return war_byoa_probe_path(pdir, out);
        }
        return 0;
    }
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
            snprintf(out->root_path, sizeof(out->root_path), "%s", canon_root);
            snprintf(out->label, sizeof(out->label), "GOG.com Edition");
        } else if (find_bnet_root_from_game_dir(canon_root, bnet_root,
                                                sizeof(bnet_root))) {
            out->kind = WAR_BYOA_SOURCE_BATTLENET;
            snprintf(out->root_path, sizeof(out->root_path), "%s", bnet_root);
            snprintf(out->label, sizeof(out->label), "Battle.net Edition");
        } else {
            out->kind = WAR_BYOA_SOURCE_MANUAL;
            snprintf(out->root_path, sizeof(out->root_path), "%s", canon_root);
            snprintf(out->label, sizeof(out->label), "DOS CD / Manual Folder");
        }
        snprintf(out->game_dir, sizeof(out->game_dir), "%s", canon_root);
        return 1;
    }

    /* Case 3: Wrapped WARCRAFT subdir (<root>\WARCRAFT\DATA\DATA.WAR) */
    if (join_path(candidate, sizeof(candidate), canon_root, "WARCRAFT") &&
        join_path(probe, sizeof(probe), candidate, "DATA\\DATA.WAR") &&
        file_exists_readable(probe, NULL)) {
        if (find_bnet_root_from_game_dir(candidate, bnet_root,
                                        sizeof(bnet_root))) {
            out->kind = WAR_BYOA_SOURCE_BATTLENET;
            snprintf(out->root_path, sizeof(out->root_path), "%s", bnet_root);
        } else {
            out->kind = WAR_BYOA_SOURCE_MANUAL;
            snprintf(out->root_path, sizeof(out->root_path), "%s", canon_root);
        }
        snprintf(out->game_dir, sizeof(out->game_dir), "%s", candidate);
        snprintf(out->label, sizeof(out->label), "%s (WARCRAFT)",
                 war_byoa_source_kind_name(out->kind));
        return 1;
    }

    /* Case 4: User pointed directly to the DATA folder (<root>\DATA.WAR) */
    if (join_path(probe, sizeof(probe), canon_root, "DATA.WAR") &&
        file_exists_readable(probe, NULL)) {
        char parent[WAR_BYOA_MAX_PATH];

        parent_dir(canon_root, parent, sizeof(parent));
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
        "..\\Warcraft Orcs & Humans",
        "..\\..\\Warcraft Orcs & Humans",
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
            {"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft Orcs & Humans",
             "InstallLocation"},
            {"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft: Orcs & Humans",
             "InstallLocation"},
            {"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft",
             "InstallLocation"},
            {"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Warcraft Orcs & Humans",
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
        add_discovered(out, &count, max_out, "C:\\Games\\Warcraft");
        add_discovered(out, &count, max_out,
                       "C:\\Battle.net\\Warcraft Orcs & Humans");
        add_discovered(out, &count, max_out,
                       "D:\\Battle.net\\Warcraft Orcs & Humans");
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
                char exe_dir[WAR_BYOA_MAX_PATH];

                parent_dir(exe_path, exe_dir, sizeof(exe_dir));
                for (i = 0; i < sizeof(rel_fallbacks) / sizeof(rel_fallbacks[0]);
                     i++) {
                    if (join_path(buf, sizeof(buf), exe_dir,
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

static int read_byoa_assets_cfg(const char *port_dir, char *out_asset_dir,
                                size_t cap)
{
    char cfg_path[WAR_BYOA_MAX_PATH];
    char line[WAR_BYOA_MAX_PATH];
    FILE *fp;

    if (!port_dir || !*port_dir || !out_asset_dir || cap == 0) {
        return 0;
    }
    out_asset_dir[0] = '\0';
    if (!join_path(cfg_path, sizeof(cfg_path), port_dir,
                   WAR_BYOA_ASSETS_CFG_NAME)) {
        return 0;
    }
    fp = fopen(cfg_path, "r");
    if (!fp) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' ||
                           line[len - 1] == ' ' || line[len - 1] == '\t')) {
            line[--len] = '\0';
        }
        if (strncmp(line, "asset_dir=", 10) == 0 && line[10] != '\0') {
            const char *val = line + 10;
            int is_abs = ((val[0] == '\\' || val[0] == '/') ||
                          (val[0] && val[1] == ':'));
            char combined[WAR_BYOA_MAX_PATH];

            fclose(fp);
            if (is_abs) {
                canonicalize_path(val, out_asset_dir, cap);
            } else if (join_path(combined, sizeof(combined), port_dir, val)) {
                canonicalize_path(combined, out_asset_dir, cap);
            } else {
                return 0;
            }
            return dir_exists(out_asset_dir);
        }
    }
    fclose(fp);
    return 0;
}

static int validate_dirs_internal(const char *data_war_root,
                                  const char *extra_assets_root,
                                  WarByoaSourceKind kind,
                                  WarByoaValidation *out, int verbose,
                                  WarByoaLogFn log_cb, void *log_user)
{
    char file_path[WAR_BYOA_MAX_PATH];
    char rel[128];
    int i;

    memset(out, 0, sizeof(*out));
    out->kind = kind;
    out->war_files_total = WAR_BYOA_WAR_FILE_COUNT;
    out->driver_files_total = WAR_BYOA_DRIVER_FILE_COUNT;
    snprintf(out->game_dir, sizeof(out->game_dir), "%s", data_war_root);

    /* Optional WAR.EXE check (may live in extra_assets_root in integrate mode) */
    {
        const char *exe_base = extra_assets_root ? extra_assets_root : data_war_root;

        if (join_path(file_path, sizeof(file_path), exe_base, "WAR.EXE") &&
            war_byoa_sha256_file(file_path, out->war_exe_sha256,
                                 &out->war_exe_size)) {
            out->war_exe_present = 1;
            out->war_exe_v122h =
                (out->war_exe_size == WAR_BYOA_ORIG_WAR_EXE_SIZE &&
                 strcmp(out->war_exe_sha256, WAR_BYOA_ORIG_WAR_EXE_SHA256) ==
                     0);
            if (verbose) {
                emit_log(log_cb, log_user, 0, "  [OK] WAR.EXE (%u bytes, %s)",
                         (unsigned)out->war_exe_size,
                         out->war_exe_v122h ? "DOS CD v1.22h verified"
                                            : "custom/other version");
            }
        } else if (verbose) {
            emit_log(log_cb, log_user, 1,
                     "  [INFO] WAR.EXE not found (optional if importing DATA + DRIVERS)");
        }
    }

    /* Check DATA.WAR + 39 FLIC .WAR files */
    for (i = 0; i < WAR_BYOA_WAR_FILE_COUNT; i++) {
        const char *name = k_war_files[i];
        size_t fsz = 0;
        int exists = 0;

        snprintf(rel, sizeof(rel), "DATA\\%s", name);
        if (join_path(file_path, sizeof(file_path), data_war_root, rel) &&
            file_exists_readable(file_path, &fsz)) {
            exists = 1;
        } else if (i > 0 && extra_assets_root &&
                   join_path(file_path, sizeof(file_path), extra_assets_root,
                             rel) &&
                   file_exists_readable(file_path, &fsz)) {
            exists = 1;
        }

        if (!exists) {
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
        int exists = 0;

        snprintf(rel, sizeof(rel), "DRIVERS\\%s", name);
        if (join_path(file_path, sizeof(file_path), data_war_root, rel) &&
            file_exists_readable(file_path, &fsz)) {
            exists = 1;
        } else if (extra_assets_root &&
                   join_path(file_path, sizeof(file_path), extra_assets_root,
                             rel) &&
                   file_exists_readable(file_path, &fsz)) {
            exists = 1;
        }

        if (!exists) {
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
                emit_log(log_cb, log_user, 0, "  [OK] %s (%u bytes)", rel,
                         (unsigned)fsz);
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

int war_byoa_validate_source(const char *path, WarByoaValidation *out,
                             int verbose, WarByoaLogFn log_cb, void *log_user)
{
    WarByoaDetectedSource det;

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
    return validate_dirs_internal(det.game_dir, NULL, det.kind, out, verbose,
                                  log_cb, log_user);
}

int war_byoa_validate_target(const char *path, WarByoaValidation *out,
                             int verbose, WarByoaLogFn log_cb, void *log_user)
{
    char canon[WAR_BYOA_MAX_PATH];
    char port_sub[WAR_BYOA_MAX_PATH];
    char asset_dir[WAR_BYOA_MAX_PATH];
    char probe[WAR_BYOA_MAX_PATH];

    if (!path || !*path || !out) {
        return 0;
    }
    canonicalize_path(path, canon, sizeof(canon));

    /* Check <path>\Warcraft Forever with byoa-assets.cfg first */
    if (join_path(port_sub, sizeof(port_sub), canon, WAR_BYOA_PORT_SUBDIR) &&
        join_path(probe, sizeof(probe), port_sub, "DATA\\DATA.WAR") &&
        file_exists_readable(probe, NULL) &&
        read_byoa_assets_cfg(port_sub, asset_dir, sizeof(asset_dir))) {
        WarByoaDetectedSource src_det;
        WarByoaSourceKind kind =
            war_byoa_probe_path(asset_dir, &src_det) ? src_det.kind
                                                     : WAR_BYOA_SOURCE_MANUAL;

        return validate_dirs_internal(port_sub, asset_dir, kind, out, verbose,
                                      log_cb, log_user);
    }

    /* Check if <path> itself is a port_dir with byoa-assets.cfg */
    if (join_path(probe, sizeof(probe), canon, "DATA\\DATA.WAR") &&
        file_exists_readable(probe, NULL) &&
        read_byoa_assets_cfg(canon, asset_dir, sizeof(asset_dir))) {
        WarByoaDetectedSource src_det;
        WarByoaSourceKind kind =
            war_byoa_probe_path(asset_dir, &src_det) ? src_det.kind
                                                     : WAR_BYOA_SOURCE_MANUAL;

        return validate_dirs_internal(canon, asset_dir, kind, out, verbose,
                                      log_cb, log_user);
    }

    return war_byoa_validate_source(canon, out, verbose, log_cb, log_user);
}

/* --- Fast Hash-Chain LZSS Encoder / Decoder & DATA.WAR Patcher --- */

unsigned char *war_byoa_lzss_encode(const unsigned char *data, size_t size,
                                     size_t *out_size)
{
    unsigned char ring[0x1000];
    int head[4096];
    int prev[4096];
    size_t slot_pos[4096];
    uint8_t slot_live[4096];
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
    cap = size + (size / 8u) + 64u;
    out = (unsigned char *)malloc(cap);
    if (!out) {
        return NULL;
    }
    memset(ring, 0, sizeof(ring));
    memset(slot_live, 0, sizeof(slot_live));
    for (i = 0; i < 4096u; i++) {
        head[i] = -1;
        prev[i] = -1;
        slot_pos[i] = 0;
    }
    i = 0;

    while (i < size) {
        size_t flag_pos = len++;
        unsigned char flags = 0;
        int bit;

        if (flag_pos >= cap) {
            free(out);
            return NULL;
        }
        out[flag_pos] = 0;
        for (bit = 0; bit < 8 && i < size; bit++) {
            size_t best_len = 0;
            size_t best_off = 0;
            size_t maxlen = size - i;

            if (maxlen > 18u) {
                maxlen = 18u;
            }
            if (maxlen >= 3u) {
                uint32_t h = (((uint32_t)data[i] << 8) ^
                              ((uint32_t)data[i + 1] << 4) ^
                              (uint32_t)data[i + 2]) &
                             0xFFFu;
                int cand = head[h];
                int steps = 0;

                while (cand >= 0 && steps < 48) {
                    size_t off = (size_t)cand;

                    steps++;
                    if (!slot_live[off] || slot_pos[off] + 0x1000u <= i ||
                        off == r) {
                        break;
                    }
                    if (ring[off] == data[i] &&
                        ring[(off + 1u) & 0xFFFu] == data[i + 1] &&
                        ring[(off + 2u) & 0xFFFu] == data[i + 2]) {
                        size_t ln = 0;
                        size_t oo = off;

                        while (ln < maxlen) {
                            size_t ahead = (oo - r) & 0xFFFu;
                            unsigned char c =
                                (ahead < ln) ? data[i + ahead] : ring[oo];

                            if (c != data[i + ln]) {
                                break;
                            }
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
                    cand = prev[off];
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
                for (k = 0; k < best_len; k++) {
                    if (i + 2u < size) {
                        uint32_t h = (((uint32_t)data[i] << 8) ^
                                      ((uint32_t)data[i + 1] << 4) ^
                                      (uint32_t)data[i + 2]) &
                                     0xFFFu;

                        prev[r] = head[h];
                        head[h] = (int)r;
                    } else {
                        prev[r] = -1;
                    }
                    ring[r] = data[i];
                    slot_pos[r] = i;
                    slot_live[r] = 1;
                    r = (r + 1u) & 0xFFFu;
                    i++;
                }
            } else {
                if (len + 1u > cap) {
                    free(out);
                    return NULL;
                }
                flags |= (unsigned char)(1u << bit);
                out[len++] = data[i];
                if (i + 2u < size) {
                    uint32_t h = (((uint32_t)data[i] << 8) ^
                                  ((uint32_t)data[i + 1] << 4) ^
                                  (uint32_t)data[i + 2]) &
                                 0xFFFu;

                    prev[r] = head[h];
                    head[h] = (int)r;
                } else {
                    prev[r] = -1;
                }
                ring[r] = data[i];
                slot_pos[r] = i;
                slot_live[r] = 1;
                r = (r + 1u) & 0xFFFu;
                i++;
            }
        }
        out[flag_pos] = flags;
    }

    *out_size = len;
    return out;
}

int war_byoa_lzss_decode(const unsigned char *src, size_t src_size,
                         size_t out_size, unsigned char *out)
{
    unsigned char ring[0x1000];
    size_t r = 0;
    size_t i = 0;
    size_t o = 0;
    unsigned int flags = 0;

    if (!src || (!out && out_size > 0)) {
        return 0;
    }
    memset(ring, 0, sizeof(ring));
    while (o < out_size) {
        unsigned int c;

        flags >>= 1;
        if (!(flags & 0x100u)) {
            if (i >= src_size) {
                return 0;
            }
            flags = (unsigned int)src[i++] | 0xFF00u;
        }
        if (flags & 1u) {
            if (i >= src_size) {
                return 0;
            }
            c = src[i++];
            ring[r] = (unsigned char)c;
            out[o++] = (unsigned char)c;
            r = (r + 1u) & 0xFFFu;
        } else {
            unsigned int w;
            unsigned int off;
            unsigned int len;
            unsigned int k;

            if (i + 1u >= src_size) {
                return 0;
            }
            w = (unsigned int)src[i] | ((unsigned int)src[i + 1u] << 8);
            i += 2u;
            off = w & 0xFFFu;
            len = (w >> 12) + 3u;
            for (k = 0; k < len && o < out_size; k++) {
                c = ring[off];
                ring[r] = (unsigned char)c;
                out[o++] = (unsigned char)c;
                r = (r + 1u) & 0xFFFu;
                off = (off + 1u) & 0xFFFu;
            }
        }
    }
    return 1;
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

/* --- File Operations & Manifest Helpers --- */

static int is_safe_rel_path(const char *rel)
{
    const char *p;

    if (!rel || !*rel) {
        return 0;
    }
    if (rel[0] == '\\' || rel[0] == '/' || (rel[1] == ':' && rel[0])) {
        return 0;
    }
    p = rel;
    while (*p) {
        if (p[0] == '.' && p[1] == '.' &&
            (p == rel || p[-1] == '\\' || p[-1] == '/') &&
            (p[2] == '\0' || p[2] == '\\' || p[2] == '/')) {
            return 0;
        }
        p++;
    }
    return 1;
}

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
        char parent[WAR_BYOA_MAX_PATH];

        parent_dir(dir_path, parent, sizeof(parent));
        if (parent[0] && !paths_equal_ci(parent, dir_path) &&
            dir_exists(parent)) {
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

/* --- Asset-Free Payload Bundle (WFPL v1) --- */

/*
 * Binary format (little-endian):
 *   0..3   : "WFPL"
 *   4..7   : version = 1
 *   8..11  : file_count
 *   12..19 : total_raw_size (u64)
 *   For each file:
 *     u16 path_len
 *     u8  codec (0 = raw, 1 = lzss)
 *     u8  reserved (0)
 *     u32 raw_size
 *     u32 packed_size
 *     u8[32] sha256
 *     char[path_len] rel_path (with '\\' separators, no NUL)
 *     u8[packed_size] data
 */

int war_byoa_payload_is_forbidden_rel(const char *rel_path)
{
    const char *base;
    const char *p;

    if (!rel_path || !*rel_path || !is_safe_rel_path(rel_path)) {
        return 1;
    }
    if (str_starts_with_ci(rel_path, "DATA\\") ||
        str_starts_with_ci(rel_path, "DRIVERS\\") ||
        str_starts_with_ci(rel_path, "saves\\") ||
        str_starts_with_ci(rel_path, "DOSBOX\\") ||
        str_starts_with_ci(rel_path, "dos\\") ||
        str_starts_with_ci(rel_path, "OriginalInstalls\\") ||
        str_starts_with_ci(rel_path, "local\\") ||
        paths_equal_ci(rel_path, "DATA") ||
        paths_equal_ci(rel_path, "DRIVERS") ||
        paths_equal_ci(rel_path, "saves") ||
        paths_equal_ci(rel_path, "OriginalInstalls") ||
        paths_equal_ci(rel_path, "local")) {
        return 1;
    }
    base = rel_path;
    for (p = rel_path; *p; p++) {
        if (*p == '\\' || *p == '/') {
            base = p + 1;
        }
    }
    if (paths_equal_ci(base, "WAR.EXE") ||
        paths_equal_ci(base, "DOS4GW.EXE") ||
        paths_equal_ci(base, "SETUP.EXE") ||
        paths_equal_ci(base, "WAR_EDIT.EXE") ||
        paths_equal_ci(base, "Warcraft.bat")) {
        return 1;
    }
    if (str_ends_with_ci(base, ".WAR") || str_ends_with_ci(base, ".MPQ") ||
        str_ends_with_ci(base, ".SMK") || str_ends_with_ci(base, ".WAV") ||
        str_ends_with_ci(base, ".OGG") || str_ends_with_ci(base, ".VOC") ||
        str_ends_with_ci(base, ".PAL") || str_ends_with_ci(base, ".FLI") ||
        str_ends_with_ci(base, ".FLC") || str_ends_with_ci(base, ".MID") ||
        str_ends_with_ci(base, ".XMI") || str_ends_with_ci(base, ".BIN") ||
        str_ends_with_ci(base, ".CUE") || str_ends_with_ci(base, ".MDI") ||
        str_ends_with_ci(base, ".DIG") || str_ends_with_ci(base, ".OPL") ||
        str_ends_with_ci(base, ".AD") || str_ends_with_ci(base, ".sav")) {
        return 1;
    }
    return 0;
}

int war_byoa_payload_pack(const char *staging_dir, const char **rel_paths,
                          int count, unsigned char **out_buf, size_t *out_size)
{
    unsigned char **packed_datas = NULL;
    size_t *raw_sizes = NULL;
    size_t *packed_sizes = NULL;
    uint8_t *codecs = NULL;
    uint8_t (*hashes)[32] = NULL;
    uint16_t *path_lens = NULL;
    char **norm_paths = NULL;
    uint64_t total_raw = 0;
    size_t total_buf_size = 20u;
    unsigned char *out = NULL;
    size_t cursor = 0;
    int i;
    int ok = 0;

    if (!staging_dir || !*staging_dir || !rel_paths || count <= 0 ||
        !out_buf || !out_size) {
        return 0;
    }
    *out_buf = NULL;
    *out_size = 0;

    packed_datas = (unsigned char **)calloc((size_t)count, sizeof(unsigned char *));
    raw_sizes = (size_t *)calloc((size_t)count, sizeof(size_t));
    packed_sizes = (size_t *)calloc((size_t)count, sizeof(size_t));
    codecs = (uint8_t *)calloc((size_t)count, sizeof(uint8_t));
    hashes = (uint8_t (*)[32])calloc((size_t)count, 32u);
    path_lens = (uint16_t *)calloc((size_t)count, sizeof(uint16_t));
    norm_paths = (char **)calloc((size_t)count, sizeof(char *));
    if (!packed_datas || !raw_sizes || !packed_sizes || !codecs || !hashes ||
        !path_lens || !norm_paths) {
        goto cleanup;
    }

    for (i = 0; i < count; i++) {
        char full[WAR_BYOA_MAX_PATH];
        unsigned char *raw = NULL;
        size_t rsz = 0;
        size_t plen;
        size_t k;

        if (!rel_paths[i]) {
            goto cleanup;
        }
        plen = strlen(rel_paths[i]);
        if (plen == 0 || plen > 512u) {
            goto cleanup;
        }
        norm_paths[i] = (char *)malloc(plen + 1u);
        if (!norm_paths[i]) {
            goto cleanup;
        }
        for (k = 0; k <= plen; k++) {
            norm_paths[i][k] =
                (rel_paths[i][k] == '/') ? '\\' : rel_paths[i][k];
        }
        if (war_byoa_payload_is_forbidden_rel(norm_paths[i])) {
            goto cleanup;
        }
        if (!join_path(full, sizeof(full), staging_dir, norm_paths[i])) {
            goto cleanup;
        }
        {
            FILE *fp = fopen(full, "rb");

            if (!fp) {
                goto cleanup;
            }
            if (fseek(fp, 0, SEEK_END) != 0) {
                fclose(fp);
                goto cleanup;
            }
            {
                long szl = ftell(fp);

                if (szl < 0) {
                    fclose(fp);
                    goto cleanup;
                }
                rsz = (size_t)szl;
                rewind(fp);
                raw = (unsigned char *)malloc(rsz ? rsz : 1u);
                if (!raw || (rsz > 0 && fread(raw, 1, rsz, fp) != rsz)) {
                    free(raw);
                    fclose(fp);
                    goto cleanup;
                }
            }
            fclose(fp);
        }

        war_byoa_sha256_bytes(raw, rsz, hashes[i]);
        raw_sizes[i] = rsz;
        total_raw += (uint64_t)rsz;
        path_lens[i] = (uint16_t)plen;

        if (rsz >= 64u) {
            size_t lsz = 0;
            unsigned char *lz = war_byoa_lzss_encode(raw, rsz, &lsz);

            if (lz && lsz < rsz) {
                packed_datas[i] = lz;
                packed_sizes[i] = lsz;
                codecs[i] = 1u;
                free(raw);
                raw = NULL;
            } else {
                free(lz);
            }
        }
        if (!packed_datas[i]) {
            packed_datas[i] = raw;
            packed_sizes[i] = rsz;
            codecs[i] = 0u;
        }

        total_buf_size += 44u + plen + packed_sizes[i];
    }

    out = (unsigned char *)malloc(total_buf_size);
    if (!out) {
        goto cleanup;
    }
    memcpy(out, "WFPL", 4);
    wr32le(out + 4, 1u);
    wr32le(out + 8, (uint32_t)count);
    wr32le(out + 12, (uint32_t)(total_raw & 0xFFFFFFFFu));
    wr32le(out + 16, (uint32_t)((total_raw >> 32) & 0xFFFFFFFFu));
    cursor = 20u;

    for (i = 0; i < count; i++) {
        wr16le(out + cursor, path_lens[i]);
        out[cursor + 2] = codecs[i];
        out[cursor + 3] = 0;
        wr32le(out + cursor + 4, (uint32_t)raw_sizes[i]);
        wr32le(out + cursor + 8, (uint32_t)packed_sizes[i]);
        memcpy(out + cursor + 12, hashes[i], 32u);
        cursor += 44u;
        memcpy(out + cursor, norm_paths[i], path_lens[i]);
        cursor += path_lens[i];
        if (packed_sizes[i] > 0) {
            memcpy(out + cursor, packed_datas[i], packed_sizes[i]);
            cursor += packed_sizes[i];
        }
    }

    *out_buf = out;
    *out_size = cursor;
    ok = 1;

cleanup:
    if (packed_datas) {
        for (i = 0; i < count; i++) {
            free(packed_datas[i]);
        }
        free(packed_datas);
    }
    if (norm_paths) {
        for (i = 0; i < count; i++) {
            free(norm_paths[i]);
        }
        free(norm_paths);
    }
    free(raw_sizes);
    free(packed_sizes);
    free(codecs);
    free(hashes);
    free(path_lens);
    return ok;
}

int war_byoa_payload_validate(const unsigned char *buf, size_t size,
                              int *out_file_count, size_t *out_raw_total)
{
    uint32_t ver;
    uint32_t count;
    uint64_t total_raw;
    uint64_t seen_raw = 0;
    size_t cursor = 20u;
    uint32_t i;

    if (!buf || size < 20u || memcmp(buf, "WFPL", 4) != 0) {
        return 0;
    }
    ver = rd32le(buf + 4);
    count = rd32le(buf + 8);
    total_raw = (uint64_t)rd32le(buf + 12) |
                ((uint64_t)rd32le(buf + 16) << 32);
    if (ver != 1u || count == 0u || count > 2048u) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        uint16_t plen;
        uint8_t codec;
        uint32_t rsz;
        uint32_t psz;
        char rel[516];

        if (cursor + 44u > size) {
            return 0;
        }
        plen = rd16le(buf + cursor);
        codec = buf[cursor + 2];
        rsz = rd32le(buf + cursor + 4);
        psz = rd32le(buf + cursor + 8);
        cursor += 44u;
        if (plen == 0u || plen > 512u || (codec != 0u && codec != 1u) ||
            cursor + plen + psz > size) {
            return 0;
        }
        memcpy(rel, buf + cursor, plen);
        rel[plen] = '\0';
        if (war_byoa_payload_is_forbidden_rel(rel)) {
            return 0;
        }
        cursor += plen + psz;
        seen_raw += rsz;
    }
    if (cursor != size || seen_raw != total_raw) {
        return 0;
    }
    if (out_file_count) {
        *out_file_count = (int)count;
    }
    if (out_raw_total) {
        *out_raw_total = (size_t)total_raw;
    }
    return 1;
}

/* --- Manifest v2 Tracking & JSON Persistence --- */

typedef enum {
    MANIFEST_SCOPE_PORT = 0,
    MANIFEST_SCOPE_ROOT = 1
} ManifestScope;

typedef struct {
    char path[WAR_BYOA_MAX_PATH];
    ManifestScope scope;
    char kind[32];
    char sha256[65];
} ManifestFileRec;

typedef struct {
    char orig_path[WAR_BYOA_MAX_PATH];
    ManifestScope orig_scope;
    char backup_rel[WAR_BYOA_MAX_PATH];
    char sha256[65];
} ManifestBackupRec;

typedef struct {
    char path[WAR_BYOA_MAX_PATH];
    ManifestScope scope;
} ManifestDirRec;

typedef struct {
    int version;
    WarByoaInstallMode mode;
    char installer_version[32];
    char installed_at_utc[64];
    char source_edition[64];
    char source_root[WAR_BYOA_MAX_PATH];
    char source_game_dir[WAR_BYOA_MAX_PATH];
    char target_root[WAR_BYOA_MAX_PATH];
    char port_dir[WAR_BYOA_MAX_PATH];
    char asset_dir[WAR_BYOA_MAX_PATH];
    char source_data_war_sha256[65];
    char installed_data_war_sha256[65];
    int multiplayer_patched;
    int war_exe_v122h;
    int war_files;
    int driver_files;

    ManifestFileRec *files;
    int file_count;
    int file_cap;

    ManifestBackupRec *backups;
    int backup_count;
    int backup_cap;

    ManifestDirRec *dirs;
    int dir_count;
    int dir_cap;
} ManifestDoc;

static void manifest_doc_free(ManifestDoc *doc)
{
    if (!doc) {
        return;
    }
    free(doc->files);
    free(doc->backups);
    free(doc->dirs);
    memset(doc, 0, sizeof(*doc));
}

static int manifest_has_file(const ManifestDoc *doc, const char *rel,
                             ManifestScope scope)
{
    int i;

    for (i = 0; i < doc->file_count; i++) {
        if (doc->files[i].scope == scope &&
            paths_equal_ci(doc->files[i].path, rel)) {
            return 1;
        }
    }
    return 0;
}

static int manifest_add_file(ManifestDoc *doc, const char *rel,
                             ManifestScope scope, const char *kind,
                             const char *sha256)
{
    int i;

    for (i = 0; i < doc->file_count; i++) {
        if (doc->files[i].scope == scope &&
            paths_equal_ci(doc->files[i].path, rel)) {
            snprintf(doc->files[i].kind, sizeof(doc->files[i].kind), "%s",
                     kind ? kind : "");
            snprintf(doc->files[i].sha256, sizeof(doc->files[i].sha256), "%s",
                     sha256 ? sha256 : "");
            return 1;
        }
    }
    if (doc->file_count >= doc->file_cap) {
        int ncap = doc->file_cap ? doc->file_cap * 2 : 64;
        ManifestFileRec *next = (ManifestFileRec *)realloc(
            doc->files, (size_t)ncap * sizeof(ManifestFileRec));

        if (!next) {
            return 0;
        }
        doc->files = next;
        doc->file_cap = ncap;
    }
    {
        ManifestFileRec *r = &doc->files[doc->file_count++];

        memset(r, 0, sizeof(*r));
        snprintf(r->path, sizeof(r->path), "%s", rel);
        r->scope = scope;
        snprintf(r->kind, sizeof(r->kind), "%s", kind ? kind : "file");
        snprintf(r->sha256, sizeof(r->sha256), "%s", sha256 ? sha256 : "");
    }
    return 1;
}

static int manifest_add_backup(ManifestDoc *doc, const char *orig_rel,
                               ManifestScope orig_scope,
                               const char *backup_rel, const char *sha256)
{
    if (doc->backup_count >= doc->backup_cap) {
        int ncap = doc->backup_cap ? doc->backup_cap * 2 : 8;
        ManifestBackupRec *next = (ManifestBackupRec *)realloc(
            doc->backups, (size_t)ncap * sizeof(ManifestBackupRec));

        if (!next) {
            return 0;
        }
        doc->backups = next;
        doc->backup_cap = ncap;
    }
    {
        ManifestBackupRec *b = &doc->backups[doc->backup_count++];

        memset(b, 0, sizeof(*b));
        snprintf(b->orig_path, sizeof(b->orig_path), "%s", orig_rel);
        b->orig_scope = orig_scope;
        snprintf(b->backup_rel, sizeof(b->backup_rel), "%s", backup_rel);
        snprintf(b->sha256, sizeof(b->sha256), "%s", sha256 ? sha256 : "");
    }
    return 1;
}

static int manifest_add_dir(ManifestDoc *doc, const char *rel,
                            ManifestScope scope)
{
    int i;

    for (i = 0; i < doc->dir_count; i++) {
        if (doc->dirs[i].scope == scope &&
            paths_equal_ci(doc->dirs[i].path, rel)) {
            return 1;
        }
    }
    if (doc->dir_count >= doc->dir_cap) {
        int ncap = doc->dir_cap ? doc->dir_cap * 2 : 16;
        ManifestDirRec *next = (ManifestDirRec *)realloc(
            doc->dirs, (size_t)ncap * sizeof(ManifestDirRec));

        if (!next) {
            return 0;
        }
        doc->dirs = next;
        doc->dir_cap = ncap;
    }
    {
        ManifestDirRec *d = &doc->dirs[doc->dir_count++];

        memset(d, 0, sizeof(*d));
        snprintf(d->path, sizeof(d->path), "%s", rel);
        d->scope = scope;
    }
    return 1;
}

static void record_rel_subdirs(ManifestDoc *doc, const char *rel_file,
                               ManifestScope scope)
{
    char tmp[WAR_BYOA_MAX_PATH];
    size_t len;
    size_t i;

    snprintf(tmp, sizeof(tmp), "%s", rel_file);
    len = strlen(tmp);
    for (i = 0; i < len; i++) {
        if (tmp[i] == '\\' || tmp[i] == '/') {
            char saved = tmp[i];

            tmp[i] = '\0';
            if (tmp[0]) {
                manifest_add_dir(doc, tmp, scope);
            }
            tmp[i] = saved;
        }
    }
}

static int append_json_escaped(char **buf, size_t *len, size_t *cap,
                               const char *s)
{
    const unsigned char *p = (const unsigned char *)(s ? s : "");

    while (*p) {
        char esc[8];
        size_t elen = 1;

        if (*p == '\\') {
            esc[0] = '\\';
            esc[1] = '\\';
            elen = 2;
        } else if (*p == '"') {
            esc[0] = '\\';
            esc[1] = '"';
            elen = 2;
        } else if (*p == '\n') {
            esc[0] = '\\';
            esc[1] = 'n';
            elen = 2;
        } else if (*p == '\r') {
            esc[0] = '\\';
            esc[1] = 'r';
            elen = 2;
        } else if (*p == '\t') {
            esc[0] = '\\';
            esc[1] = 't';
            elen = 2;
        } else {
            esc[0] = (char)*p;
        }
        if (*len + elen + 1u > *cap) {
            size_t ncap = (*cap) * 2u;
            char *nb;

            while (*len + elen + 1u > ncap) {
                ncap *= 2u;
            }
            nb = (char *)realloc(*buf, ncap);
            if (!nb) {
                return 0;
            }
            *buf = nb;
            *cap = ncap;
        }
        memcpy(*buf + *len, esc, elen);
        *len += elen;
        p++;
    }
    (*buf)[*len] = '\0';
    return 1;
}

static int append_str(char **buf, size_t *len, size_t *cap, const char *fmt,
                      ...)
{
    va_list ap;
    char tmp[2048];
    int n;

    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof(tmp)) {
        return 0;
    }
    if (*len + (size_t)n + 1u > *cap) {
        size_t ncap = (*cap) * 2u;
        char *nb;

        while (*len + (size_t)n + 1u > ncap) {
            ncap *= 2u;
        }
        nb = (char *)realloc(*buf, ncap);
        if (!nb) {
            return 0;
        }
        *buf = nb;
        *cap = ncap;
    }
    memcpy(*buf + *len, tmp, (size_t)n);
    *len += (size_t)n;
    (*buf)[*len] = '\0';
    return 1;
}

static int write_manifest_v2(const char *manifest_path, const ManifestDoc *doc)
{
    size_t cap = 16384u;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    int i;
    int ok = 0;

    if (!buf) {
        return 0;
    }
    buf[0] = '\0';

    if (!append_str(&buf, &len, &cap, "{\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"manifest_version\": 2,\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"installer_version\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->installer_version) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"install_mode\": \"") ||
        !append_json_escaped(&buf, &len, &cap,
                             war_byoa_install_mode_name(doc->mode)) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"installed_at_utc\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->installed_at_utc) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"source_edition\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->source_edition) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"source_root\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->source_root) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"source_game_dir\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->source_game_dir) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"target_root\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->target_root) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"port_dir\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->port_dir) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"asset_dir\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->asset_dir) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"war_files\": %d,\n",
                    doc->war_files) ||
        !append_str(&buf, &len, &cap, "  \"driver_files\": %d,\n",
                    doc->driver_files)) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"source_data_war_sha256\": \"") ||
        !append_json_escaped(&buf, &len, &cap, doc->source_data_war_sha256) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap, "  \"installed_data_war_sha256\": \"") ||
        !append_json_escaped(&buf, &len, &cap,
                             doc->installed_data_war_sha256) ||
        !append_str(&buf, &len, &cap, "\",\n")) {
        goto done;
    }
    if (!append_str(&buf, &len, &cap,
                    "  \"multiplayer_menu_patched\": %s,\n",
                    doc->multiplayer_patched ? "true" : "false") ||
        !append_str(&buf, &len, &cap,
                    "  \"war_exe_v122h_verified\": %s,\n",
                    doc->war_exe_v122h ? "true" : "false")) {
        goto done;
    }

    if (!append_str(&buf, &len, &cap, "  \"files\": [\n")) {
        goto done;
    }
    for (i = 0; i < doc->file_count; i++) {
        const ManifestFileRec *r = &doc->files[i];

        if (!append_str(&buf, &len, &cap, "    {\"path\": \"") ||
            !append_json_escaped(&buf, &len, &cap, r->path) ||
            !append_str(&buf, &len, &cap, "\", \"scope\": \"%s\", \"kind\": \"",
                        r->scope == MANIFEST_SCOPE_ROOT ? "root" : "port") ||
            !append_json_escaped(&buf, &len, &cap, r->kind) ||
            !append_str(&buf, &len, &cap, "\", \"sha256\": \"") ||
            !append_json_escaped(&buf, &len, &cap, r->sha256) ||
            !append_str(&buf, &len, &cap, "\"}%s\n",
                        (i + 1 < doc->file_count) ? "," : "")) {
            goto done;
        }
    }
    if (!append_str(&buf, &len, &cap, "  ],\n")) {
        goto done;
    }

    if (!append_str(&buf, &len, &cap, "  \"backups\": [\n")) {
        goto done;
    }
    for (i = 0; i < doc->backup_count; i++) {
        const ManifestBackupRec *b = &doc->backups[i];

        if (!append_str(&buf, &len, &cap, "    {\"orig_path\": \"") ||
            !append_json_escaped(&buf, &len, &cap, b->orig_path) ||
            !append_str(&buf, &len, &cap,
                        "\", \"orig_scope\": \"%s\", \"backup_rel\": \"",
                        b->orig_scope == MANIFEST_SCOPE_ROOT ? "root" : "port") ||
            !append_json_escaped(&buf, &len, &cap, b->backup_rel) ||
            !append_str(&buf, &len, &cap, "\", \"sha256\": \"") ||
            !append_json_escaped(&buf, &len, &cap, b->sha256) ||
            !append_str(&buf, &len, &cap, "\"}%s\n",
                        (i + 1 < doc->backup_count) ? "," : "")) {
            goto done;
        }
    }
    if (!append_str(&buf, &len, &cap, "  ],\n")) {
        goto done;
    }

    if (!append_str(&buf, &len, &cap, "  \"created_dirs\": [\n")) {
        goto done;
    }
    for (i = 0; i < doc->dir_count; i++) {
        const ManifestDirRec *d = &doc->dirs[i];

        if (!append_str(&buf, &len, &cap, "    {\"path\": \"") ||
            !append_json_escaped(&buf, &len, &cap, d->path) ||
            !append_str(&buf, &len, &cap, "\", \"scope\": \"%s\"}%s\n",
                        d->scope == MANIFEST_SCOPE_ROOT ? "root" : "port",
                        (i + 1 < doc->dir_count) ? "," : "")) {
            goto done;
        }
    }
    if (!append_str(&buf, &len, &cap, "  ]\n}\n")) {
        goto done;
    }

    ok = write_bytes_atomic(manifest_path, (const unsigned char *)buf, len);

done:
    free(buf);
    return ok;
}

/* Minimal, strict JSON reader for our manifest */
typedef struct {
    const char *p;
    const char *end;
} MJsonCur;

static void mj_ws(MJsonCur *c)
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

static int mj_str(MJsonCur *c, char *out, size_t cap)
{
    size_t n = 0;

    mj_ws(c);
    if (c->p >= c->end || *c->p != '"') {
        return 0;
    }
    c->p++;
    while (c->p < c->end) {
        char ch = *c->p++;

        if (ch == '"') {
            if (out && cap > 0) {
                out[n < cap ? n : cap - 1u] = '\0';
            }
            return 1;
        }
        if (ch == '\\') {
            if (c->p >= c->end) {
                return 0;
            }
            ch = *c->p++;
            if (ch == 'n') {
                ch = '\n';
            } else if (ch == 'r') {
                ch = '\r';
            } else if (ch == 't') {
                ch = '\t';
            }
        }
        if (out && n + 1u < cap) {
            out[n++] = ch;
        }
    }
    return 0;
}

static int mj_skip_val(MJsonCur *c);

static int mj_skip_obj(MJsonCur *c)
{
    mj_ws(c);
    if (c->p >= c->end || *c->p != '{') {
        return 0;
    }
    c->p++;
    mj_ws(c);
    if (c->p < c->end && *c->p == '}') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        if (!mj_str(c, NULL, 0)) {
            return 0;
        }
        mj_ws(c);
        if (c->p >= c->end || *c->p != ':') {
            return 0;
        }
        c->p++;
        if (!mj_skip_val(c)) {
            return 0;
        }
        mj_ws(c);
        if (c->p < c->end && *c->p == ',') {
            c->p++;
            continue;
        }
        if (c->p < c->end && *c->p == '}') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int mj_skip_arr(MJsonCur *c)
{
    mj_ws(c);
    if (c->p >= c->end || *c->p != '[') {
        return 0;
    }
    c->p++;
    mj_ws(c);
    if (c->p < c->end && *c->p == ']') {
        c->p++;
        return 1;
    }
    while (c->p < c->end) {
        if (!mj_skip_val(c)) {
            return 0;
        }
        mj_ws(c);
        if (c->p < c->end && *c->p == ',') {
            c->p++;
            continue;
        }
        if (c->p < c->end && *c->p == ']') {
            c->p++;
            return 1;
        }
        return 0;
    }
    return 0;
}

static int mj_skip_val(MJsonCur *c)
{
    mj_ws(c);
    if (c->p >= c->end) {
        return 0;
    }
    if (*c->p == '"') {
        return mj_str(c, NULL, 0);
    }
    if (*c->p == '{') {
        return mj_skip_obj(c);
    }
    if (*c->p == '[') {
        return mj_skip_arr(c);
    }
    while (c->p < c->end && *c->p != ',' && *c->p != '}' && *c->p != ']' &&
           *c->p != ' ' && *c->p != '\t' && *c->p != '\r' && *c->p != '\n') {
        c->p++;
    }
    return 1;
}

static int mj_int(MJsonCur *c, int *out)
{
    char buf[32];
    size_t n = 0;

    mj_ws(c);
    while (c->p < c->end && n + 1u < sizeof(buf) &&
           ((*c->p >= '0' && *c->p <= '9') || *c->p == '-')) {
        buf[n++] = *c->p++;
    }
    buf[n] = '\0';
    if (n == 0) {
        return 0;
    }
    *out = atoi(buf);
    return 1;
}

static int mj_bool(MJsonCur *c, int *out)
{
    mj_ws(c);
    if ((size_t)(c->end - c->p) >= 4 && strncmp(c->p, "true", 4) == 0) {
        c->p += 4;
        *out = 1;
        return 1;
    }
    if ((size_t)(c->end - c->p) >= 5 && strncmp(c->p, "false", 5) == 0) {
        c->p += 5;
        *out = 0;
        return 1;
    }
    return 0;
}

static int read_manifest_v2(const char *manifest_path, ManifestDoc *doc)
{
    size_t sz = 0;
    unsigned char *raw = war_read_file(manifest_path, &sz);
    MJsonCur cur;
    int ok = 0;

    if (!raw || sz == 0) {
        free(raw);
        return 0;
    }
    memset(doc, 0, sizeof(*doc));
    cur.p = (const char *)raw;
    cur.end = (const char *)raw + sz;
    mj_ws(&cur);
    if (cur.p >= cur.end || *cur.p != '{') {
        goto done;
    }
    cur.p++;
    mj_ws(&cur);
    while (cur.p < cur.end && *cur.p != '}') {
        char key[64];

        if (!mj_str(&cur, key, sizeof(key))) {
            goto done;
        }
        mj_ws(&cur);
        if (cur.p >= cur.end || *cur.p != ':') {
            goto done;
        }
        cur.p++;
        mj_ws(&cur);

        if (strcmp(key, "manifest_version") == 0) {
            if (!mj_int(&cur, &doc->version)) {
                goto done;
            }
        } else if (strcmp(key, "installer_version") == 0) {
            if (!mj_str(&cur, doc->installer_version,
                        sizeof(doc->installer_version))) {
                goto done;
            }
        } else if (strcmp(key, "install_mode") == 0) {
            char m[32];

            if (!mj_str(&cur, m, sizeof(m))) {
                goto done;
            }
            if (strcmp(m, "integrate") == 0) {
                doc->mode = WAR_BYOA_MODE_INTEGRATE;
            } else if (strcmp(m, "standalone") == 0) {
                doc->mode = WAR_BYOA_MODE_STANDALONE;
            }
        } else if (strcmp(key, "source_edition") == 0) {
            if (!mj_str(&cur, doc->source_edition,
                        sizeof(doc->source_edition))) {
                goto done;
            }
        } else if (strcmp(key, "target_root") == 0) {
            if (!mj_str(&cur, doc->target_root, sizeof(doc->target_root))) {
                goto done;
            }
        } else if (strcmp(key, "port_dir") == 0) {
            if (!mj_str(&cur, doc->port_dir, sizeof(doc->port_dir))) {
                goto done;
            }
        } else if (strcmp(key, "asset_dir") == 0) {
            if (!mj_str(&cur, doc->asset_dir, sizeof(doc->asset_dir))) {
                goto done;
            }
        } else if (strcmp(key, "files") == 0 && cur.p < cur.end &&
                   *cur.p == '[') {
            cur.p++;
            mj_ws(&cur);
            while (cur.p < cur.end && *cur.p != ']') {
                char fpath[WAR_BYOA_MAX_PATH] = {0};
                char fscope[16] = "port";
                char fkind[32] = "file";
                char fsha[65] = {0};

                mj_ws(&cur);
                if (cur.p >= cur.end || *cur.p != '{') {
                    goto done;
                }
                cur.p++;
                mj_ws(&cur);
                while (cur.p < cur.end && *cur.p != '}') {
                    char fk[32];

                    if (!mj_str(&cur, fk, sizeof(fk))) {
                        goto done;
                    }
                    mj_ws(&cur);
                    if (cur.p >= cur.end || *cur.p != ':') {
                        goto done;
                    }
                    cur.p++;
                    if (strcmp(fk, "path") == 0) {
                        if (!mj_str(&cur, fpath, sizeof(fpath))) {
                            goto done;
                        }
                    } else if (strcmp(fk, "scope") == 0) {
                        if (!mj_str(&cur, fscope, sizeof(fscope))) {
                            goto done;
                        }
                    } else if (strcmp(fk, "kind") == 0) {
                        if (!mj_str(&cur, fkind, sizeof(fkind))) {
                            goto done;
                        }
                    } else if (strcmp(fk, "sha256") == 0) {
                        if (!mj_str(&cur, fsha, sizeof(fsha))) {
                            goto done;
                        }
                    } else {
                        if (!mj_skip_val(&cur)) {
                            goto done;
                        }
                    }
                    mj_ws(&cur);
                    if (cur.p < cur.end && *cur.p == ',') {
                        cur.p++;
                    }
                    mj_ws(&cur);
                }
                if (cur.p >= cur.end || *cur.p != '}') {
                    goto done;
                }
                cur.p++;
                if (fpath[0]) {
                    manifest_add_file(
                        doc, fpath,
                        (strcmp(fscope, "root") == 0) ? MANIFEST_SCOPE_ROOT
                                                      : MANIFEST_SCOPE_PORT,
                        fkind, fsha);
                }
                mj_ws(&cur);
                if (cur.p < cur.end && *cur.p == ',') {
                    cur.p++;
                }
                mj_ws(&cur);
            }
            if (cur.p >= cur.end || *cur.p != ']') {
                goto done;
            }
            cur.p++;
        } else if (strcmp(key, "backups") == 0 && cur.p < cur.end &&
                   *cur.p == '[') {
            cur.p++;
            mj_ws(&cur);
            while (cur.p < cur.end && *cur.p != ']') {
                char opath[WAR_BYOA_MAX_PATH] = {0};
                char oscope[16] = "port";
                char brel[WAR_BYOA_MAX_PATH] = {0};
                char bsha[65] = {0};

                mj_ws(&cur);
                if (cur.p >= cur.end || *cur.p != '{') {
                    goto done;
                }
                cur.p++;
                mj_ws(&cur);
                while (cur.p < cur.end && *cur.p != '}') {
                    char bk[32];

                    if (!mj_str(&cur, bk, sizeof(bk))) {
                        goto done;
                    }
                    mj_ws(&cur);
                    if (cur.p >= cur.end || *cur.p != ':') {
                        goto done;
                    }
                    cur.p++;
                    if (strcmp(bk, "orig_path") == 0) {
                        if (!mj_str(&cur, opath, sizeof(opath))) {
                            goto done;
                        }
                    } else if (strcmp(bk, "orig_scope") == 0) {
                        if (!mj_str(&cur, oscope, sizeof(oscope))) {
                            goto done;
                        }
                    } else if (strcmp(bk, "backup_rel") == 0) {
                        if (!mj_str(&cur, brel, sizeof(brel))) {
                            goto done;
                        }
                    } else if (strcmp(bk, "sha256") == 0) {
                        if (!mj_str(&cur, bsha, sizeof(bsha))) {
                            goto done;
                        }
                    } else {
                        if (!mj_skip_val(&cur)) {
                            goto done;
                        }
                    }
                    mj_ws(&cur);
                    if (cur.p < cur.end && *cur.p == ',') {
                        cur.p++;
                    }
                    mj_ws(&cur);
                }
                if (cur.p >= cur.end || *cur.p != '}') {
                    goto done;
                }
                cur.p++;
                if (opath[0] && brel[0]) {
                    manifest_add_backup(
                        doc, opath,
                        (strcmp(oscope, "root") == 0) ? MANIFEST_SCOPE_ROOT
                                                      : MANIFEST_SCOPE_PORT,
                        brel, bsha);
                }
                mj_ws(&cur);
                if (cur.p < cur.end && *cur.p == ',') {
                    cur.p++;
                }
                mj_ws(&cur);
            }
            if (cur.p >= cur.end || *cur.p != ']') {
                goto done;
            }
            cur.p++;
        } else if (strcmp(key, "created_dirs") == 0 && cur.p < cur.end &&
                   *cur.p == '[') {
            cur.p++;
            mj_ws(&cur);
            while (cur.p < cur.end && *cur.p != ']') {
                char dpath[WAR_BYOA_MAX_PATH] = {0};
                char dscope[16] = "port";

                mj_ws(&cur);
                if (cur.p >= cur.end || *cur.p != '{') {
                    goto done;
                }
                cur.p++;
                mj_ws(&cur);
                while (cur.p < cur.end && *cur.p != '}') {
                    char dk[32];

                    if (!mj_str(&cur, dk, sizeof(dk))) {
                        goto done;
                    }
                    mj_ws(&cur);
                    if (cur.p >= cur.end || *cur.p != ':') {
                        goto done;
                    }
                    cur.p++;
                    if (strcmp(dk, "path") == 0) {
                        if (!mj_str(&cur, dpath, sizeof(dpath))) {
                            goto done;
                        }
                    } else if (strcmp(dk, "scope") == 0) {
                        if (!mj_str(&cur, dscope, sizeof(dscope))) {
                            goto done;
                        }
                    } else {
                        if (!mj_skip_val(&cur)) {
                            goto done;
                        }
                    }
                    mj_ws(&cur);
                    if (cur.p < cur.end && *cur.p == ',') {
                        cur.p++;
                    }
                    mj_ws(&cur);
                }
                if (cur.p >= cur.end || *cur.p != '}') {
                    goto done;
                }
                cur.p++;
                if (dpath[0]) {
                    manifest_add_dir(
                        doc, dpath,
                        (strcmp(dscope, "root") == 0) ? MANIFEST_SCOPE_ROOT
                                                      : MANIFEST_SCOPE_PORT);
                }
                mj_ws(&cur);
                if (cur.p < cur.end && *cur.p == ',') {
                    cur.p++;
                }
                mj_ws(&cur);
            }
            if (cur.p >= cur.end || *cur.p != ']') {
                goto done;
            }
            cur.p++;
        } else if (strcmp(key, "multiplayer_menu_patched") == 0) {
            if (!mj_bool(&cur, &doc->multiplayer_patched)) {
                goto done;
            }
        } else if (strcmp(key, "war_exe_v122h_verified") == 0) {
            if (!mj_bool(&cur, &doc->war_exe_v122h)) {
                goto done;
            }
        } else {
            if (!mj_skip_val(&cur)) {
                goto done;
            }
        }

        mj_ws(&cur);
        if (cur.p < cur.end && *cur.p == ',') {
            cur.p++;
        }
        mj_ws(&cur);
    }
    if (cur.p < cur.end && *cur.p == '}') {
        ok = 1;
    }

done:
    free(raw);
    if (!ok) {
        manifest_doc_free(doc);
    }
    return ok;
}

int war_byoa_find_manifest(const char *path, char *out_manifest, size_t cap,
                           char *out_port_dir, size_t port_cap)
{
    char canon[WAR_BYOA_MAX_PATH];
    char probe[WAR_BYOA_MAX_PATH];
    char sub[WAR_BYOA_MAX_PATH];

    if (!path || !*path) {
        return 0;
    }
    canonicalize_path(path, canon, sizeof(canon));

    /* 1. Integrated subfolder: <path>\Warcraft Forever\.byoa-manifest.json */
    if (join_path(sub, sizeof(sub), canon, WAR_BYOA_PORT_SUBDIR) &&
        join_path(probe, sizeof(probe), sub, WAR_BYOA_MANIFEST_NAME) &&
        file_exists_readable(probe, NULL)) {
        if (out_manifest && cap > 0) {
            snprintf(out_manifest, cap, "%s", probe);
        }
        if (out_port_dir && port_cap > 0) {
            snprintf(out_port_dir, port_cap, "%s", sub);
        }
        return 1;
    }

    /* 2. Direct port_dir / standalone: <path>\.byoa-manifest.json */
    if (join_path(probe, sizeof(probe), canon, WAR_BYOA_MANIFEST_NAME) &&
        file_exists_readable(probe, NULL)) {
        if (out_manifest && cap > 0) {
            snprintf(out_manifest, cap, "%s", probe);
        }
        if (out_port_dir && port_cap > 0) {
            snprintf(out_port_dir, port_cap, "%s", canon);
        }
        return 1;
    }

    /* 3. Legacy v1 manifest: <path>\DATA\.byoa-manifest.json */
    if (join_path(probe, sizeof(probe), canon,
                  "DATA\\" WAR_BYOA_MANIFEST_NAME) &&
        file_exists_readable(probe, NULL)) {
        if (out_manifest && cap > 0) {
            snprintf(out_manifest, cap, "%s", probe);
        }
        if (out_port_dir && port_cap > 0) {
            snprintf(out_port_dir, port_cap, "%s", canon);
        }
        return 1;
    }

    return 0;
}

/* --- Backup & Payload Extraction Helpers --- */

static int backup_existing_if_untracked(ManifestDoc *doc,
                                        const ManifestDoc *prev_doc,
                                        const char *port_dir,
                                        const char *target_root,
                                        const char *rel, ManifestScope scope,
                                        int *backups_created)
{
    const char *base = (scope == MANIFEST_SCOPE_ROOT) ? target_root : port_dir;
    char full[WAR_BYOA_MAX_PATH];
    char bak_rel[WAR_BYOA_MAX_PATH];
    char bak_full[WAR_BYOA_MAX_PATH];
    char bak_dir[WAR_BYOA_MAX_PATH];
    char sha[65];

    if (!join_path(full, sizeof(full), base, rel) ||
        !file_exists_readable(full, NULL)) {
        return 1;
    }
    if (prev_doc && manifest_has_file(prev_doc, rel, scope)) {
        return 1;
    }
    {
        int i;

        for (i = 0; i < doc->backup_count; i++) {
            if (doc->backups[i].orig_scope == scope &&
                paths_equal_ci(doc->backups[i].orig_path, rel)) {
                return 1;
            }
        }
    }
    snprintf(bak_rel, sizeof(bak_rel), "%s\\%s\\%s", WAR_BYOA_BACKUP_DIR,
             scope == MANIFEST_SCOPE_ROOT ? "root" : "port", rel);
    if (!join_path(bak_full, sizeof(bak_full), port_dir, bak_rel)) {
        return 0;
    }
    parent_dir(bak_full, bak_dir, sizeof(bak_dir));
    if (!ensure_dir_recursive(bak_dir)) {
        return 0;
    }
    if (!war_byoa_sha256_file(full, sha, NULL) ||
        !copy_file_atomic(full, bak_full, NULL)) {
        return 0;
    }
    manifest_add_dir(doc, WAR_BYOA_BACKUP_DIR, MANIFEST_SCOPE_PORT);
    record_rel_subdirs(doc, bak_rel, MANIFEST_SCOPE_PORT);
    manifest_add_backup(doc, rel, scope, bak_rel, sha);
    if (backups_created) {
        (*backups_created)++;
    }
    return 1;
}

static const char *classify_payload_kind(const char *rel)
{
    if (str_starts_with_ci(rel, "localization\\")) {
        return "port_loc";
    }
    if (str_starts_with_ci(rel, "Server\\")) {
        return "port_server";
    }
    if (paths_equal_ci(rel, WAR_BYOA_UNINSTALLER_NAME)) {
        return "uninstaller";
    }
    if (str_ends_with_ci(rel, ".txt")) {
        return "port_doc";
    }
    return "port_bin";
}

static int extract_payload_to_port_dir(const unsigned char *buf, size_t size,
                                       const char *port_dir,
                                       const char *target_root,
                                       ManifestDoc *doc,
                                       const ManifestDoc *prev_doc,
                                       WarByoaInstallReport *rep,
                                       const WarByoaOptions *opts)
{
    uint32_t count;
    size_t cursor = 20u;
    uint32_t i;

    if (!war_byoa_payload_validate(buf, size, NULL, NULL)) {
        return 0;
    }
    count = rd32le(buf + 8);
    for (i = 0; i < count; i++) {
        uint16_t plen = rd16le(buf + cursor);
        uint8_t codec = buf[cursor + 2];
        uint32_t rsz = rd32le(buf + cursor + 4);
        uint32_t psz = rd32le(buf + cursor + 8);
        const uint8_t *expected_hash = buf + cursor + 12;
        char rel[516];
        char dst[WAR_BYOA_MAX_PATH];
        char pdir[WAR_BYOA_MAX_PATH];
        unsigned char *raw = NULL;
        uint8_t actual_hash[32];
        char sha_hex[65];

        cursor += 44u;
        memcpy(rel, buf + cursor, plen);
        rel[plen] = '\0';
        cursor += plen;

        if (!join_path(dst, sizeof(dst), port_dir, rel)) {
            return 0;
        }
        parent_dir(dst, pdir, sizeof(pdir));
        if (!ensure_dir_recursive(pdir)) {
            return 0;
        }
        if (!backup_existing_if_untracked(doc, prev_doc, port_dir, target_root,
                                          rel, MANIFEST_SCOPE_PORT,
                                          &rep->backups_created)) {
            return 0;
        }

        if (codec == 0u) {
            war_byoa_sha256_bytes(buf + cursor, rsz, actual_hash);
            if (memcmp(actual_hash, expected_hash, 32u) != 0 ||
                !write_bytes_atomic(dst, buf + cursor, rsz)) {
                return 0;
            }
        } else {
            raw = (unsigned char *)malloc(rsz ? rsz : 1u);
            if (!raw ||
                !war_byoa_lzss_decode(buf + cursor, psz, rsz, raw)) {
                free(raw);
                return 0;
            }
            war_byoa_sha256_bytes(raw, rsz, actual_hash);
            if (memcmp(actual_hash, expected_hash, 32u) != 0 ||
                !write_bytes_atomic(dst, raw, rsz)) {
                free(raw);
                return 0;
            }
            free(raw);
        }
        cursor += psz;

        war_byoa_sha256_to_hex(actual_hash, sha_hex);
        record_rel_subdirs(doc, rel, MANIFEST_SCOPE_PORT);
        manifest_add_file(doc, rel, MANIFEST_SCOPE_PORT,
                          classify_payload_kind(rel), sha_hex);
        rep->payload_files_extracted++;
        if (opts->verbose) {
            emit_log(opts->log_cb, opts->log_user, 0,
                     "  [EXTRACT] %s (%u bytes)", rel, (unsigned)rsz);
        }
    }
    return 1;
}

static int copy_port_runtime_from_dir(const char *src_dir,
                                      const char *port_dir,
                                      const char *target_root,
                                      ManifestDoc *doc,
                                      const ManifestDoc *prev_doc,
                                      WarByoaInstallReport *rep,
                                      const WarByoaOptions *opts)
{
    static const char *const k_port_files[] = {
        "Warcraft Orc & Humans Forever.exe",
        "SDL2.dll",
        "uninstall.exe",
        "README-BYOA.txt",
        "LICENSE",
        "THIRD_PARTY_NOTICES.md",
        "localization\\en.json",
        "localization\\de.json",
        "localization\\translation_template.json",
        "Server\\war_relay_server.c",
        "Server\\war_relay_proto.h",
        "Server\\Dockerfile",
        "Server\\docker-compose.yml",
        "Server\\install-docker.sh",
        "Server\\README.md"
    };
    size_t i;

    if (!src_dir || !*src_dir || paths_equal_ci(src_dir, port_dir)) {
        return 1;
    }
    for (i = 0; i < sizeof(k_port_files) / sizeof(k_port_files[0]); i++) {
        const char *rel = k_port_files[i];
        char src_file[WAR_BYOA_MAX_PATH];
        char dst_file[WAR_BYOA_MAX_PATH];
        char dst_parent[WAR_BYOA_MAX_PATH];
        char sha[65];
        size_t copied = 0;

        if (!join_path(src_file, sizeof(src_file), src_dir, rel) ||
            !file_exists_readable(src_file, NULL)) {
            continue;
        }
        if (!join_path(dst_file, sizeof(dst_file), port_dir, rel)) {
            return 0;
        }
        parent_dir(dst_file, dst_parent, sizeof(dst_parent));
        if (!ensure_dir_recursive(dst_parent)) {
            return 0;
        }
        if (!backup_existing_if_untracked(doc, prev_doc, port_dir, target_root,
                                          rel, MANIFEST_SCOPE_PORT,
                                          &rep->backups_created)) {
            return 0;
        }
        if (!copy_file_atomic(src_file, dst_file, &copied) ||
            !war_byoa_sha256_file(dst_file, sha, NULL)) {
            return 0;
        }
        record_rel_subdirs(doc, rel, MANIFEST_SCOPE_PORT);
        manifest_add_file(doc, rel, MANIFEST_SCOPE_PORT,
                          classify_payload_kind(rel), sha);
        rep->payload_files_extracted++;
        if (opts->verbose) {
            emit_log(opts->log_cb, opts->log_user, 0,
                     "  [PORT] %s (%u bytes)", rel, (unsigned)copied);
        }
    }
    return 1;
}

static void register_windows_uninstall_entry(const char *port_dir)
{
#ifdef _WIN32
    const char *no_reg = getenv("WAR_BYOA_NO_REGISTRY");
    HMODULE advapi;
    typedef LONG(WINAPI *RegCreateKeyExAFn)(HKEY, LPCSTR, DWORD, LPSTR, DWORD,
                                            REGSAM, LPSECURITY_ATTRIBUTES,
                                            PHKEY, LPDWORD);
    typedef LONG(WINAPI *RegSetValueExAFn)(HKEY, LPCSTR, DWORD, DWORD,
                                          const BYTE *, DWORD);
    typedef LONG(WINAPI *RegCloseKeyFn)(HKEY);
    RegCreateKeyExAFn pCreate;
    RegSetValueExAFn pSet;
    RegCloseKeyFn pClose;
    HKEY hk = NULL;
    char uninst_cmd[WAR_BYOA_MAX_PATH + 32];
    char quiet_cmd[WAR_BYOA_MAX_PATH + 48];
    char icon_path[WAR_BYOA_MAX_PATH + 64];
    DWORD one = 1u;

    if ((no_reg && *no_reg) || !port_dir || !*port_dir) {
        return;
    }
    advapi = LoadLibraryA("advapi32.dll");
    if (!advapi) {
        return;
    }
    pCreate = (RegCreateKeyExAFn)(void *)GetProcAddress(advapi,
                                                        "RegCreateKeyExA");
    pSet = (RegSetValueExAFn)(void *)GetProcAddress(advapi, "RegSetValueExA");
    pClose = (RegCloseKeyFn)(void *)GetProcAddress(advapi, "RegCloseKey");
    if (pCreate && pSet && pClose &&
        pCreate(HKEY_CURRENT_USER,
                "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\WarcraftOrcAndHumansForever",
                0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hk,
                NULL) == ERROR_SUCCESS) {
        const char *dname = "Warcraft Orc & Humans Forever";
        const char *dver = WAR_BYOA_VERSION;
        const char *pub = "Warcraft Forever (BYOA)";

        snprintf(uninst_cmd, sizeof(uninst_cmd), "\"%s\\%s\"", port_dir,
                 WAR_BYOA_UNINSTALLER_NAME);
        snprintf(quiet_cmd, sizeof(quiet_cmd), "\"%s\\%s\" --yes", port_dir,
                 WAR_BYOA_UNINSTALLER_NAME);
        snprintf(icon_path, sizeof(icon_path),
                 "%s\\Warcraft Orc & Humans Forever.exe", port_dir);

        pSet(hk, "DisplayName", 0, REG_SZ, (const BYTE *)dname,
             (DWORD)strlen(dname) + 1u);
        pSet(hk, "DisplayVersion", 0, REG_SZ, (const BYTE *)dver,
             (DWORD)strlen(dver) + 1u);
        pSet(hk, "Publisher", 0, REG_SZ, (const BYTE *)pub,
             (DWORD)strlen(pub) + 1u);
        pSet(hk, "InstallLocation", 0, REG_SZ, (const BYTE *)port_dir,
             (DWORD)strlen(port_dir) + 1u);
        pSet(hk, "DisplayIcon", 0, REG_SZ, (const BYTE *)icon_path,
             (DWORD)strlen(icon_path) + 1u);
        pSet(hk, "UninstallString", 0, REG_SZ, (const BYTE *)uninst_cmd,
             (DWORD)strlen(uninst_cmd) + 1u);
        pSet(hk, "QuietUninstallString", 0, REG_SZ, (const BYTE *)quiet_cmd,
             (DWORD)strlen(quiet_cmd) + 1u);
        pSet(hk, "NoModify", 0, REG_DWORD, (const BYTE *)&one, sizeof(one));
        pSet(hk, "NoRepair", 0, REG_DWORD, (const BYTE *)&one, sizeof(one));
        pClose(hk);
    }
    FreeLibrary(advapi);
#else
    (void)port_dir;
#endif
}

static void unregister_windows_uninstall_entry(void)
{
#ifdef _WIN32
    const char *no_reg = getenv("WAR_BYOA_NO_REGISTRY");
    HMODULE advapi;
    typedef LONG(WINAPI *RegDeleteKeyAFn)(HKEY, LPCSTR);
    RegDeleteKeyAFn pDel;

    if (no_reg && *no_reg) {
        return;
    }
    advapi = LoadLibraryA("advapi32.dll");
    if (!advapi) {
        return;
    }
    pDel = (RegDeleteKeyAFn)(void *)GetProcAddress(advapi, "RegDeleteKeyA");
    if (pDel) {
        pDel(HKEY_CURRENT_USER,
             "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\WarcraftOrcAndHumansForever");
    }
    FreeLibrary(advapi);
#endif
}

/* --- Main Install Routine --- */

WarByoaResult war_byoa_install(const WarByoaOptions *opts,
                               WarByoaInstallReport *report)
{
    char out_canon[WAR_BYOA_MAX_PATH];
    char out_data_dir[WAR_BYOA_MAX_PATH];
    char out_drivers_dir[WAR_BYOA_MAX_PATH];
    char out_data_war[WAR_BYOA_MAX_PATH];
    char src_file[WAR_BYOA_MAX_PATH];
    char dst_file[WAR_BYOA_MAX_PATH];
    WarByoaDetectedSource target_probe;
    WarByoaInstallMode eff_mode;
    ManifestDoc doc;
    ManifestDoc prev_doc;
    int has_prev_manifest = 0;
    time_t now;
    struct tm *tm_utc;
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
    memset(&doc, 0, sizeof(doc));
    memset(&prev_doc, 0, sizeof(prev_doc));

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

    /* Validate embedded payload if supplied */
    if (opts->payload_data && opts->payload_size > 0) {
        if (!war_byoa_payload_validate(opts->payload_data, opts->payload_size,
                                       NULL, NULL)) {
            report->code = WAR_BYOA_ERR_PAYLOAD;
            snprintf(report->message, sizeof(report->message),
                     "Embedded port payload failed integrity/safety validation.");
            return report->code;
        }
    }

    /* Determine effective install mode */
    if (opts->mode == WAR_BYOA_MODE_INTEGRATE ||
        opts->mode == WAR_BYOA_MODE_STANDALONE) {
        eff_mode = opts->mode;
    } else {
        /* AUTO: preserve existing install layout if manifest/exe present;
         * otherwise integrate cleanly if target is an original Warcraft dir. */
        char chk_m[WAR_BYOA_MAX_PATH];
        char chk_p[WAR_BYOA_MAX_PATH];
        char chk_exe[WAR_BYOA_MAX_PATH];
        ManifestDoc chk_doc;

        memset(&chk_doc, 0, sizeof(chk_doc));
        if (join_path(chk_p, sizeof(chk_p), report->output_dir,
                      WAR_BYOA_PORT_SUBDIR) &&
            join_path(chk_m, sizeof(chk_m), chk_p, WAR_BYOA_MANIFEST_NAME) &&
            file_exists_readable(chk_m, NULL)) {
            eff_mode = WAR_BYOA_MODE_INTEGRATE;
        } else if (join_path(chk_m, sizeof(chk_m), report->output_dir,
                             WAR_BYOA_MANIFEST_NAME) &&
                   file_exists_readable(chk_m, NULL) &&
                   read_manifest_v2(chk_m, &chk_doc) &&
                   chk_doc.mode == WAR_BYOA_MODE_STANDALONE) {
            eff_mode = WAR_BYOA_MODE_STANDALONE;
        } else if ((join_path(chk_m, sizeof(chk_m), report->output_dir,
                              "DATA\\" WAR_BYOA_MANIFEST_NAME) &&
                    file_exists_readable(chk_m, NULL)) ||
                   (join_path(chk_exe, sizeof(chk_exe), report->output_dir,
                              "Warcraft Orc & Humans Forever.exe") &&
                    file_exists_readable(chk_exe, NULL))) {
            eff_mode = WAR_BYOA_MODE_STANDALONE;
        } else if (paths_equal_ci(report->output_dir,
                                  report->source_val.game_dir) ||
                   war_byoa_probe_path(report->output_dir, &target_probe)) {
            eff_mode = WAR_BYOA_MODE_INTEGRATE;
        } else {
            eff_mode = WAR_BYOA_MODE_STANDALONE;
        }
        manifest_doc_free(&chk_doc);
    }
    report->effective_mode = eff_mode;

    if (eff_mode == WAR_BYOA_MODE_STANDALONE &&
        paths_equal_ci(report->source_val.game_dir, report->output_dir)) {
        report->code = WAR_BYOA_ERR_INVALID_ARG;
        snprintf(report->message, sizeof(report->message),
                 "Standalone mode cannot overwrite the source directory (%s). Choose Integrate mode or a separate folder.",
                 report->output_dir);
        return report->code;
    }

    if (eff_mode == WAR_BYOA_MODE_INTEGRATE) {
        if (!join_path(report->port_dir, sizeof(report->port_dir),
                       report->output_dir, WAR_BYOA_PORT_SUBDIR)) {
            report->code = WAR_BYOA_ERR_INVALID_ARG;
            snprintf(report->message, sizeof(report->message),
                     "Target path too long.");
            return report->code;
        }
    } else {
        snprintf(report->port_dir, sizeof(report->port_dir), "%s",
                 report->output_dir);
    }

    if (!join_path(out_data_dir, sizeof(out_data_dir), report->port_dir,
                   "DATA") ||
        !join_path(out_drivers_dir, sizeof(out_drivers_dir), report->port_dir,
                   "DRIVERS") ||
        !join_path(out_data_war, sizeof(out_data_war), out_data_dir,
                   "DATA.WAR") ||
        !join_path(report->manifest_path, sizeof(report->manifest_path),
                   report->port_dir, WAR_BYOA_MANIFEST_NAME)) {
        report->code = WAR_BYOA_ERR_INVALID_ARG;
        snprintf(report->message, sizeof(report->message),
                 "Output path too long.");
        return report->code;
    }

    /* Check previous manifest (if re-importing) */
    {
        char prev_mpath[WAR_BYOA_MAX_PATH];

        if (join_path(prev_mpath, sizeof(prev_mpath), report->port_dir,
                      WAR_BYOA_MANIFEST_NAME) &&
            file_exists_readable(prev_mpath, NULL)) {
            has_prev_manifest = read_manifest_v2(prev_mpath, &prev_doc);
        }
    }

    if (file_exists_readable(out_data_war, NULL)) {
        report->target_existed = 1;
        if (!opts->force && !opts->dry_run) {
            WarByoaValidation existing;

            if (war_byoa_validate_target(report->output_dir, &existing, 0, NULL,
                                         NULL) &&
                (opts->no_patch ||
                 existing.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN)) {
                report->target_val = existing;
                report->code = WAR_BYOA_ERR_EXISTS;
                snprintf(report->message, sizeof(report->message),
                         "Target already contains a valid %s installation at '%s'. Use --force to re-import.",
                         war_byoa_install_mode_name(eff_mode),
                         report->port_dir);
                manifest_doc_free(&prev_doc);
                return report->code;
            }
        }
    }

    if (!check_dir_writable(report->output_dir)) {
        report->code = WAR_BYOA_ERR_IO;
        snprintf(report->message, sizeof(report->message),
                 "No write permission for '%s'. Run as Administrator or choose a writable target folder.",
                 report->output_dir);
        manifest_doc_free(&prev_doc);
        return report->code;
    }

    if (opts->dry_run) {
        report->data_war_already_patched =
            (report->source_val.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN);
        report->data_war_patched =
            (!opts->no_patch && !report->data_war_already_patched);
        report->code = WAR_BYOA_OK;
        snprintf(report->message, sizeof(report->message),
                 "Dry run succeeded [%s]: %d DATA/*.WAR + %d DRIVERS/* validated (%s) -> target '%s'%s",
                 war_byoa_install_mode_name(eff_mode),
                 report->source_val.war_files_valid,
                 report->source_val.driver_files_valid,
                 war_byoa_source_kind_name(report->source_val.kind),
                 report->port_dir,
                 report->target_existed ? " (existing install, --force to update)"
                                        : "");
        manifest_doc_free(&prev_doc);
        return WAR_BYOA_OK;
    }

    /* Populate manifest metadata */
    doc.version = 2;
    doc.mode = eff_mode;
    snprintf(doc.installer_version, sizeof(doc.installer_version), "%s",
             WAR_BYOA_VERSION);
    now = time(NULL);
    tm_utc = gmtime(&now);
    if (tm_utc) {
        snprintf(doc.installed_at_utc, sizeof(doc.installed_at_utc),
                 "%04u-%02u-%02uT%02u:%02u:%02uZ",
                 (unsigned)(tm_utc->tm_year + 1900) % 10000u,
                 (unsigned)(tm_utc->tm_mon + 1) % 100u,
                 (unsigned)tm_utc->tm_mday % 100u,
                 (unsigned)tm_utc->tm_hour % 100u,
                 (unsigned)tm_utc->tm_min % 100u,
                 (unsigned)tm_utc->tm_sec % 100u);
    } else {
        snprintf(doc.installed_at_utc, sizeof(doc.installed_at_utc),
                 "unknown");
    }
    snprintf(doc.source_edition, sizeof(doc.source_edition), "%s",
             war_byoa_source_kind_name(report->source_val.kind));
    {
        WarByoaDetectedSource sdet;

        if (war_byoa_probe_path(opts->source_path, &sdet)) {
            snprintf(doc.source_root, sizeof(doc.source_root), "%s",
                     sdet.root_path);
        } else {
            snprintf(doc.source_root, sizeof(doc.source_root), "%s",
                     report->source_val.game_dir);
        }
    }
    snprintf(doc.source_game_dir, sizeof(doc.source_game_dir), "%s",
             report->source_val.game_dir);
    snprintf(doc.target_root, sizeof(doc.target_root), "%s", report->output_dir);
    snprintf(doc.port_dir, sizeof(doc.port_dir), "%s", report->port_dir);
    snprintf(doc.source_data_war_sha256, sizeof(doc.source_data_war_sha256),
             "%s", report->source_val.data_war_sha256);
    doc.war_exe_v122h = report->source_val.war_exe_v122h;

    if (has_prev_manifest && prev_doc.backup_count > 0) {
        int b;

        for (b = 0; b < prev_doc.backup_count; b++) {
            manifest_add_backup(&doc, prev_doc.backups[b].orig_path,
                                prev_doc.backups[b].orig_scope,
                                prev_doc.backups[b].backup_rel,
                                prev_doc.backups[b].sha256);
            record_rel_subdirs(&doc, prev_doc.backups[b].backup_rel,
                               MANIFEST_SCOPE_PORT);
        }
        manifest_add_dir(&doc, WAR_BYOA_BACKUP_DIR, MANIFEST_SCOPE_PORT);
    }

    if (eff_mode == WAR_BYOA_MODE_INTEGRATE) {
        int port_dir_preexisted = dir_exists(report->port_dir);

        if (!ensure_dir_recursive(out_data_dir)) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to create '%s'.", out_data_dir);
            goto fail;
        }
        if (!port_dir_preexisted ||
            (has_prev_manifest && prev_doc.mode == WAR_BYOA_MODE_INTEGRATE)) {
            manifest_add_dir(&doc, WAR_BYOA_PORT_SUBDIR, MANIFEST_SCOPE_ROOT);
        }
        manifest_add_dir(&doc, "DATA", MANIFEST_SCOPE_PORT);
    } else {
        if (!ensure_dir_recursive(out_data_dir) ||
            !ensure_dir_recursive(out_drivers_dir)) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to create DATA/ and DRIVERS/ under '%s'.",
                     report->port_dir);
            goto fail;
        }
        manifest_add_dir(&doc, "DATA", MANIFEST_SCOPE_PORT);
        manifest_add_dir(&doc, "DRIVERS", MANIFEST_SCOPE_PORT);
    }

    /* Extract embedded port payload (or copy port runtime if supplied) */
    if (opts->payload_data && opts->payload_size > 0) {
        if (!extract_payload_to_port_dir(
                opts->payload_data, opts->payload_size, report->port_dir,
                report->output_dir, &doc, has_prev_manifest ? &prev_doc : NULL,
                report, opts)) {
            report->code = WAR_BYOA_ERR_PAYLOAD;
            snprintf(report->message, sizeof(report->message),
                     "Failed to extract embedded port files to '%s'.",
                     report->port_dir);
            goto fail;
        }
    } else if (opts->port_source_dir && *opts->port_source_dir) {
        if (!copy_port_runtime_from_dir(
                opts->port_source_dir, report->port_dir, report->output_dir,
                &doc, has_prev_manifest ? &prev_doc : NULL, report, opts)) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to copy port runtime files to '%s'.",
                     report->port_dir);
            goto fail;
        }
    }

    /* Copy & optionally patch DATA.WAR */
    {
        size_t raw_size = 0;
        unsigned char *raw;
        char sha[65];

        if (!join_path(src_file, sizeof(src_file), report->source_val.game_dir,
                       "DATA\\DATA.WAR")) {
            report->code = WAR_BYOA_ERR_INVALID_ARG;
            snprintf(report->message, sizeof(report->message),
                     "Source path too long.");
            goto fail;
        }
        raw = war_read_file(src_file, &raw_size);
        if (!raw) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to read source DATA\\DATA.WAR.");
            goto fail;
        }
        if (!backup_existing_if_untracked(
                &doc, has_prev_manifest ? &prev_doc : NULL, report->port_dir,
                report->output_dir, "DATA\\DATA.WAR", MANIFEST_SCOPE_PORT,
                &report->backups_created)) {
            free(raw);
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to back up existing DATA\\DATA.WAR.");
            goto fail;
        }
        if (opts->no_patch) {
            if (!write_bytes_atomic(out_data_war, raw, raw_size)) {
                free(raw);
                report->code = WAR_BYOA_ERR_IO;
                snprintf(report->message, sizeof(report->message),
                         "Failed to write DATA\\DATA.WAR to target.");
                goto fail;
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
                goto fail;
            }
            if (!write_bytes_atomic(out_data_war, patched, patched_size)) {
                free(patched);
                free(raw);
                report->code = WAR_BYOA_ERR_IO;
                snprintf(report->message, sizeof(report->message),
                         "Failed to write patched DATA\\DATA.WAR to target.");
                goto fail;
            }
            report->data_war_already_patched = already;
            report->data_war_patched = !already;
            free(patched);
        }
        free(raw);
        report->files_copied++;
        war_byoa_sha256_file(out_data_war, sha, NULL);
        manifest_add_file(&doc, "DATA\\DATA.WAR", MANIFEST_SCOPE_PORT,
                          "patched_data_war", sha);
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

    if (eff_mode == WAR_BYOA_MODE_INTEGRATE) {
        /* Write byoa-assets.cfg pointing to untouched original asset dir */
        char asset_rel[WAR_BYOA_MAX_PATH];
        char cfg_path[WAR_BYOA_MAX_PATH];
        char cfg_buf[WAR_BYOA_MAX_PATH + 128];
        char sha[65];

        compute_relative_path(report->port_dir, report->source_val.game_dir,
                              asset_rel, sizeof(asset_rel));
        snprintf(doc.asset_dir, sizeof(doc.asset_dir), "%s", asset_rel);

        if (!join_path(cfg_path, sizeof(cfg_path), report->port_dir,
                       WAR_BYOA_ASSETS_CFG_NAME)) {
            report->code = WAR_BYOA_ERR_INVALID_ARG;
            goto fail;
        }
        if (!backup_existing_if_untracked(
                &doc, has_prev_manifest ? &prev_doc : NULL, report->port_dir,
                report->output_dir, WAR_BYOA_ASSETS_CFG_NAME,
                MANIFEST_SCOPE_PORT, &report->backups_created)) {
            report->code = WAR_BYOA_ERR_IO;
            goto fail;
        }
        snprintf(cfg_buf, sizeof(cfg_buf),
                 "# Auto-generated by Warcraft Orc & Humans Forever BYOA Installer\n"
                 "asset_dir=%s\n",
                 asset_rel);
        if (!write_bytes_atomic(cfg_path, (const unsigned char *)cfg_buf,
                                strlen(cfg_buf))) {
            report->code = WAR_BYOA_ERR_IO;
            snprintf(report->message, sizeof(report->message),
                     "Failed to write %s.", WAR_BYOA_ASSETS_CFG_NAME);
            goto fail;
        }
        war_byoa_sha256_file(cfg_path, sha, NULL);
        manifest_add_file(&doc, WAR_BYOA_ASSETS_CFG_NAME, MANIFEST_SCOPE_PORT,
                          "config", sha);

        if (!opts->no_launcher) {
            char bat_path[WAR_BYOA_MAX_PATH];
            char ubat_path[WAR_BYOA_MAX_PATH];
            static const char bat_body[] =
                "@echo off\r\n"
                "cd /d \"%~dp0" WAR_BYOA_PORT_SUBDIR "\"\r\n"
                "start \"\" \"Warcraft Orc & Humans Forever.exe\"\r\n";
            static const char ubat_body[] =
                "@echo off\r\n"
                "start \"\" \"%~dp0" WAR_BYOA_PORT_SUBDIR "\\" WAR_BYOA_UNINSTALLER_NAME "\"\r\n";

            if (join_path(bat_path, sizeof(bat_path), report->output_dir,
                          WAR_BYOA_LAUNCHER_NAME)) {
                if (!backup_existing_if_untracked(
                        &doc, has_prev_manifest ? &prev_doc : NULL,
                        report->port_dir, report->output_dir,
                        WAR_BYOA_LAUNCHER_NAME, MANIFEST_SCOPE_ROOT,
                        &report->backups_created) ||
                    !write_bytes_atomic(bat_path,
                                        (const unsigned char *)bat_body,
                                        sizeof(bat_body) - 1u)) {
                    report->code = WAR_BYOA_ERR_IO;
                    snprintf(report->message, sizeof(report->message),
                             "Failed to write launcher '%s'.", bat_path);
                    goto fail;
                }
                war_byoa_sha256_file(bat_path, sha, NULL);
                manifest_add_file(&doc, WAR_BYOA_LAUNCHER_NAME,
                                  MANIFEST_SCOPE_ROOT, "launcher", sha);
                snprintf(report->launcher_path, sizeof(report->launcher_path),
                         "%s", bat_path);
            }

            if (join_path(ubat_path, sizeof(ubat_path), report->output_dir,
                          WAR_BYOA_UNINSTALL_LAUNCHER_NAME)) {
                if (!backup_existing_if_untracked(
                        &doc, has_prev_manifest ? &prev_doc : NULL,
                        report->port_dir, report->output_dir,
                        WAR_BYOA_UNINSTALL_LAUNCHER_NAME, MANIFEST_SCOPE_ROOT,
                        &report->backups_created) ||
                    !write_bytes_atomic(ubat_path,
                                        (const unsigned char *)ubat_body,
                                        sizeof(ubat_body) - 1u)) {
                    report->code = WAR_BYOA_ERR_IO;
                    snprintf(report->message, sizeof(report->message),
                             "Failed to write uninstaller launcher '%s'.",
                             ubat_path);
                    goto fail;
                }
                war_byoa_sha256_file(ubat_path, sha, NULL);
                manifest_add_file(&doc, WAR_BYOA_UNINSTALL_LAUNCHER_NAME,
                                  MANIFEST_SCOPE_ROOT, "uninstaller_launcher",
                                  sha);
            }
        }
    } else {
        /* Standalone mode: copy 39 FLIC .WAR files + 19 DRIVERS\* */
        snprintf(doc.asset_dir, sizeof(doc.asset_dir), ".");

        for (i = 1; i < WAR_BYOA_WAR_FILE_COUNT; i++) {
            char rel[128];
            char sha[65];
            size_t copied = 0;

            snprintf(rel, sizeof(rel), "DATA\\%s", k_war_files[i]);
            if (!join_path(src_file, sizeof(src_file),
                           report->source_val.game_dir, rel) ||
                !join_path(dst_file, sizeof(dst_file), report->port_dir, rel) ||
                !copy_file_atomic(src_file, dst_file, &copied)) {
                report->code = WAR_BYOA_ERR_IO;
                snprintf(report->message, sizeof(report->message),
                         "Failed to copy %s", rel);
                goto fail;
            }
            war_byoa_sha256_file(dst_file, sha, NULL);
            manifest_add_file(&doc, rel, MANIFEST_SCOPE_PORT, "imported_asset",
                              sha);
            report->files_copied++;
            if (opts->verbose) {
                emit_log(opts->log_cb, opts->log_user, 0,
                         "  [IMPORT] %s (%u bytes)", rel, (unsigned)copied);
            }
        }

        for (i = 0; i < WAR_BYOA_DRIVER_FILE_COUNT; i++) {
            char rel[128];
            char sha[65];
            size_t copied = 0;

            snprintf(rel, sizeof(rel), "DRIVERS\\%s", k_driver_files[i]);
            if (!join_path(src_file, sizeof(src_file),
                           report->source_val.game_dir, rel) ||
                !join_path(dst_file, sizeof(dst_file), report->port_dir, rel) ||
                !copy_file_atomic(src_file, dst_file, &copied)) {
                report->code = WAR_BYOA_ERR_IO;
                snprintf(report->message, sizeof(report->message),
                         "Failed to copy %s", rel);
                goto fail;
            }
            war_byoa_sha256_file(dst_file, sha, NULL);
            manifest_add_file(&doc, rel, MANIFEST_SCOPE_PORT, "imported_asset",
                              sha);
            report->files_copied++;
            if (opts->verbose) {
                emit_log(opts->log_cb, opts->log_user, 0,
                         "  [IMPORT] %s (%u bytes)", rel, (unsigned)copied);
            }
        }
    }

    if (!war_byoa_validate_target(report->output_dir, &report->target_val, 0,
                                  NULL, NULL)) {
        report->code = WAR_BYOA_ERR_VALIDATION;
        snprintf(report->message, sizeof(report->message),
                 "Post-install verification failed: %s",
                 report->target_val.first_issue);
        goto fail;
    }
    if (!opts->no_patch &&
        report->target_val.data_war_status != WAR_BYOA_DATA_PATCHED_5BTN) {
        report->code = WAR_BYOA_ERR_PATCH;
        snprintf(report->message, sizeof(report->message),
                 "Post-install verification: DATA.WAR does not expose 5-button menu.");
        goto fail;
    }

    doc.war_files = report->target_val.war_files_valid;
    doc.driver_files = report->target_val.driver_files_valid;
    snprintf(doc.installed_data_war_sha256,
             sizeof(doc.installed_data_war_sha256), "%s",
             report->target_val.data_war_sha256);
    doc.multiplayer_patched =
        (report->target_val.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN &&
         !opts->no_patch);

    manifest_add_file(&doc, WAR_BYOA_MANIFEST_NAME, MANIFEST_SCOPE_PORT,
                      "manifest", "");

    if (!write_manifest_v2(report->manifest_path, &doc)) {
        report->code = WAR_BYOA_ERR_IO;
        snprintf(report->message, sizeof(report->message),
                 "Failed to write install manifest '%s'.",
                 report->manifest_path);
        goto fail;
    }
    {
        char uninst_probe[WAR_BYOA_MAX_PATH];

        if (join_path(uninst_probe, sizeof(uninst_probe), report->port_dir,
                      WAR_BYOA_UNINSTALLER_NAME) &&
            file_exists_readable(uninst_probe, NULL)) {
            register_windows_uninstall_entry(report->port_dir);
        }
    }

    report->code = WAR_BYOA_OK;
    if (eff_mode == WAR_BYOA_MODE_INTEGRATE) {
        snprintf(report->message, sizeof(report->message),
                 "Integrated cleanly into '%s' (%s): %d port files + patched DATA.WAR (%s -> original files untouched).",
                 report->port_dir,
                 war_byoa_source_kind_name(report->source_val.kind),
                 report->payload_files_extracted,
                 report->data_war_patched ? "5-button patch applied"
                                          : "already patched");
    } else {
        snprintf(report->message, sizeof(report->message),
                 "Imported %d assets (%d DATA + %d DRIVERS) + %d port files from %s to '%s'.",
                 report->files_copied, report->target_val.war_files_valid,
                 report->target_val.driver_files_valid,
                 report->payload_files_extracted,
                 war_byoa_source_kind_name(report->source_val.kind),
                 report->port_dir);
    }

    manifest_doc_free(&doc);
    manifest_doc_free(&prev_doc);
    return WAR_BYOA_OK;

fail:
    manifest_doc_free(&doc);
    manifest_doc_free(&prev_doc);
    return report->code;
}

/* --- Uninstaller & Original State Restoration --- */

static int is_protected_original_rel(const char *rel, ManifestScope scope,
                                     WarByoaInstallMode mode)
{
    if (!rel || !*rel) {
        return 1;
    }
    if (scope == MANIFEST_SCOPE_ROOT && mode == WAR_BYOA_MODE_INTEGRATE) {
        if (str_starts_with_ci(rel, "DATA\\") ||
            str_starts_with_ci(rel, "DRIVERS\\") ||
            str_starts_with_ci(rel, "DOSBOX\\") ||
            str_starts_with_ci(rel, "Data\\") ||
            str_starts_with_ci(rel, "dos\\") ||
            str_starts_with_ci(rel, "Warcraft.app\\") ||
            str_starts_with_ci(rel, "cloud_saves\\") ||
            paths_equal_ci(rel, "WAR.EXE") ||
            paths_equal_ci(rel, "CONFIG.WAR") ||
            paths_equal_ci(rel, "PATH.WAR") ||
            paths_equal_ci(rel, "PREFS.WAR") ||
            paths_equal_ci(rel, "DOS4GW.EXE") ||
            paths_equal_ci(rel, "SETUP.EXE") ||
            paths_equal_ci(rel, "WAR_EDIT.EXE") ||
            paths_equal_ci(rel, "WAR_EDIT.TXT") ||
            paths_equal_ci(rel, "README.TXT") ||
            paths_equal_ci(rel, "EULA.txt") ||
            paths_equal_ci(rel, "Warcraft.bat") ||
            paths_equal_ci(rel, "WAR1.BIN") ||
            paths_equal_ci(rel, "WAR1.CUE") ||
            str_starts_with_ci(rel, "gog") ||
            str_starts_with_ci(rel, "unins000")) {
            return 1;
        }
    }
    if (paths_equal_ci(rel, "WAR.EXE") ||
        paths_equal_ci(rel, "DOS4GW.EXE") ||
        paths_equal_ci(rel, "Warcraft.bat")) {
        return 1;
    }
    return 0;
}

static int remove_empty_dir(const char *path)
{
    if (!dir_exists(path)) {
        return 0;
    }
#ifdef _WIN32
    return RemoveDirectoryA(path) != 0;
#else
    return rmdir(path) == 0;
#endif
}

static int remove_saves_dir_recursive(const char *saves_dir, int dry_run,
                                      int *files_removed, int *dirs_removed)
{
#ifdef _WIN32
    char pattern[WAR_BYOA_MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;

    if (!dir_exists(saves_dir)) {
        return 1;
    }
    if (!join_path(pattern, sizeof(pattern), saves_dir, "*")) {
        return 0;
    }
    h = FindFirstFileA(pattern, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            char sub[WAR_BYOA_MAX_PATH];

            if (strcmp(fd.cFileName, ".") == 0 ||
                strcmp(fd.cFileName, "..") == 0) {
                continue;
            }
            if (!join_path(sub, sizeof(sub), saves_dir, fd.cFileName)) {
                FindClose(h);
                return 0;
            }
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                remove_saves_dir_recursive(sub, dry_run, files_removed,
                                           dirs_removed);
            } else {
                if (!dry_run && remove(sub) == 0 && files_removed) {
                    (*files_removed)++;
                }
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    if (!dry_run && remove_empty_dir(saves_dir) && dirs_removed) {
        (*dirs_removed)++;
    }
#else
    (void)saves_dir;
    (void)dry_run;
    (void)files_removed;
    (void)dirs_removed;
#endif
    return 1;
}

static int check_is_self_exe(const char *full_path, char *out_self, size_t cap)
{
#ifdef _WIN32
    char self[WAR_BYOA_MAX_PATH];
    char canon_full[WAR_BYOA_MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, self, sizeof(self));

    if (n > 0 && n < sizeof(self)) {
        canonicalize_path(full_path, canon_full, sizeof(canon_full));
        if (paths_equal_ci(self, canon_full)) {
            if (out_self && cap > 0) {
                snprintf(out_self, cap, "%s", self);
            }
            return 1;
        }
    }
#else
    (void)full_path;
    (void)out_self;
    (void)cap;
#endif
    return 0;
}

WarByoaResult war_byoa_uninstall(const WarByoaUninstallOptions *opts,
                                 WarByoaUninstallReport *report)
{
    char mpath[WAR_BYOA_MAX_PATH];
    char port_dir_found[WAR_BYOA_MAX_PATH];
    ManifestDoc doc;
    char saves_path[WAR_BYOA_MAX_PATH];
    int i;

    if (!opts || !report || !opts->target_dir || !*opts->target_dir) {
        if (report) {
            memset(report, 0, sizeof(*report));
            report->code = WAR_BYOA_ERR_INVALID_ARG;
            snprintf(report->message, sizeof(report->message),
                     "Missing target directory.");
        }
        return WAR_BYOA_ERR_INVALID_ARG;
    }

    memset(report, 0, sizeof(*report));
    memset(&doc, 0, sizeof(doc));

    if (!war_byoa_find_manifest(opts->target_dir, mpath, sizeof(mpath),
                                port_dir_found, sizeof(port_dir_found))) {
        report->code = WAR_BYOA_ERR_NOT_FOUND;
        snprintf(report->message, sizeof(report->message),
                 "No BYOA install manifest (%s) found under '%s'. Refusing to delete untracked files.",
                 WAR_BYOA_MANIFEST_NAME, opts->target_dir);
        return report->code;
    }
    snprintf(report->manifest_path, sizeof(report->manifest_path), "%s",
             mpath);

    if (!read_manifest_v2(mpath, &doc) || doc.version < 2) {
        /* Refuse blind deletion if manifest isn't a valid v2 manifest */
        manifest_doc_free(&doc);
        report->code = WAR_BYOA_ERR_MANIFEST;
        snprintf(report->message, sizeof(report->message),
                 "Manifest '%s' is missing v2 file list; cannot safely uninstall.",
                 mpath);
        return report->code;
    }

    if (!doc.port_dir[0]) {
        snprintf(doc.port_dir, sizeof(doc.port_dir), "%s", port_dir_found);
    }
    if (!doc.target_root[0]) {
        if (doc.mode == WAR_BYOA_MODE_INTEGRATE) {
            parent_dir(doc.port_dir, doc.target_root, sizeof(doc.target_root));
        } else {
            snprintf(doc.target_root, sizeof(doc.target_root), "%s",
                     doc.port_dir);
        }
    }

    report->effective_mode = doc.mode;
    canonicalize_path(doc.target_root, report->target_root,
                      sizeof(report->target_root));
    canonicalize_path(doc.port_dir, report->port_dir, sizeof(report->port_dir));

    /* Validate every path in manifest before touching disk */
    for (i = 0; i < doc.file_count; i++) {
        if (!is_safe_rel_path(doc.files[i].path) ||
            is_protected_original_rel(doc.files[i].path, doc.files[i].scope,
                                      doc.mode)) {
            report->code = WAR_BYOA_ERR_MANIFEST;
            snprintf(report->message, sizeof(report->message),
                     "Refused unsafe or protected manifest entry: %s",
                     doc.files[i].path);
            manifest_doc_free(&doc);
            return report->code;
        }
    }

    if (opts->dry_run) {
        int would_remove = 0;

        for (i = 0; i < doc.file_count; i++) {
            const char *base = (doc.files[i].scope == MANIFEST_SCOPE_ROOT)
                                   ? report->target_root
                                   : report->port_dir;
            char full[WAR_BYOA_MAX_PATH];

            if (join_path(full, sizeof(full), base, doc.files[i].path) &&
                file_exists_readable(full, NULL)) {
                would_remove++;
            }
        }
        report->files_removed = would_remove;
        report->backups_restored = doc.backup_count;
        if (join_path(saves_path, sizeof(saves_path), report->port_dir,
                      "saves") &&
            dir_exists(saves_path) && !opts->purge_saves) {
            report->saves_preserved = 1;
        }
        report->code = WAR_BYOA_OK;
        snprintf(report->message, sizeof(report->message),
                 "Dry run uninstall [%s]: would remove %d port files, restore %d backups from '%s' (original assets untouched).",
                 war_byoa_install_mode_name(doc.mode), would_remove,
                 doc.backup_count, report->port_dir);
        manifest_doc_free(&doc);
        return WAR_BYOA_OK;
    }

    /* 1. Delete manifest-tracked files (except running self-exe & manifest) */
    for (i = 0; i < doc.file_count; i++) {
        const char *base = (doc.files[i].scope == MANIFEST_SCOPE_ROOT)
                               ? report->target_root
                               : report->port_dir;
        char full[WAR_BYOA_MAX_PATH];
        char self_exe[WAR_BYOA_MAX_PATH];

        if (!join_path(full, sizeof(full), base, doc.files[i].path)) {
            continue;
        }
        if (paths_equal_ci(full, report->manifest_path)) {
            continue;
        }
        if (check_is_self_exe(full, self_exe, sizeof(self_exe))) {
            report->self_delete_needed = 1;
            snprintf(report->self_exe_path, sizeof(report->self_exe_path),
                     "%s", self_exe);
            snprintf(report->self_dir_path, sizeof(report->self_dir_path),
                     "%s", report->port_dir);
            continue;
        }
        if (file_exists_readable(full, NULL)) {
            if (remove(full) == 0) {
                report->files_removed++;
                if (opts->verbose) {
                    emit_log(opts->log_cb, opts->log_user, 0,
                             "  [REMOVE] %s", full);
                }
            }
        }
    }

    /* 2. Restore any backed-up pre-existing files */
    for (i = 0; i < doc.backup_count; i++) {
        const ManifestBackupRec *b = &doc.backups[i];
        const char *dst_base = (b->orig_scope == MANIFEST_SCOPE_ROOT)
                                   ? report->target_root
                                   : report->port_dir;
        char bak_full[WAR_BYOA_MAX_PATH];
        char dst_full[WAR_BYOA_MAX_PATH];
        char dst_parent[WAR_BYOA_MAX_PATH];

        if (!is_safe_rel_path(b->orig_path) ||
            !is_safe_rel_path(b->backup_rel)) {
            continue;
        }
        if (!join_path(bak_full, sizeof(bak_full), report->port_dir,
                       b->backup_rel) ||
            !join_path(dst_full, sizeof(dst_full), dst_base, b->orig_path)) {
            continue;
        }
        if (file_exists_readable(bak_full, NULL)) {
            parent_dir(dst_full, dst_parent, sizeof(dst_parent));
            ensure_dir_recursive(dst_parent);
            if (copy_file_atomic(bak_full, dst_full, NULL)) {
                remove(bak_full);
                report->backups_restored++;
                if (opts->verbose) {
                    emit_log(opts->log_cb, opts->log_user, 0,
                             "  [RESTORE] %s", dst_full);
                }
            }
        }
    }

    /* 3. Optionally purge saves\ or preserve them */
    if (join_path(saves_path, sizeof(saves_path), report->port_dir, "saves") &&
        dir_exists(saves_path)) {
        if (opts->purge_saves) {
            remove_saves_dir_recursive(saves_path, 0, &report->files_removed,
                                       &report->dirs_removed);
        } else {
            report->saves_preserved = 1;
        }
    }

    /* 4. Remove the manifest file itself */
    if (file_exists_readable(report->manifest_path, NULL) &&
        remove(report->manifest_path) == 0) {
        report->files_removed++;
    }

    /* 5. Remove empty created directories deepest-first */
    for (i = doc.dir_count - 1; i >= 0; i--) {
        const char *base = (doc.dirs[i].scope == MANIFEST_SCOPE_ROOT)
                               ? report->target_root
                               : report->port_dir;
        char full[WAR_BYOA_MAX_PATH];

        if (!is_safe_rel_path(doc.dirs[i].path)) {
            continue;
        }
        if (join_path(full, sizeof(full), base, doc.dirs[i].path) &&
            remove_empty_dir(full)) {
            report->dirs_removed++;
            if (opts->verbose) {
                emit_log(opts->log_cb, opts->log_user, 0, "  [RMDIR] %s",
                         full);
            }
        }
    }
    if (doc.mode == WAR_BYOA_MODE_INTEGRATE && !report->self_delete_needed) {
        if (remove_empty_dir(report->port_dir)) {
            report->dirs_removed++;
        }
    }
    unregister_windows_uninstall_entry();

    report->code = WAR_BYOA_OK;
    snprintf(report->message, sizeof(report->message),
             "Uninstalled cleanly (%d files removed, %d backups restored, %d empty dirs removed%s). Original Warcraft files remain untouched.",
             report->files_removed, report->backups_restored,
             report->dirs_removed,
             report->saves_preserved ? ", user saves preserved" : "");
    manifest_doc_free(&doc);
    return WAR_BYOA_OK;
}

int war_byoa_schedule_self_delete(const char *exe_path, const char *dir_path)
{
#ifdef _WIN32
    char cmd_line[WAR_BYOA_MAX_PATH * 3];
    char work_dir[WAR_BYOA_MAX_PATH];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    DWORD tlen;

    if (!exe_path || !*exe_path) {
        return 0;
    }
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    tlen = GetTempPathA((DWORD)sizeof(work_dir), work_dir);
    if (tlen == 0 || tlen >= sizeof(work_dir)) {
        snprintf(work_dir, sizeof(work_dir), "C:\\");
    }

    if (dir_path && *dir_path) {
        snprintf(cmd_line, sizeof(cmd_line),
                 "cmd.exe /c ping -n 2 127.0.0.1 >nul & del /f /q \"%s\" & rmdir \"%s\" 2>nul",
                 exe_path, dir_path);
    } else {
        snprintf(cmd_line, sizeof(cmd_line),
                 "cmd.exe /c ping -n 2 127.0.0.1 >nul & del /f /q \"%s\"",
                 exe_path);
    }
    if (!CreateProcessA(NULL, cmd_line, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                        NULL, work_dir, &si, &pi)) {
        return 0;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
#else
    (void)exe_path;
    (void)dir_path;
    return 0;
#endif
}
