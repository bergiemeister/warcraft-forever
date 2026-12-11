#include "war_byoa.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void print_usage(const char *prog)
{
    printf(
        "Warcraft Orc & Humans Forever - BYOA Asset Installer (v%s)\n"
        "Imports or integrates original Warcraft: Orcs & Humans assets from your legal\n"
        "GOG, Battle.net, or DOS CD installation, and supports clean uninstallation.\n\n"
        "Usage:\n"
        "  %s [options]\n\n"
        "Options:\n"
        "  -s, --source <path>          Path to Warcraft install (GOG, Battle.net, or DOS)\n"
        "  -o, --output, -t, --target   Target directory (default: installer directory)\n"
        "  -m, --mode <mode>            Install mode: auto | integrate | standalone\n"
        "  -a, --auto                   Auto-select first valid detected installation\n"
        "  -l, --list                   Scan and list detected installations only\n"
        "  -n, --dry-run                Validate/preview without writing or deleting files\n"
        "  -f, --force                  Overwrite / re-import existing installation\n"
        "      --no-patch               Do not patch DATA.WAR for 5-button Multiplayer menu\n"
        "      --no-launcher            Do not create Play Warcraft Forever.bat in root\n"
        "      --uninstall              Uninstall port files & restore original directory\n"
        "      --purge-saves            With --uninstall: also remove saves\\ and settings\n"
        "  -y, --yes                    Skip confirmation prompt\n"
        "  -v, --verbose                Print per-file validation and copy details\n"
        "  -h, --help                   Show this help message\n\n"
        "Examples:\n"
        "  %s\n"
        "  %s --list\n"
        "  %s --source \"C:\\GOG Games\\Warcraft Orcs & Humans\" --target \"C:\\GOG Games\\Warcraft Orcs & Humans\" --mode integrate\n"
        "  %s --uninstall --target \"C:\\GOG Games\\Warcraft Orcs & Humans\" --yes\n",
        WAR_BYOA_VERSION, prog, prog, prog, prog, prog);
}

static void console_log_cb(void *user, int level, const char *msg)
{
    (void)user;
    if (level >= 2) {
        fprintf(stderr, "%s\n", msg);
    } else {
        printf("%s\n", msg);
    }
}

static void default_exe_dir(char *out, size_t cap)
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

static void read_line_trimmed(char *buf, size_t cap)
{
    size_t len;

    if (!fgets(buf, (int)cap, stdin)) {
        buf[0] = '\0';
        return;
    }
    len = strlen(buf);
    while (len > 0 &&
           (buf[len - 1] == '\n' || buf[len - 1] == '\r' ||
            buf[len - 1] == ' ' || buf[len - 1] == '\t')) {
        buf[--len] = '\0';
    }
}

static void print_validation_summary(const WarByoaValidation *val)
{
    printf("\nSource Validation Summary:\n");
    printf("  Edition        : %s\n", war_byoa_source_kind_name(val->kind));
    printf("  Game Data Dir  : %s\n", val->game_dir);
    printf("  DATA/*.WAR     : %d/%d valid\n", val->war_files_valid,
           val->war_files_total);
    printf("  DRIVERS/*      : %d/%d valid (WARCRAFT.OPL: %s)\n",
           val->driver_files_valid, val->driver_files_total,
           val->opl_present ? "OK" : "MISSING");
    if (val->data_war_ok) {
        printf("  DATA.WAR       : %s\n",
               war_byoa_data_status_name(val->data_war_status));
        printf("  DATA.WAR SHA256: %s\n", val->data_war_sha256);
    }
    if (val->war_exe_present) {
        printf("  WAR.EXE        : %u bytes (%s)\n",
               (unsigned)val->war_exe_size,
               val->war_exe_v122h ? "DOS CD v1.22h verified"
                                  : "non-v1.22h / modified");
    } else {
        printf("  WAR.EXE        : not present (optional)\n");
    }
    if (!val->valid && val->first_issue[0]) {
        printf("  Issue          : %s\n", val->first_issue);
    }
}

static void wait_enter_if_interactive(int interactive)
{
    char tmp[32];

    if (!interactive) {
        return;
    }
    printf("\nPress Enter to exit...");
    fflush(stdout);
    read_line_trimmed(tmp, sizeof(tmp));
}

int main(int argc, char **argv)
{
    const char *source_arg = NULL;
    const char *output_arg = NULL;
    WarByoaInstallMode opt_mode = WAR_BYOA_MODE_AUTO;
    int opt_auto = 0;
    int opt_list = 0;
    int opt_dry_run = 0;
    int opt_force = 0;
    int opt_no_patch = 0;
    int opt_no_launcher = 0;
    int opt_uninstall = 0;
    int opt_purge_saves = 0;
    int opt_yes = 0;
    int opt_verbose = 0;
    int interactive = 0;
    char exe_dir[WAR_BYOA_MAX_PATH];
    char manual_source[WAR_BYOA_MAX_PATH];
    char manual_output[WAR_BYOA_MAX_PATH];
    WarByoaDetectedSource sources[WAR_BYOA_MAX_SOURCES];
    int found_count = 0;
    int i;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            print_usage("Warcraft-BYOA-Installer.exe");
            return 0;
        } else if ((strcmp(a, "-s") == 0 || strcmp(a, "--source") == 0) &&
                   i + 1 < argc) {
            source_arg = argv[++i];
        } else if ((strcmp(a, "-o") == 0 || strcmp(a, "--output") == 0 ||
                    strcmp(a, "-t") == 0 || strcmp(a, "--target") == 0) &&
                   i + 1 < argc) {
            output_arg = argv[++i];
        } else if ((strcmp(a, "-m") == 0 || strcmp(a, "--mode") == 0) &&
                   i + 1 < argc) {
            const char *m = argv[++i];

            if (strcmp(m, "integrate") == 0) {
                opt_mode = WAR_BYOA_MODE_INTEGRATE;
            } else if (strcmp(m, "standalone") == 0) {
                opt_mode = WAR_BYOA_MODE_STANDALONE;
            } else if (strcmp(m, "auto") == 0) {
                opt_mode = WAR_BYOA_MODE_AUTO;
            } else {
                fprintf(stderr, "Invalid mode '%s'. Use auto|integrate|standalone.\n",
                        m);
                return 2;
            }
        } else if (strcmp(a, "-a") == 0 || strcmp(a, "--auto") == 0) {
            opt_auto = 1;
        } else if (strcmp(a, "-l") == 0 || strcmp(a, "--list") == 0) {
            opt_list = 1;
        } else if (strcmp(a, "-n") == 0 || strcmp(a, "--dry-run") == 0) {
            opt_dry_run = 1;
        } else if (strcmp(a, "-f") == 0 || strcmp(a, "--force") == 0) {
            opt_force = 1;
        } else if (strcmp(a, "--no-patch") == 0) {
            opt_no_patch = 1;
        } else if (strcmp(a, "--no-launcher") == 0) {
            opt_no_launcher = 1;
        } else if (strcmp(a, "--uninstall") == 0) {
            opt_uninstall = 1;
        } else if (strcmp(a, "--purge-saves") == 0) {
            opt_purge_saves = 1;
        } else if (strcmp(a, "-y") == 0 || strcmp(a, "--yes") == 0) {
            opt_yes = 1;
        } else if (strcmp(a, "-v") == 0 || strcmp(a, "--verbose") == 0) {
            opt_verbose = 1;
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", a);
            fprintf(stderr, "Run with --help for usage.\n");
            return 2;
        }
    }

    default_exe_dir(exe_dir, sizeof(exe_dir));
    if (!output_arg || !*output_arg) {
        output_arg = exe_dir;
    }

    if (opt_list) {
        found_count =
            war_byoa_discover_sources(sources, WAR_BYOA_MAX_SOURCES);
        printf("Detected Warcraft installations: %d\n", found_count);
        for (i = 0; i < found_count; i++) {
            WarByoaValidation val;
            int ok = war_byoa_validate_source(sources[i].game_dir, &val,
                                              opt_verbose, console_log_cb,
                                              NULL);

            printf("  [%d] %-10s | %-6s | %s\n", i + 1,
                   war_byoa_source_kind_name(sources[i].kind),
                   ok ? "VALID" : "ERROR", sources[i].root_path);
            if (!ok && val.first_issue[0]) {
                printf("      Issue: %s\n", val.first_issue);
            }
        }
        return found_count > 0 ? 0 : 1;
    }

    if (opt_uninstall) {
        WarByoaUninstallOptions uopts;
        WarByoaUninstallReport urep;
        WarByoaResult ures;

        if (!opt_yes && !opt_dry_run) {
            char ans[16];

            printf("Uninstall Warcraft Orc & Humans Forever from '%s'? [y/N]: ",
                   output_arg);
            fflush(stdout);
            read_line_trimmed(ans, sizeof(ans));
            if (tolower((unsigned char)ans[0]) != 'y') {
                printf("Cancelled.\n");
                return 0;
            }
        }
        memset(&uopts, 0, sizeof(uopts));
        uopts.target_dir = output_arg;
        uopts.dry_run = opt_dry_run;
        uopts.purge_saves = opt_purge_saves;
        uopts.verbose = opt_verbose;
        uopts.log_cb = console_log_cb;
        ures = war_byoa_uninstall(&uopts, &urep);
        if (ures != WAR_BYOA_OK) {
            fprintf(stderr, "\n[ERROR] %s\n", urep.message);
            return (int)ures;
        }
        printf("\n[OK] %s\n", urep.message);
        return 0;
    }

    interactive = (!source_arg && !opt_auto);

    if (interactive) {
        char choice[64];
        int valid_idx[WAR_BYOA_MAX_SOURCES];
        int selected_idx = -1;

        printf("================================================================\n");
        printf(" Warcraft Orc & Humans Forever - BYOA Asset Installer (v%s)\n",
               WAR_BYOA_VERSION);
        printf(" Bring Your Own Assets (GOG / Battle.net / DOS CD)\n");
        printf("================================================================\n");
        printf("Current folder: %s\n\n", exe_dir);
        printf("Scanning for installed Warcraft: Orcs & Humans copies...\n");

        found_count =
            war_byoa_discover_sources(sources, WAR_BYOA_MAX_SOURCES);
        if (found_count == 0) {
            printf("  No automatic installation found.\n");
        } else {
            for (i = 0; i < found_count; i++) {
                WarByoaValidation val;

                valid_idx[i] = war_byoa_validate_source(
                    sources[i].game_dir, &val, 0, NULL, NULL);
                printf("  [%d] %-10s [%-5s] %s\n", i + 1,
                       war_byoa_source_kind_name(sources[i].kind),
                       valid_idx[i] ? "VALID" : "INVAL",
                       sources[i].root_path);
            }
        }
        printf("  [M] Enter path to Warcraft folder manually\n");
        printf("  [U] Uninstall from a directory\n");
        printf("  [Q] Quit\n\n");
        printf("Select an option: ");
        fflush(stdout);
        read_line_trimmed(choice, sizeof(choice));

        if (choice[0] == '\0' || tolower((unsigned char)choice[0]) == 'q') {
            printf("Cancelled.\n");
            return 0;
        }
        if (tolower((unsigned char)choice[0]) == 'u') {
            WarByoaUninstallOptions uopts;
            WarByoaUninstallReport urep;
            WarByoaResult ures;
            char ans[16];

            printf("Target folder to uninstall (Enter for '%s'): ",
                   output_arg);
            fflush(stdout);
            read_line_trimmed(manual_output, sizeof(manual_output));
            if (manual_output[0]) {
                output_arg = manual_output;
            }
            printf("Also remove saves\\ & settings? [y/N]: ");
            fflush(stdout);
            read_line_trimmed(ans, sizeof(ans));

            memset(&uopts, 0, sizeof(uopts));
            uopts.target_dir = output_arg;
            uopts.purge_saves = (tolower((unsigned char)ans[0]) == 'y');
            uopts.verbose = 1;
            uopts.log_cb = console_log_cb;
            ures = war_byoa_uninstall(&uopts, &urep);
            if (ures != WAR_BYOA_OK) {
                fprintf(stderr, "\n[ERROR] %s\n", urep.message);
                wait_enter_if_interactive(1);
                return (int)ures;
            }
            printf("\n[OK] %s\n", urep.message);
            wait_enter_if_interactive(1);
            return 0;
        }
        if (tolower((unsigned char)choice[0]) == 'm') {
            printf("Enter Warcraft installation path: ");
            fflush(stdout);
            read_line_trimmed(manual_source, sizeof(manual_source));
            if (!manual_source[0]) {
                fprintf(stderr, "No path entered.\n");
                wait_enter_if_interactive(1);
                return 1;
            }
            source_arg = manual_source;
        } else {
            int pick = atoi(choice);

            if (pick < 1 || pick > found_count) {
                fprintf(stderr, "Invalid selection '%s'.\n", choice);
                wait_enter_if_interactive(1);
                return 1;
            }
            selected_idx = pick - 1;
            source_arg = sources[selected_idx].game_dir;
        }

        /* Offer clean integration into original folder vs current folder */
        {
            char mode_ans[16];
            const char *orig_root =
                (selected_idx >= 0) ? sources[selected_idx].root_path
                                    : source_arg;

            printf("\nInstall Mode:\n");
            printf("  [1] Standalone into current folder (%s)\n", output_arg);
            printf("  [2] Cleanly integrate into original folder (%s\\Warcraft Forever)\n",
                   orig_root);
            printf("Select install mode [1/2, default=1]: ");
            fflush(stdout);
            read_line_trimmed(mode_ans, sizeof(mode_ans));
            if (mode_ans[0] == '2') {
                opt_mode = WAR_BYOA_MODE_INTEGRATE;
                output_arg = orig_root;
            } else {
                opt_mode = WAR_BYOA_MODE_STANDALONE;
            }
        }
    } else if (opt_auto && !source_arg) {
        found_count =
            war_byoa_discover_sources(sources, WAR_BYOA_MAX_SOURCES);
        for (i = 0; i < found_count; i++) {
            WarByoaValidation val;

            if (war_byoa_validate_source(sources[i].game_dir, &val, 0, NULL,
                                         NULL)) {
                source_arg = sources[i].game_dir;
                break;
            }
        }
        if (!source_arg) {
            fprintf(stderr,
                    "Error: No valid Warcraft installation auto-detected.\n"
                    "Specify --source <path> manually.\n");
            return WAR_BYOA_ERR_NOT_FOUND;
        }
        printf("Auto-selected [%s]: %s\n",
               war_byoa_source_kind_name(sources[i].kind), source_arg);
    }

    {
        WarByoaOptions opts;
        WarByoaInstallReport report;
        WarByoaResult res;

        memset(&opts, 0, sizeof(opts));
        opts.source_path = source_arg;
        opts.output_dir = output_arg;
        opts.mode = opt_mode;
        opts.dry_run = opt_dry_run;
        opts.force = opt_force;
        opts.no_patch = opt_no_patch;
        opts.no_launcher = opt_no_launcher;
        opts.verbose = opt_verbose;
        opts.log_cb = console_log_cb;
        opts.port_source_dir = exe_dir;

        res = war_byoa_install(&opts, &report);

        if (res == WAR_BYOA_ERR_EXISTS && interactive && !opt_force) {
            char ans[16];

            print_validation_summary(&report.source_val);
            printf("\nTarget '%s' already has a valid installation.\n",
                   report.port_dir);
            printf("Re-import / update existing installation? [y/N]: ");
            fflush(stdout);
            read_line_trimmed(ans, sizeof(ans));
            if (tolower((unsigned char)ans[0]) == 'y') {
                opts.force = 1;
                res = war_byoa_install(&opts, &report);
            } else {
                printf("Keeping existing assets. Ready to play!\n");
                wait_enter_if_interactive(1);
                return 0;
            }
        }

        if (report.source_val.game_dir[0]) {
            print_validation_summary(&report.source_val);
        }

        if (res != WAR_BYOA_OK) {
            fprintf(stderr, "\n[ERROR] %s\n", report.message);
            wait_enter_if_interactive(interactive);
            return (int)res;
        }

        printf("\n[OK] %s\n", report.message);
        if (!opt_dry_run) {
            printf("  Mode                   : %s\n",
                   war_byoa_install_mode_name(report.effective_mode));
            printf("  Port Directory         : %s\n", report.port_dir);
            printf("  Target DATA.WAR SHA256 : %s\n",
                   report.target_val.data_war_sha256);
            printf("  Multiplayer Menu Patch : %s\n",
                   report.data_war_patched
                       ? "Applied (5 buttons)"
                       : (report.data_war_already_patched
                              ? "Already present"
                              : "Skipped (--no-patch)"));
            if (report.launcher_path[0]) {
                printf("  Launcher               : %s\n", report.launcher_path);
            }
            printf("  Manifest               : %s\n", report.manifest_path);
            printf("\nYou can now start \"Warcraft Orc & Humans Forever.exe\".\n");
        }
        wait_enter_if_interactive(interactive);
        return 0;
    }
}
