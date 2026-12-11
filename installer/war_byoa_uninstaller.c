#include "war_byoa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void log_cb(void *user, int level, const char *msg)
{
    (void)user;
    if (level >= 2) {
        fprintf(stderr, "%s\n", msg);
    } else {
        printf("%s\n", msg);
    }
}

static void default_target_dir(char *out, size_t cap)
{
#ifdef _WIN32
    char exe[WAR_BYOA_MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exe, sizeof(exe));

    if (len > 0 && len < sizeof(exe)) {
        size_t i = len;

        while (i > 0 && exe[i - 1] != '\\' && exe[i - 1] != '/') {
            exe[--i] = '\0';
        }
        while (i > 1 && (exe[i - 1] == '\\' || exe[i - 1] == '/')) {
            exe[--i] = '\0';
        }
        if (exe[0]) {
            snprintf(out, cap, "%s", exe);
            return;
        }
    }
#endif
    snprintf(out, cap, ".");
}

static void attach_console_if_needed(void)
{
#ifdef _WIN32
    HANDLE hout = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD ftype = (hout && hout != INVALID_HANDLE_VALUE) ? GetFileType(hout)
                                                         : FILE_TYPE_UNKNOWN;

    if (ftype == FILE_TYPE_UNKNOWN) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            freopen("CONOUT$", "w", stdout);
            freopen("CONOUT$", "w", stderr);
        }
    }
#endif
}

static void print_usage(const char *prog)
{
    printf(
        "Warcraft Orc & Humans Forever - Uninstaller (v%s)\n"
        "Safely removes all port/installer files and restores the original\n"
        "Warcraft installation state without deleting original game assets.\n\n"
        "Usage:\n"
        "  %s [options]\n\n"
        "Options:\n"
        "  -t, --target <path>   Target folder (original dir or Warcraft Forever dir)\n"
        "  -y, --yes             Skip confirmation prompt\n"
        "      --purge-saves     Also remove saves\\ and native-settings.cfg\n"
        "  -n, --dry-run         Preview removals without modifying files\n"
        "  -v, --verbose         Print per-file details\n"
        "  -q, --quiet           Suppress GUI message boxes\n"
        "  -h, --help            Show this help message\n",
        WAR_BYOA_VERSION, prog);
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine,
                   int nCmdShow)
{
    (void)hInst;
    (void)hPrev;
    (void)lpCmdLine;
    (void)nCmdShow;
    int argc = __argc;
    char **argv = __argv;
#else
int main(int argc, char **argv)
{
#endif
    const char *target_arg = NULL;
    int opt_yes = 0;
    int opt_purge_saves = 0;
    int opt_dry_run = 0;
    int opt_verbose = 0;
    int opt_quiet = 0;
    int cli_mode = 0;
    char auto_target[WAR_BYOA_MAX_PATH];
    char manifest_path[WAR_BYOA_MAX_PATH];
    char port_dir[WAR_BYOA_MAX_PATH];
    WarByoaUninstallOptions uopts;
    WarByoaUninstallReport urep;
    WarByoaResult res;
    int i;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];

        cli_mode = 1;
        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            attach_console_if_needed();
            print_usage("uninstall.exe");
            return 0;
        } else if ((strcmp(a, "-t") == 0 || strcmp(a, "--target") == 0 ||
                    strcmp(a, "-o") == 0 || strcmp(a, "--output") == 0) &&
                   i + 1 < argc) {
            target_arg = argv[++i];
        } else if (strcmp(a, "-y") == 0 || strcmp(a, "--yes") == 0) {
            opt_yes = 1;
        } else if (strcmp(a, "--purge-saves") == 0) {
            opt_purge_saves = 1;
        } else if (strcmp(a, "-n") == 0 || strcmp(a, "--dry-run") == 0) {
            opt_dry_run = 1;
        } else if (strcmp(a, "-v") == 0 || strcmp(a, "--verbose") == 0) {
            opt_verbose = 1;
        } else if (strcmp(a, "-q") == 0 || strcmp(a, "--quiet") == 0) {
            opt_quiet = 1;
        } else {
            attach_console_if_needed();
            fprintf(stderr, "Unknown option: %s\n", a);
            return 2;
        }
    }

    if (cli_mode) {
        attach_console_if_needed();
    }

    default_target_dir(auto_target, sizeof(auto_target));
    if (!target_arg || !*target_arg) {
        target_arg = auto_target;
    }

    if (!war_byoa_find_manifest(target_arg, manifest_path, sizeof(manifest_path),
                                port_dir, sizeof(port_dir))) {
        char msg[1536];

        snprintf(msg, sizeof(msg),
                 "No BYOA install manifest (.byoa-manifest.json) found under:\n%s\n\n"
                 "Nothing was removed so original files cannot be harmed.",
                 target_arg);
        if (!cli_mode && !opt_quiet) {
#ifdef _WIN32
            MessageBoxA(NULL, msg,
                        "Warcraft Orc & Humans Forever - Uninstaller",
                        MB_OK | MB_ICONWARNING);
#endif
        } else {
            fprintf(stderr, "%s\n", msg);
        }
        return WAR_BYOA_ERR_NOT_FOUND;
    }

#ifdef _WIN32
    if (!cli_mode && !opt_yes) {
        int is_de = ((GetUserDefaultUILanguage() & 0x3FFu) == LANG_GERMAN);
        char prompt[1536];
        int ans;

        snprintf(
            prompt, sizeof(prompt),
            is_de
                ? "Warcraft Orc & Humans Forever aus folgendem Ordner deinstallieren?\n\n%s\n\n"
                  "Alle installierten Port- und Starter-Dateien werden entfernt und das\n"
                  "originale Spielverzeichnis wird in den Originalzustand versetzt.\n"
                  "Originale Warcraft-Dateien (DATA\\, DRIVERS\\, WAR.EXE) werden NICHT ber\xfchrt.\n\n"
                  "Deinstallation starten?"
                : "Uninstall Warcraft Orc & Humans Forever from:\n%s\n\n"
                  "This removes all installed port files and launchers and restores\n"
                  "the original Warcraft directory to its original state.\n"
                  "Your original Warcraft assets (DATA\\, DRIVERS\\, WAR.EXE) will NOT be touched.\n\n"
                  "Proceed with uninstall?",
            port_dir);
        ans = MessageBoxA(NULL, prompt,
                          "Warcraft Orc & Humans Forever - Uninstaller",
                          MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
        if (ans != IDYES) {
            return 0;
        }

        /* Ask about saves\ if present */
        {
            char saves_probe[WAR_BYOA_MAX_PATH + 16];
            DWORD attr;

            snprintf(saves_probe, sizeof(saves_probe), "%s\\saves", port_dir);
            attr = GetFileAttributesA(saves_probe);
            if (attr != INVALID_FILE_ATTRIBUTES &&
                (attr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                int sans = MessageBoxA(
                    NULL,
                    is_de
                        ? "Spielst\xe4nde und Einstellungen in 'saves\\' behalten?\n\n"
                          "JA = saves\\ behalten (empfohlen)\n"
                          "NEIN = saves\\ vollst\xe4ndig l\xf6schen"
                        : "Keep your saved games and settings in 'saves\\'?\n\n"
                          "YES = Keep saves\\ (recommended)\n"
                          "NO = Delete saves\\ completely",
                    is_de ? "Spielst\xe4nde behalten?" : "Keep Saved Games?",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON1);
                if (sans == IDNO) {
                    opt_purge_saves = 1;
                }
            }
        }
    }
#endif

    memset(&uopts, 0, sizeof(uopts));
    uopts.target_dir = target_arg;
    uopts.dry_run = opt_dry_run;
    uopts.purge_saves = opt_purge_saves;
    uopts.verbose = opt_verbose;
    uopts.log_cb = cli_mode ? log_cb : NULL;

    res = war_byoa_uninstall(&uopts, &urep);
    if (res != WAR_BYOA_OK) {
        if (!cli_mode && !opt_quiet) {
#ifdef _WIN32
            MessageBoxA(NULL, urep.message,
                        "Warcraft Orc & Humans Forever - Uninstall Failed",
                        MB_OK | MB_ICONERROR);
#endif
        } else {
            fprintf(stderr, "[ERROR] %s\n", urep.message);
        }
        return (int)res;
    }

    if (!opt_dry_run && urep.self_delete_needed) {
        war_byoa_schedule_self_delete(
            urep.self_exe_path,
            urep.saves_preserved ? NULL : urep.self_dir_path);
    }

    if (!cli_mode && !opt_quiet) {
#ifdef _WIN32
        MessageBoxA(NULL, urep.message,
                    "Warcraft Orc & Humans Forever - Uninstalled",
                    MB_OK | MB_ICONINFORMATION);
#endif
    } else {
        printf("[OK] %s\n", urep.message);
    }
    return 0;
}
