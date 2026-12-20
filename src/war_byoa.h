#ifndef WAR_BYOA_H
#define WAR_BYOA_H

#include <stddef.h>
#include <stdint.h>

#define WAR_BYOA_VERSION "0.7.2"
#define WAR_BYOA_MAX_PATH 1024
#define WAR_BYOA_MAX_SOURCES 16
#define WAR_BYOA_WAR_FILE_COUNT 40
#define WAR_BYOA_DRIVER_FILE_COUNT 19

#define WAR_BYOA_ORIG_WAR_EXE_SIZE 319291u
#define WAR_BYOA_ORIG_WAR_EXE_SHA256 \
    "1E966220BF09AB007C49C5EA5EBC42EB494F5CF2F74F894D3969B6115DF8D8A9"
#define WAR_BYOA_ORIG_DATA_WAR_SIZE 12852768u
#define WAR_BYOA_ORIG_DATA_WAR_SHA256 \
    "B3ECC3794D4AA0AB09E83054CE9F47DEB0FFFEEC929777E66BC47BFE9A435B64"

#define WAR_BYOA_PORT_SUBDIR "Warcraft Forever"
#define WAR_BYOA_LAUNCHER_NAME "Play Warcraft Forever.bat"
#define WAR_BYOA_UNINSTALL_LAUNCHER_NAME "Uninstall Warcraft Forever.bat"
#define WAR_BYOA_UNINSTALLER_NAME "uninstall.exe"
#define WAR_BYOA_ASSETS_CFG_NAME "byoa-assets.cfg"
#define WAR_BYOA_MANIFEST_NAME ".byoa-manifest.json"
#define WAR_BYOA_BACKUP_DIR ".byoa-backup"

typedef enum {
    WAR_BYOA_SOURCE_UNKNOWN = 0,
    WAR_BYOA_SOURCE_GOG,
    WAR_BYOA_SOURCE_BATTLENET,
    WAR_BYOA_SOURCE_MANUAL
} WarByoaSourceKind;

typedef enum {
    WAR_BYOA_DATA_INVALID = 0,
    WAR_BYOA_DATA_ORIGINAL_122H,
    WAR_BYOA_DATA_PATCHED_5BTN,
    WAR_BYOA_DATA_CUSTOM_VALID
} WarByoaDataStatus;

typedef enum {
    WAR_BYOA_MODE_AUTO = 0,
    WAR_BYOA_MODE_INTEGRATE = 1,
    WAR_BYOA_MODE_STANDALONE = 2
} WarByoaInstallMode;

typedef enum {
    WAR_BYOA_OK = 0,
    WAR_BYOA_ERR_INVALID_ARG = 1,
    WAR_BYOA_ERR_NOT_FOUND = 2,
    WAR_BYOA_ERR_VALIDATION = 3,
    WAR_BYOA_ERR_EXISTS = 4,
    WAR_BYOA_ERR_IO = 5,
    WAR_BYOA_ERR_PATCH = 6,
    WAR_BYOA_ERR_PAYLOAD = 7,
    WAR_BYOA_ERR_MANIFEST = 8
} WarByoaResult;

typedef struct {
    WarByoaSourceKind kind;
    char root_path[WAR_BYOA_MAX_PATH];
    char game_dir[WAR_BYOA_MAX_PATH];
    char label[128];
} WarByoaDetectedSource;

typedef struct {
    int valid;
    WarByoaSourceKind kind;
    char game_dir[WAR_BYOA_MAX_PATH];

    int data_war_ok;
    size_t data_war_size;
    uint32_t data_war_entries;
    char data_war_sha256[65];
    WarByoaDataStatus data_war_status;

    int war_exe_present;
    int war_exe_v122h;
    size_t war_exe_size;
    char war_exe_sha256[65];

    int war_files_present;
    int war_files_valid;
    int war_files_total;

    int driver_files_present;
    int driver_files_valid;
    int driver_files_total;
    int opl_present;

    int missing_count;
    int corrupt_count;
    char first_issue[512];
} WarByoaValidation;

typedef void (*WarByoaLogFn)(void *user, int level, const char *msg);

typedef struct {
    const char *source_path;
    const char *output_dir;
    int dry_run;
    int force;
    int no_patch;
    int verbose;
    WarByoaLogFn log_cb;
    void *log_user;

    WarByoaInstallMode mode;
    int no_launcher;
    const unsigned char *payload_data;
    size_t payload_size;
    const char *port_source_dir;
} WarByoaOptions;

typedef struct {
    WarByoaResult code;
    WarByoaValidation source_val;
    WarByoaValidation target_val;
    int target_existed;
    int data_war_patched;
    int data_war_already_patched;
    int files_copied;
    char output_dir[WAR_BYOA_MAX_PATH];
    char manifest_path[WAR_BYOA_MAX_PATH];
    char message[1536];

    WarByoaInstallMode effective_mode;
    char port_dir[WAR_BYOA_MAX_PATH];
    char launcher_path[WAR_BYOA_MAX_PATH];
    int payload_files_extracted;
    int backups_created;
} WarByoaInstallReport;

typedef struct {
    const char *target_dir;
    int dry_run;
    int purge_saves;
    int verbose;
    WarByoaLogFn log_cb;
    void *log_user;
} WarByoaUninstallOptions;

typedef struct {
    WarByoaResult code;
    WarByoaInstallMode effective_mode;
    char target_root[WAR_BYOA_MAX_PATH];
    char port_dir[WAR_BYOA_MAX_PATH];
    char manifest_path[WAR_BYOA_MAX_PATH];
    int files_removed;
    int backups_restored;
    int dirs_removed;
    int saves_preserved;
    int self_delete_needed;
    char self_exe_path[WAR_BYOA_MAX_PATH];
    char self_dir_path[WAR_BYOA_MAX_PATH];
    char message[1536];
} WarByoaUninstallReport;

const char *war_byoa_source_kind_name(WarByoaSourceKind kind);
const char *war_byoa_data_status_name(WarByoaDataStatus status);
const char *war_byoa_install_mode_name(WarByoaInstallMode mode);
const char *war_byoa_war_filename(int index);
const char *war_byoa_driver_filename(int index);

void war_byoa_sha256_bytes(const unsigned char *data, size_t len,
                           uint8_t out_hash[32]);
void war_byoa_sha256_to_hex(const uint8_t hash[32], char out_hex[65]);
int war_byoa_sha256_file(const char *path, char out_hex[65], size_t *out_size);

int war_byoa_probe_path(const char *path, WarByoaDetectedSource *out);
int war_byoa_discover_sources(WarByoaDetectedSource *out, int max_out);

int war_byoa_validate_source(const char *path, WarByoaValidation *out,
                             int verbose, WarByoaLogFn log_cb, void *log_user);
int war_byoa_validate_target(const char *path, WarByoaValidation *out,
                             int verbose, WarByoaLogFn log_cb, void *log_user);

unsigned char *war_byoa_lzss_encode(const unsigned char *data, size_t size,
                                     size_t *out_size);
int war_byoa_lzss_decode(const unsigned char *src, size_t src_size,
                         size_t out_size, unsigned char *out);
int war_byoa_patch_data_war_bytes(const unsigned char *raw, size_t raw_size,
                                  unsigned char **out_buf, size_t *out_size,
                                  int *out_already_patched);

int war_byoa_payload_is_forbidden_rel(const char *rel_path);
int war_byoa_payload_pack(const char *staging_dir, const char **rel_paths,
                          int count, unsigned char **out_buf, size_t *out_size);
int war_byoa_payload_validate(const unsigned char *buf, size_t size,
                              int *out_file_count, size_t *out_raw_total);

int war_byoa_find_manifest(const char *path, char *out_manifest, size_t cap,
                           char *out_port_dir, size_t port_cap);

WarByoaResult war_byoa_install(const WarByoaOptions *opts,
                               WarByoaInstallReport *report);
WarByoaResult war_byoa_uninstall(const WarByoaUninstallOptions *opts,
                                 WarByoaUninstallReport *report);

int war_byoa_schedule_self_delete(const char *exe_path, const char *dir_path);

#endif
