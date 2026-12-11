#define COBJMACROS
#include "war_byoa.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#endif

#define IDR_BYOA_ICON 1
#define IDR_BYOA_PAYLOAD 101

/* Control IDs */
#define IDC_HDR_TITLE 1001
#define IDC_HDR_SUB 1002
#define IDC_BTN_LANG 1003

/* Page 0: Source Selection & Game Verification */
#define IDC_P0_LBL_DET 1101
#define IDC_P0_COMBO 1102
#define IDC_P0_SCAN 1103
#define IDC_P0_LBL_PATH 1104
#define IDC_P0_PATH 1105
#define IDC_P0_BROWSE 1106
#define IDC_P0_CHECK 1107
#define IDC_P0_GRP_VAL 1108
#define IDC_P0_VAL_TITLE 1109
#define IDC_P0_VAL_BODY 1110

/* Page 1: Install Mode & Target Directory */
#define IDC_P1_GRP_MODE 1201
#define IDC_P1_RAD_INT 1202
#define IDC_P1_DESC_INT 1203
#define IDC_P1_RAD_STD 1204
#define IDC_P1_DESC_STD 1205
#define IDC_P1_LBL_DST 1206
#define IDC_P1_DST 1207
#define IDC_P1_BROWSE 1208
#define IDC_P1_DST_INFO 1209
#define IDC_P1_CHK_PATCH 1210
#define IDC_P1_CHK_FORCE 1211

/* Page 2: Progress */
#define IDC_P2_STEP 1301
#define IDC_P2_PROG 1302
#define IDC_P2_LOG 1303

/* Page 3: Finish */
#define IDC_P3_TITLE 1401
#define IDC_P3_SUMMARY 1402
#define IDC_P3_CHK_LAUNCH 1403

/* Page 4: Uninstall */
#define IDC_P4_LBL_INFO 1501
#define IDC_P4_LBL_DST 1502
#define IDC_P4_DST 1503
#define IDC_P4_BROWSE 1504
#define IDC_P4_STATUS 1505
#define IDC_P4_CHK_PURGE 1506
#define IDC_P4_NOTE 1507

/* Footer */
#define IDC_BTN_UNINST_MODE 1901
#define IDC_BTN_BACK 1902
#define IDC_BTN_NEXT 1903
#define IDC_BTN_CANCEL 1904

#define IDT_RUN_INSTALL 1

static void get_exe_dir(char *out, size_t cap)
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

#ifndef BYOA_PORTABLE_INSTALLER
static int get_embedded_payload(const unsigned char **out_buf, size_t *out_size)
{
#ifdef _WIN32
    HMODULE mod = GetModuleHandleA(NULL);
    HRSRC res = FindResourceA(mod, MAKEINTRESOURCEA(IDR_BYOA_PAYLOAD),
                              (LPCSTR)RT_RCDATA);
    HGLOBAL hg;
    DWORD sz;
    const void *ptr;

    if (!res) {
        return 0;
    }
    sz = SizeofResource(mod, res);
    hg = LoadResource(mod, res);
    if (!hg || sz == 0) {
        return 0;
    }
    ptr = LockResource(hg);
    if (!ptr) {
        return 0;
    }
    *out_buf = (const unsigned char *)ptr;
    *out_size = (size_t)sz;
    return 1;
#else
    (void)out_buf;
    (void)out_size;
    return 0;
#endif
}
#endif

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

static void console_log_cb(void *user, int level, const char *msg)
{
    (void)user;
    if (level >= 2) {
        fprintf(stderr, "%s\n", msg);
    } else {
        printf("%s\n", msg);
    }
}

static void print_usage(const char *prog)
{
    printf(
        "Warcraft Orc & Humans Forever - Setup & BYOA Installer (v%s)\n"
        "Bring Your Own Assets (NO copyrighted Blizzard files included).\n"
        "Run without arguments to open the graphical Setup Wizard.\n\n"
        "Usage:\n"
        "  %s [options]\n\n"
        "Options:\n"
        "  -s, --source <path>          Path to Warcraft install (GOG, Battle.net, or DOS)\n"
        "  -t, --target, -o, --output   Target directory\n"
        "  -m, --mode <mode>            Install mode: auto | integrate | standalone\n"
        "  -a, --auto                   Auto-select first valid detected installation\n"
        "  -l, --list                   Scan and list detected installations\n"
        "  -n, --dry-run                Validate and preview without writing/deleting\n"
        "  -f, --force                  Overwrite / re-import existing installation\n"
        "      --no-patch               Do not patch DATA.WAR copy for 5-button menu\n"
        "      --no-launcher            Do not create Play Warcraft Forever.bat in root\n"
        "      --uninstall              Uninstall port files & restore original directory\n"
        "      --purge-saves            With --uninstall: also delete saves\\ & settings\n"
        "  -y, --yes                    Skip confirmation prompts\n"
        "      --verify-payload         Verify embedded asset-free port payload\n"
        "  -q, --quiet                  Minimal output\n"
        "  -v, --verbose                Print per-file details\n"
        "  -h, --help                   Show this help message\n",
        WAR_BYOA_VERSION, prog);
}

#ifdef _WIN32

typedef enum {
    PAGE_SOURCE = 0,
    PAGE_TARGET = 1,
    PAGE_PROGRESS = 2,
    PAGE_FINISH = 3,
    PAGE_UNINSTALL = 4
} WizardPage;

typedef struct {
    HWND hwnd;
    HFONT font;
    HFONT font_bold;
    HFONT font_title;
    HICON icon_big;
    HICON icon_small;
    HBRUSH white_brush;

    int lang_de;
    WizardPage page;
    int busy;

    WarByoaDetectedSource sources[WAR_BYOA_MAX_SOURCES];
    int source_count;
    WarByoaValidation last_src_val;
    int src_valid;
    int target_edited_manually;

    const unsigned char *payload_data;
    size_t payload_size;
    char exe_dir[WAR_BYOA_MAX_PATH];

    int install_ok;
    int install_step;
    char installed_port_dir[WAR_BYOA_MAX_PATH];
    char finish_summary[1536];
} WizardState;

static int detect_default_german(void)
{
    LANGID lang = GetUserDefaultUILanguage();

    return ((lang & 0x3FFu) == LANG_GERMAN);
}

static const char *tr(const WizardState *st, const char *de, const char *en)
{
    return (st && st->lang_de) ? de : en;
}

static int browse_for_folder_modern(HWND owner, const char *title, char *out,
                                    size_t cap)
{
    IFileOpenDialog *pfd = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_FileOpenDialog, NULL,
                                  CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog,
                                  (void **)&pfd);

    if (SUCCEEDED(hr) && pfd) {
        DWORD opts = 0;
        WCHAR wtitle[256];

        IFileOpenDialog_GetOptions(pfd, &opts);
        IFileOpenDialog_SetOptions(
            pfd, opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        if (title && *title) {
            MultiByteToWideChar(CP_ACP, 0, title, -1, wtitle, 256);
            IFileOpenDialog_SetTitle(pfd, wtitle);
        }
        hr = IFileOpenDialog_Show(pfd, owner);
        if (SUCCEEDED(hr)) {
            IShellItem *psi = NULL;

            if (SUCCEEDED(IFileOpenDialog_GetResult(pfd, &psi)) && psi) {
                PWSTR wpath = NULL;

                if (SUCCEEDED(IShellItem_GetDisplayName(psi, SIGDN_FILESYSPATH,
                                                        &wpath)) &&
                    wpath) {
                    WideCharToMultiByte(CP_ACP, 0, wpath, -1, out, (int)cap,
                                        NULL, NULL);
                    CoTaskMemFree(wpath);
                    IShellItem_Release(psi);
                    IFileOpenDialog_Release(pfd);
                    return out[0] != '\0';
                }
                IShellItem_Release(psi);
            }
        }
        IFileOpenDialog_Release(pfd);
        return 0;
    }

    /* Fallback for older systems */
    {
        BROWSEINFOA bi;
        LPITEMIDLIST pidl;
        char buf[MAX_PATH];

        memset(&bi, 0, sizeof(bi));
        bi.hwndOwner = owner;
        bi.lpszTitle = title;
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_EDITBOX;
        pidl = SHBrowseForFolderA(&bi);
        if (!pidl) {
            return 0;
        }
        if (SHGetPathFromIDListA(pidl, buf)) {
            snprintf(out, cap, "%s", buf);
            CoTaskMemFree(pidl);
            return 1;
        }
        CoTaskMemFree(pidl);
        return 0;
    }
}

static void pump_ui_messages(HWND hwnd)
{
    MSG msg;

    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
}

static void wizard_append_log(WizardState *st, const char *msg)
{
    HWND hLog = GetDlgItem(st->hwnd, IDC_P2_LOG);
    int len;
    char line[1280];

    if (!hLog || !msg) {
        return;
    }
    snprintf(line, sizeof(line), "%s\r\n", msg);
    len = GetWindowTextLengthA(hLog);
    SendMessageA(hLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageA(hLog, EM_REPLACESEL, FALSE, (LPARAM)line);

    st->install_step++;
    {
        int pct = 20 + st->install_step;

        if (pct > 92) {
            pct = 92;
        }
        SendMessageA(GetDlgItem(st->hwnd, IDC_P2_PROG), PBM_SETPOS, (WPARAM)pct,
                     0);
    }
    pump_ui_messages(st->hwnd);
}

static void wizard_log_cb(void *user, int level, const char *msg)
{
    WizardState *st = (WizardState *)user;

    (void)level;
    wizard_append_log(st, msg);
}

static void refresh_source_validation(WizardState *st)
{
    char src[WAR_BYOA_MAX_PATH];
    WarByoaValidation val;
    char title[256];
    char body[1024];

    GetDlgItemTextA(st->hwnd, IDC_P0_PATH, src, sizeof(src));
    if (!src[0]) {
        st->src_valid = 0;
        memset(&st->last_src_val, 0, sizeof(st->last_src_val));
        SetDlgItemTextA(
            st->hwnd, IDC_P0_VAL_TITLE,
            tr(st, "Bitte w\344hle einen Warcraft-Spielordner aus.",
               "Please select a Warcraft installation folder."));
        SetDlgItemTextA(
            st->hwnd, IDC_P0_VAL_BODY,
            tr(st,
               "Klicke auf 'Ordner w\344hlen...' und w\344hle deinen GOG-, Battle.net- oder DOS-CD-Ordner von Warcraft: Orcs & Humans.",
               "Click 'Browse...' and select your GOG, Battle.net, or DOS CD folder of Warcraft: Orcs & Humans."));
    } else if (war_byoa_validate_source(src, &val, 0, NULL, NULL)) {
        st->src_valid = 1;
        st->last_src_val = val;
        snprintf(title, sizeof(title), "%s",
                 tr(st,
                    "[OK] G\374ltiges Warcraft: Orcs & Humans erkannt!",
                    "[OK] Valid Warcraft: Orcs & Humans detected!"));
        snprintf(
            body, sizeof(body),
            tr(st,
               "Edition        : %s\r\n"
               "Spieldaten     : %d / %d DATA\\*.WAR vollst\344ndig & gepr\374ft\r\n"
               "Soundtreiber   : %d / %d DRIVERS\\* vorhanden (WARCRAFT.OPL OK)\r\n"
               "WAR.EXE        : %s\r\n"
               "DATA.WAR       : %s",
               "Edition        : %s\r\n"
               "Game Data      : %d / %d DATA\\*.WAR complete & verified\r\n"
               "Sound Drivers  : %d / %d DRIVERS\\* present (WARCRAFT.OPL OK)\r\n"
               "WAR.EXE        : %s\r\n"
               "DATA.WAR       : %s"),
            war_byoa_source_kind_name(val.kind), val.war_files_valid,
            val.war_files_total, val.driver_files_valid, val.driver_files_total,
            val.war_exe_v122h
                ? tr(st, "DOS CD v1.22h verifiziert (SHA-256 stimmt)",
                     "DOS CD v1.22h verified (SHA-256 match)")
                : (val.war_exe_present
                       ? tr(st, "Vorhanden (andere/modifizierte Version)",
                            "Present (other/modified version)")
                       : tr(st, "Nicht vorhanden (optional)",
                            "Not present (optional)")),
            val.data_war_status == WAR_BYOA_DATA_PATCHED_5BTN
                ? tr(st, "Bereits 5-Button-Multiplayer-Men\374",
                     "Already 5-button Multiplayer menu")
                : tr(st,
                     "Original 4-Button-Men\374 (Kopie wird f\374r Multiplayer gepatcht)",
                     "Original 4-button menu (copy will be patched for Multiplayer)"));
        SetDlgItemTextA(st->hwnd, IDC_P0_VAL_TITLE, title);
        SetDlgItemTextA(st->hwnd, IDC_P0_VAL_BODY, body);
    } else {
        st->src_valid = 0;
        st->last_src_val = val;
        snprintf(title, sizeof(title), "%s",
                 tr(st,
                    "[FEHLER] Dies ist kein g\374ltiges Warcraft: Orcs & Humans.",
                    "[ERROR] Not a valid Warcraft: Orcs & Humans folder."));
        snprintf(
            body, sizeof(body),
            tr(st,
               "Problem : %s\r\n\r\n"
               "Tipp    : W\344hle den Hauptordner deiner Spielinstallation,\n"
               "          z. B. 'C:\\GOG Games\\Warcraft Orcs & Humans' oder den\n"
               "          Battle.net-Ordner mit 'Warcraft.bat' / 'dos\\WARCRAFT'.",
               "Issue   : %s\r\n\r\n"
               "Hint    : Select the root folder of your game installation,\n"
               "          e.g. 'C:\\GOG Games\\Warcraft Orcs & Humans' or the\n"
               "          Battle.net folder containing 'Warcraft.bat'."),
            val.first_issue[0]
                ? val.first_issue
                : tr(st, "Erforderliche Spieldateien fehlen.",
                     "Required game files are missing."));
        SetDlgItemTextA(st->hwnd, IDC_P0_VAL_TITLE, title);
        SetDlgItemTextA(st->hwnd, IDC_P0_VAL_BODY, body);
    }

    if (st->page == PAGE_SOURCE) {
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), st->src_valid);
    }
    InvalidateRect(GetDlgItem(st->hwnd, IDC_P0_VAL_TITLE), NULL, TRUE);
}

static void scan_sources_into_combo(WizardState *st)
{
    HWND hCombo = GetDlgItem(st->hwnd, IDC_P0_COMBO);
    int i;
    int first_valid = -1;

    SendMessageA(hCombo, CB_RESETCONTENT, 0, 0);
    st->source_count =
        war_byoa_discover_sources(st->sources, WAR_BYOA_MAX_SOURCES);
    for (i = 0; i < st->source_count; i++) {
        WarByoaValidation val;
        int ok = war_byoa_validate_source(st->sources[i].game_dir, &val, 0,
                                          NULL, NULL);
        char label[WAR_BYOA_MAX_PATH + 64];

        if (ok && first_valid < 0) {
            first_valid = i;
        }
        snprintf(label, sizeof(label), "[%s] %s (%s)",
                 war_byoa_source_kind_name(st->sources[i].kind),
                 st->sources[i].root_path,
                 ok ? "OK" : tr(st, "Fehler", "Error"));
        SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)label);
    }

    if (st->source_count == 0) {
        SendMessageA(
            hCombo, CB_ADDSTRING, 0,
            (LPARAM)tr(st,
                       "(Keine Installation automatisch gefunden - 'Ordner w\344hlen...' klicken)",
                       "(No installation auto-detected - click 'Browse...')"));
        SendMessageA(hCombo, CB_SETCURSEL, 0, 0);
    } else {
        int sel = (first_valid >= 0) ? first_valid : 0;

        SendMessageA(hCombo, CB_SETCURSEL, (WPARAM)sel, 0);
        SetDlgItemTextA(st->hwnd, IDC_P0_PATH, st->sources[sel].root_path);
    }
    refresh_source_validation(st);
}

static void sync_target_path_from_mode(WizardState *st, int force_reset)
{
    char src[WAR_BYOA_MAX_PATH];
    char dst[WAR_BYOA_MAX_PATH];
    int integrate =
        (IsDlgButtonChecked(st->hwnd, IDC_P1_RAD_INT) == BST_CHECKED);
    WarByoaDetectedSource det;

    GetDlgItemTextA(st->hwnd, IDC_P0_PATH, src, sizeof(src));
    GetDlgItemTextA(st->hwnd, IDC_P1_DST, dst, sizeof(dst));

    if (!force_reset && st->target_edited_manually && dst[0]) {
        return;
    }

    if (integrate) {
        if (src[0] && war_byoa_probe_path(src, &det)) {
            SetDlgItemTextA(st->hwnd, IDC_P1_DST, det.root_path);
        } else if (src[0]) {
            SetDlgItemTextA(st->hwnd, IDC_P1_DST, src);
        }
    } else {
        if (st->payload_data && st->payload_size > 0) {
            const char *sys_drive = getenv("SystemDrive");

            snprintf(dst, sizeof(dst), "%s\\Games\\Warcraft Forever",
                     (sys_drive && *sys_drive) ? sys_drive : "C:");
            SetDlgItemTextA(st->hwnd, IDC_P1_DST, dst);
        } else {
            SetDlgItemTextA(st->hwnd, IDC_P1_DST, st->exe_dir);
        }
    }
}

static void refresh_target_info(WizardState *st)
{
    char dst[WAR_BYOA_MAX_PATH];
    char mpath[WAR_BYOA_MAX_PATH];
    char pdir[WAR_BYOA_MAX_PATH];

    GetDlgItemTextA(st->hwnd, IDC_P1_DST, dst, sizeof(dst));
    if (!dst[0]) {
        SetDlgItemTextA(
            st->hwnd, IDC_P1_DST_INFO,
            tr(st, "Bitte einen Zielordner angeben.",
               "Please enter a target folder."));
        return;
    }
    if (war_byoa_find_manifest(dst, mpath, sizeof(mpath), pdir, sizeof(pdir))) {
        char info[WAR_BYOA_MAX_PATH + 128];

        snprintf(
            info, sizeof(info),
            tr(st,
               "Hinweis: Bestehende Installation erkannt unter '%s'.",
               "Note: Existing installation detected at '%s'."),
            pdir);
        SetDlgItemTextA(st->hwnd, IDC_P1_DST_INFO, info);
    } else {
        SetDlgItemTextA(
            st->hwnd, IDC_P1_DST_INFO,
            tr(st, "Zielordner ist bereit f\374r die Installation.",
               "Target folder is ready for installation."));
    }
}

static void refresh_uninstall_status(WizardState *st)
{
    char dst[WAR_BYOA_MAX_PATH];
    char mpath[WAR_BYOA_MAX_PATH];
    char pdir[WAR_BYOA_MAX_PATH];
    char msg[WAR_BYOA_MAX_PATH + 160];

    GetDlgItemTextA(st->hwnd, IDC_P4_DST, dst, sizeof(dst));
    if (dst[0] &&
        war_byoa_find_manifest(dst, mpath, sizeof(mpath), pdir, sizeof(pdir))) {
        snprintf(
            msg, sizeof(msg),
            tr(st,
               "[OK] Installation gefunden: %s\r\nManifest: %s",
               "[OK] Installation found: %s\r\nManifest: %s"),
            pdir, mpath);
        SetDlgItemTextA(st->hwnd, IDC_P4_STATUS, msg);
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), TRUE);
    } else {
        SetDlgItemTextA(
            st->hwnd, IDC_P4_STATUS,
            tr(st,
               "Kein BYOA-Manifest (.byoa-manifest.json) in diesem Ordner gefunden.\r\nW\344hle den Spielordner bzw. den 'Warcraft Forever'-Ordner.",
               "No BYOA manifest (.byoa-manifest.json) found in this folder.\r\nSelect the game folder or the 'Warcraft Forever' folder."));
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), FALSE);
    }
}

static void apply_language_texts(WizardState *st)
{
    SetWindowTextA(
        st->hwnd,
        tr(st,
           "Warcraft Orc & Humans Forever v" WAR_BYOA_VERSION " - Setup",
           "Warcraft Orc & Humans Forever v" WAR_BYOA_VERSION " - Setup"));
    SetDlgItemTextA(st->hwnd, IDC_BTN_LANG, st->lang_de ? "EN" : "DE");

    SetDlgItemTextA(st->hwnd, IDC_P0_LBL_DET,
                    tr(st, "Gefundene Installationen:",
                       "Detected installations:"));
    SetDlgItemTextA(st->hwnd, IDC_P0_SCAN,
                    tr(st, "Erneut suchen", "Re-scan"));
    SetDlgItemTextA(st->hwnd, IDC_P0_LBL_PATH,
                    tr(st, "Spielordner:", "Game folder:"));
    SetDlgItemTextA(st->hwnd, IDC_P0_BROWSE,
                    tr(st, "Ordner w\344hlen...", "Browse..."));
    SetDlgItemTextA(st->hwnd, IDC_P0_CHECK,
                    tr(st, "Spiel pr\374fen", "Verify game"));
    SetDlgItemTextA(st->hwnd, IDC_P0_GRP_VAL,
                    tr(st, "Spielpr\374fung (Bring Your Own Assets)",
                       "Game Verification (Bring Your Own Assets)"));

    SetDlgItemTextA(st->hwnd, IDC_P1_GRP_MODE,
                    tr(st, "Installationsart", "Installation Mode"));
    SetDlgItemTextA(
        st->hwnd, IDC_P1_RAD_INT,
        tr(st,
           "Sauber in das originale Spielverzeichnis einbinden (Empfohlen)",
           "Integrate cleanly into Original Game Directory (Recommended)"));
    SetDlgItemTextA(
        st->hwnd, IDC_P1_DESC_INT,
        tr(st,
           "Legt alles ordentlich in '<Originalordner>\\Warcraft Forever\\' + 'Play Warcraft Forever.bat' ab.\r\nOriginale Spieldateien (DATA\\, DRIVERS\\, WAR.EXE) werden nicht ver\344ndert.",
           "Places port files cleanly in '<OriginalDir>\\Warcraft Forever\\' + 'Play Warcraft Forever.bat'.\r\nOriginal game files (DATA\\, DRIVERS\\, WAR.EXE) stay untouched."));
    SetDlgItemTextA(
        st->hwnd, IDC_P1_RAD_STD,
        tr(st, "In einen separaten Standalone-Ordner installieren",
           "Install into a separate Standalone Directory"));
    SetDlgItemTextA(
        st->hwnd, IDC_P1_DESC_STD,
        tr(st,
           "Kopiert alle 40 DATA\\*.WAR + 19 DRIVERS\\* zusammen mit dem Port in den Zielordner.",
           "Copies all 40 DATA\\*.WAR + 19 DRIVERS\\* together with the port into the target folder."));
    SetDlgItemTextA(st->hwnd, IDC_P1_LBL_DST,
                    tr(st, "Zielordner:", "Target folder:"));
    SetDlgItemTextA(st->hwnd, IDC_P1_BROWSE,
                    tr(st, "Ordner w\344hlen...", "Browse..."));
    SetDlgItemTextA(
        st->hwnd, IDC_P1_CHK_PATCH,
        tr(st,
           "DATA.WAR-Kopie f\374r das 5-Button-Multiplayer-Men\374 patchen",
           "Patch DATA.WAR copy for the 5-button Multiplayer menu"));
    SetDlgItemTextA(
        st->hwnd, IDC_P1_CHK_FORCE,
        tr(st, "Bestehende Installation \374berschreiben / aktualisieren",
           "Overwrite / update existing installation"));

    SetDlgItemTextA(
        st->hwnd, IDC_P3_CHK_LAUNCH,
        tr(st, "Warcraft Orc & Humans Forever jetzt starten",
           "Launch Warcraft Orc & Humans Forever now"));

    SetDlgItemTextA(
        st->hwnd, IDC_P4_LBL_INFO,
        tr(st,
           "W\344hle den Ordner mit der bestehenden Installation (z. B. deinen Original-Spielordner oder den 'Warcraft Forever'-Ordner):",
           "Select the folder containing the existing installation (e.g. your original game folder or 'Warcraft Forever'):"));
    SetDlgItemTextA(st->hwnd, IDC_P4_LBL_DST,
                    tr(st, "Zielordner:", "Target folder:"));
    SetDlgItemTextA(st->hwnd, IDC_P4_BROWSE,
                    tr(st, "Ordner w\344hlen...", "Browse..."));
    SetDlgItemTextA(
        st->hwnd, IDC_P4_CHK_PURGE,
        tr(st, "Spielst\344nde und Einstellungen (saves\\) ebenfalls entfernen",
           "Also delete saved games and settings (saves\\)"));
    SetDlgItemTextA(
        st->hwnd, IDC_P4_NOTE,
        tr(st,
           "Sicherheit: Originale Warcraft-Spieldateien (DATA\\, DRIVERS\\, WAR.EXE) werden niemals gel\366scht.",
           "Safety: Original Warcraft game files (DATA\\, DRIVERS\\, WAR.EXE) are NEVER deleted."));

    SetDlgItemTextA(st->hwnd, IDC_BTN_UNINST_MODE,
                    tr(st, "Deinstallieren...", "Uninstall..."));
    SetDlgItemTextA(st->hwnd, IDC_BTN_BACK,
                    tr(st, "< Zur\374ck", "< Back"));
    SetDlgItemTextA(st->hwnd, IDC_BTN_CANCEL,
                    tr(st, "Abbrechen", "Cancel"));
}

static void show_wizard_page(WizardState *st, WizardPage page)
{
    static const int p0_ids[] = {IDC_P0_LBL_DET, IDC_P0_COMBO, IDC_P0_SCAN,
                                 IDC_P0_LBL_PATH, IDC_P0_PATH, IDC_P0_BROWSE,
                                 IDC_P0_CHECK, IDC_P0_GRP_VAL, IDC_P0_VAL_TITLE,
                                 IDC_P0_VAL_BODY};
    static const int p1_ids[] = {IDC_P1_GRP_MODE, IDC_P1_RAD_INT,
                                 IDC_P1_DESC_INT, IDC_P1_RAD_STD,
                                 IDC_P1_DESC_STD, IDC_P1_LBL_DST, IDC_P1_DST,
                                 IDC_P1_BROWSE, IDC_P1_DST_INFO,
                                 IDC_P1_CHK_PATCH, IDC_P1_CHK_FORCE};
    static const int p2_ids[] = {IDC_P2_STEP, IDC_P2_PROG, IDC_P2_LOG};
    static const int p3_ids[] = {IDC_P3_TITLE, IDC_P3_SUMMARY,
                                 IDC_P3_CHK_LAUNCH};
    static const int p4_ids[] = {IDC_P4_LBL_INFO, IDC_P4_LBL_DST, IDC_P4_DST,
                                 IDC_P4_BROWSE, IDC_P4_STATUS,
                                 IDC_P4_CHK_PURGE, IDC_P4_NOTE};
    size_t i;

    st->page = page;
    for (i = 0; i < sizeof(p0_ids) / sizeof(p0_ids[0]); i++) {
        ShowWindow(GetDlgItem(st->hwnd, p0_ids[i]),
                   page == PAGE_SOURCE ? SW_SHOW : SW_HIDE);
    }
    for (i = 0; i < sizeof(p1_ids) / sizeof(p1_ids[0]); i++) {
        ShowWindow(GetDlgItem(st->hwnd, p1_ids[i]),
                   page == PAGE_TARGET ? SW_SHOW : SW_HIDE);
    }
    for (i = 0; i < sizeof(p2_ids) / sizeof(p2_ids[0]); i++) {
        ShowWindow(GetDlgItem(st->hwnd, p2_ids[i]),
                   page == PAGE_PROGRESS ? SW_SHOW : SW_HIDE);
    }
    for (i = 0; i < sizeof(p3_ids) / sizeof(p3_ids[0]); i++) {
        ShowWindow(GetDlgItem(st->hwnd, p3_ids[i]),
                   page == PAGE_FINISH ? SW_SHOW : SW_HIDE);
    }
    for (i = 0; i < sizeof(p4_ids) / sizeof(p4_ids[0]); i++) {
        ShowWindow(GetDlgItem(st->hwnd, p4_ids[i]),
                   page == PAGE_UNINSTALL ? SW_SHOW : SW_HIDE);
    }

    ShowWindow(GetDlgItem(st->hwnd, IDC_BTN_UNINST_MODE),
               page == PAGE_SOURCE ? SW_SHOW : SW_HIDE);
    ShowWindow(
        GetDlgItem(st->hwnd, IDC_BTN_BACK),
        (page == PAGE_TARGET || page == PAGE_UNINSTALL) ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(st->hwnd, IDC_BTN_CANCEL),
               page == PAGE_FINISH ? SW_HIDE : SW_SHOW);
    EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_CANCEL),
                 page != PAGE_PROGRESS);
    EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_LANG), page != PAGE_PROGRESS);

    if (page == PAGE_SOURCE) {
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_TITLE,
            tr(st, "Schritt 1: Wo liegt dein Warcraft: Orcs & Humans?",
               "Step 1: Locate Your Warcraft: Orcs & Humans"));
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_SUB,
            tr(st,
               "Keine Blizzard-Dateien im Installer enthalten (BYOA). W\344hle deinen Originalordner.",
               "No Blizzard game files packed in installer (BYOA). Select your original game folder."));
        SetDlgItemTextA(st->hwnd, IDC_BTN_NEXT,
                        tr(st, "Weiter >", "Next >"));
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), st->src_valid);
    } else if (page == PAGE_TARGET) {
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_TITLE,
            tr(st, "Schritt 2: Installationsart & Zielordner",
               "Step 2: Installation Mode & Target Folder"));
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_SUB,
            tr(st,
               "Saubere Einbindung in deinen Originalordner oder separater Standalone-Ordner.",
               "Cleanly integrate into your original folder or install to a standalone folder."));
        SetDlgItemTextA(st->hwnd, IDC_BTN_NEXT,
                        tr(st, "Installieren >", "Install >"));
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), TRUE);
        sync_target_path_from_mode(st, 0);
        refresh_target_info(st);
    } else if (page == PAGE_PROGRESS) {
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_TITLE,
            tr(st, "Schritt 3: Einrichtung l\344uft...",
               "Step 3: Setting Up..."));
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_SUB,
            tr(st, "Bitte warten, Dateien werden gepr\374ft und eingerichtet.",
               "Please wait while files are validated and installed."));
        SetDlgItemTextA(st->hwnd, IDC_BTN_NEXT,
                        tr(st, "Bitte warten...", "Please wait..."));
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), FALSE);
    } else if (page == PAGE_FINISH) {
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_TITLE,
            st->install_ok
                ? tr(st, "Fertig: Warcraft Orc & Humans Forever ist bereit!",
                     "Done: Warcraft Orc & Humans Forever Is Ready!")
                : tr(st, "Einrichtung fehlgeschlagen", "Setup Failed"));
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_SUB,
            st->install_ok
                ? tr(st,
                     "Alle Pr\374fungen und Schritte wurden abgeschlossen.",
                     "All checks and setup steps completed.")
                : tr(st, "Bitte pr\374fe die Meldung unten.",
                     "Please review the details below."));
        SetDlgItemTextA(st->hwnd, IDC_BTN_NEXT,
                        tr(st, "Fertigstellen", "Finish"));
        EnableWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), TRUE);
        ShowWindow(GetDlgItem(st->hwnd, IDC_P3_CHK_LAUNCH),
                   (st->install_ok && st->installed_port_dir[0]) ? SW_SHOW
                                                                 : SW_HIDE);
    } else if (page == PAGE_UNINSTALL) {
        char dst[WAR_BYOA_MAX_PATH];
        char mpath[WAR_BYOA_MAX_PATH];
        char pdir[WAR_BYOA_MAX_PATH];

        SetDlgItemTextA(
            st->hwnd, IDC_HDR_TITLE,
            tr(st, "Deinstallieren & Originalzustand wiederherstellen",
               "Uninstall & Restore Original State"));
        SetDlgItemTextA(
            st->hwnd, IDC_HDR_SUB,
            tr(st,
               "Entfernt nur Port- und Installer-Dateien anhand des Manifests.",
               "Removes only port and installer files tracked in the manifest."));
        SetDlgItemTextA(st->hwnd, IDC_BTN_NEXT,
                        tr(st, "Deinstallieren", "Uninstall"));
        GetDlgItemTextA(st->hwnd, IDC_P4_DST, dst, sizeof(dst));
        if (!dst[0] ||
            !war_byoa_find_manifest(dst, mpath, sizeof(mpath), pdir,
                                    sizeof(pdir))) {
            char src[WAR_BYOA_MAX_PATH];
            int k;
            int found_inst = 0;

            GetDlgItemTextA(st->hwnd, IDC_P0_PATH, src, sizeof(src));
            if (src[0] &&
                war_byoa_find_manifest(src, mpath, sizeof(mpath), pdir,
                                       sizeof(pdir))) {
                SetDlgItemTextA(st->hwnd, IDC_P4_DST, src);
                found_inst = 1;
            }
            for (k = 0; !found_inst && k < st->source_count; k++) {
                if (war_byoa_find_manifest(st->sources[k].root_path, mpath,
                                           sizeof(mpath), pdir, sizeof(pdir))) {
                    SetDlgItemTextA(st->hwnd, IDC_P4_DST,
                                    st->sources[k].root_path);
                    found_inst = 1;
                }
            }
            if (!found_inst &&
                war_byoa_find_manifest(st->exe_dir, mpath, sizeof(mpath), pdir,
                                       sizeof(pdir))) {
                SetDlgItemTextA(st->hwnd, IDC_P4_DST, st->exe_dir);
                found_inst = 1;
            }
            if (!found_inst) {
                if (src[0]) {
                    SetDlgItemTextA(st->hwnd, IDC_P4_DST, src);
                } else {
                    SetDlgItemTextA(st->hwnd, IDC_P4_DST, st->exe_dir);
                }
            }
        }
        refresh_uninstall_status(st);
    }
    ShowWindow(GetDlgItem(st->hwnd, IDC_BTN_NEXT), SW_SHOW);
    InvalidateRect(st->hwnd, NULL, TRUE);
}

static void execute_install_now(WizardState *st)
{
    char src[WAR_BYOA_MAX_PATH];
    char dst[WAR_BYOA_MAX_PATH];
    WarByoaOptions opts;
    WarByoaInstallReport rep;
    WarByoaResult res;
    HWND hProg = GetDlgItem(st->hwnd, IDC_P2_PROG);

    st->busy = 1;
    st->install_ok = 0;
    st->install_step = 0;
    st->installed_port_dir[0] = '\0';
    SetDlgItemTextA(st->hwnd, IDC_P2_LOG, "");
    SetDlgItemTextA(
        st->hwnd, IDC_P2_STEP,
        tr(st, "Spieldateien und Zielordner werden gepr\374ft...",
           "Validating game files and target folder..."));
    SendMessageA(hProg, PBM_SETPOS, 15, 0);
    pump_ui_messages(st->hwnd);

    GetDlgItemTextA(st->hwnd, IDC_P0_PATH, src, sizeof(src));
    GetDlgItemTextA(st->hwnd, IDC_P1_DST, dst, sizeof(dst));

    memset(&opts, 0, sizeof(opts));
    opts.source_path = src;
    opts.output_dir = dst;
    opts.force =
        (IsDlgButtonChecked(st->hwnd, IDC_P1_CHK_FORCE) == BST_CHECKED);
    opts.no_patch =
        (IsDlgButtonChecked(st->hwnd, IDC_P1_CHK_PATCH) != BST_CHECKED);
    opts.mode = (IsDlgButtonChecked(st->hwnd, IDC_P1_RAD_INT) == BST_CHECKED)
                    ? WAR_BYOA_MODE_INTEGRATE
                    : WAR_BYOA_MODE_STANDALONE;
    opts.verbose = 1;
    opts.log_cb = wizard_log_cb;
    opts.log_user = st;
    if (st->payload_data && st->payload_size > 0) {
        opts.payload_data = st->payload_data;
        opts.payload_size = st->payload_size;
    } else {
        opts.port_source_dir = st->exe_dir;
    }

    res = war_byoa_install(&opts, &rep);
    if (res == WAR_BYOA_ERR_EXISTS && !opts.force) {
        char q[WAR_BYOA_MAX_PATH + 160];

        snprintf(
            q, sizeof(q),
            tr(st,
               "In '%s' ist Warcraft Forever bereits installiert.\n\nBestehende Installation aktualisieren / neu einrichten?",
               "Warcraft Forever is already installed at:\n%s\n\nUpdate / re-import existing installation?"),
            rep.port_dir);
        if (MessageBoxA(st->hwnd, q,
                        tr(st, "Installation aktualisieren?",
                           "Update Existing Installation?"),
                        MB_YESNO | MB_ICONQUESTION) == IDYES) {
            opts.force = 1;
            res = war_byoa_install(&opts, &rep);
        } else {
            st->busy = 0;
            show_wizard_page(st, PAGE_TARGET);
            return;
        }
    }

    if (res == WAR_BYOA_OK) {
        char exe_probe[WAR_BYOA_MAX_PATH + 64];

        SendMessageA(hProg, PBM_SETPOS, 100, 0);
        st->install_ok = 1;
        snprintf(st->installed_port_dir, sizeof(st->installed_port_dir), "%s",
                 rep.port_dir);
        snprintf(exe_probe, sizeof(exe_probe),
                 "%s\\Warcraft Orc & Humans Forever.exe", rep.port_dir);
        CheckDlgButton(
            st->hwnd, IDC_P3_CHK_LAUNCH,
            (GetFileAttributesA(exe_probe) != INVALID_FILE_ATTRIBUTES)
                ? BST_CHECKED
                : BST_UNCHECKED);

        SetDlgItemTextA(
            st->hwnd, IDC_P3_TITLE,
            tr(st, "Installation erfolgreich abgeschlossen!",
               "Installation completed successfully!"));
        snprintf(
            st->finish_summary, sizeof(st->finish_summary),
            tr(st,
               "Modus          : %s\r\n"
               "Spielordner    : %s\r\n"
               "DATA.WAR-Patch : %s\r\n"
               "Starter        : %s\r\n"
               "Uninstaller    : %s\\uninstall.exe\r\n"
               "                 (+ Windows-Apps & 'Uninstall Warcraft Forever.bat')\r\n\r\n"
               "Hinweis: Deine originalen Warcraft-Dateien bleiben unangetastet.\r\n"
               "\334ber den Uninstaller kannst du den Originalzustand jederzeit wiederherstellen.",
               "Mode           : %s\r\n"
               "Port Directory : %s\r\n"
               "DATA.WAR Patch : %s\r\n"
               "Launcher       : %s\r\n"
               "Uninstaller    : %s\\uninstall.exe\r\n"
               "                 (+ Windows Apps & 'Uninstall Warcraft Forever.bat')\r\n\r\n"
               "Note: Your original Warcraft files remain untouched.\r\n"
               "Run the uninstaller anytime to restore the original state."),
            rep.effective_mode == WAR_BYOA_MODE_INTEGRATE
                ? tr(st, "Sauber ins Originalverzeichnis eingebunden",
                     "Cleanly integrated into original folder")
                : tr(st, "Standalone-Ordner", "Standalone folder"),
            rep.port_dir,
            rep.data_war_patched
                ? tr(st, "5-Button-Multiplayer-Men\374 angewendet",
                     "5-button Multiplayer menu applied")
                : (rep.data_war_already_patched
                       ? tr(st, "Bereits vorhanden", "Already present")
                       : tr(st, "\334bersprungen", "Skipped")),
            rep.launcher_path[0] ? rep.launcher_path : exe_probe,
            rep.port_dir);
        SetDlgItemTextA(st->hwnd, IDC_P3_SUMMARY, st->finish_summary);
    } else {
        SendMessageA(hProg, PBM_SETPOS, 0, 0);
        st->install_ok = 0;
        SetDlgItemTextA(
            st->hwnd, IDC_P3_TITLE,
            tr(st, "Installation fehlgeschlagen", "Installation failed"));
        snprintf(st->finish_summary, sizeof(st->finish_summary), "%s",
                 rep.message);
        SetDlgItemTextA(st->hwnd, IDC_P3_SUMMARY, st->finish_summary);
    }

    st->busy = 0;
    show_wizard_page(st, PAGE_FINISH);
}

static void execute_uninstall_now(WizardState *st)
{
    char dst[WAR_BYOA_MAX_PATH];
    char mpath[WAR_BYOA_MAX_PATH];
    char pdir[WAR_BYOA_MAX_PATH];
    char q[WAR_BYOA_MAX_PATH + 192];
    WarByoaUninstallOptions uopts;
    WarByoaUninstallReport urep;
    WarByoaResult res;

    GetDlgItemTextA(st->hwnd, IDC_P4_DST, dst, sizeof(dst));
    if (!dst[0] ||
        !war_byoa_find_manifest(dst, mpath, sizeof(mpath), pdir, sizeof(pdir))) {
        return;
    }
    snprintf(
        q, sizeof(q),
        tr(st,
           "Warcraft Orc & Humans Forever wirklich aus folgendem Ordner entfernen?\n\n%s\n\nOriginale Spieldateien (DATA\\, DRIVERS\\, WAR.EXE) bleiben unber\xfchrt.",
           "Remove Warcraft Orc & Humans Forever from:\n\n%s\n\nOriginal game files (DATA\\, DRIVERS\\, WAR.EXE) will NOT be touched."),
        pdir);
    if (MessageBoxA(st->hwnd, q,
                    tr(st, "Deinstallation best\xe4tigen",
                       "Confirm Uninstall"),
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }

    memset(&uopts, 0, sizeof(uopts));
    uopts.target_dir = dst;
    uopts.purge_saves =
        (IsDlgButtonChecked(st->hwnd, IDC_P4_CHK_PURGE) == BST_CHECKED);
    uopts.verbose = 0;
    res = war_byoa_uninstall(&uopts, &urep);

    if (res == WAR_BYOA_OK) {
        st->install_ok = 1;
        st->installed_port_dir[0] = '\0';
        SetDlgItemTextA(
            st->hwnd, IDC_P3_TITLE,
            tr(st, "Originalzustand erfolgreich wiederhergestellt!",
               "Original state restored successfully!"));
        snprintf(st->finish_summary, sizeof(st->finish_summary), "%s",
                 urep.message);
        SetDlgItemTextA(st->hwnd, IDC_P3_SUMMARY, st->finish_summary);
        show_wizard_page(st, PAGE_FINISH);
    } else {
        MessageBoxA(st->hwnd, urep.message,
                    tr(st, "Deinstallation fehlgeschlagen", "Uninstall Failed"),
                    MB_OK | MB_ICONERROR);
    }
}

static void launch_installed_game(const WizardState *st)
{
    char exe[WAR_BYOA_MAX_PATH + 64];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    if (!st->installed_port_dir[0]) {
        return;
    }
    snprintf(exe, sizeof(exe), "%s\\Warcraft Orc & Humans Forever.exe",
             st->installed_port_dir);
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    if (CreateProcessA(exe, NULL, NULL, NULL, FALSE, 0, NULL,
                       st->installed_port_dir, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    } else {
        MessageBoxA(st->hwnd,
                    tr(st, "Spiel konnte nicht gestartet werden.",
                       "Could not launch Warcraft Orc & Humans Forever.exe."),
                    "Setup", MB_OK | MB_ICONERROR);
    }
}

static LRESULT CALLBACK wizard_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam,
                                        LPARAM lParam)
{
    WizardState *st =
        (WizardState *)(LONG_PTR)GetWindowLongPtrA(hwnd, GWLP_USERDATA);

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTA *cs = (CREATESTRUCTA *)lParam;
        HWND ctrl;

        st = (WizardState *)cs->lpCreateParams;
        st->hwnd = hwnd;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)st);

        SendMessageA(hwnd, WM_SETICON, ICON_BIG, (LPARAM)st->icon_big);
        SendMessageA(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)st->icon_small);

        /* Top White Header Banner */
        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_ICON,
                               16, 16, 32, 32, hwnd, NULL, cs->hInstance, NULL);
        SendMessageA(ctrl, STM_SETICON, (WPARAM)st->icon_big, 0);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE, 60, 13,
                               500, 22, hwnd, (HMENU)IDC_HDR_TITLE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_title, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE, 60, 38,
                               510, 20, hwnd, (HMENU)IDC_HDR_SUB,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "EN",
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP, 586, 18, 38,
                               24, hwnd, (HMENU)IDC_BTN_LANG, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        /* Top Divider */
        CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
                        0, 68, 640, 2, hwnd, NULL, cs->hInstance, NULL);

        /* --- Page 0: Source Selection & Verification --- */
        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 86, 604, 18, hwnd,
                               (HMENU)IDC_P0_LBL_DET, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(
            0, "COMBOBOX", "",
            WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 18, 108, 492,
            200, hwnd, (HMENU)IDC_P0_COMBO, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 518, 107,
                               104, 24, hwnd, (HMENU)IDC_P0_SCAN, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 146, 604, 18,
                               hwnd, (HMENU)IDC_P0_LBL_PATH, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                               WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 18, 168,
                               400, 24, hwnd, (HMENU)IDC_P0_PATH, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 426, 167,
                               104, 25, hwnd, (HMENU)IDC_P0_BROWSE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 536, 167,
                               86, 25, hwnd, (HMENU)IDC_P0_CHECK, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | BS_GROUPBOX, 18,
                               208, 604, 198, hwnd, (HMENU)IDC_P0_GRP_VAL,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 32, 232, 576, 22,
                               hwnd, (HMENU)IDC_P0_VAL_TITLE, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 32, 260, 576, 134,
                               hwnd, (HMENU)IDC_P0_VAL_BODY, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        /* --- Page 1: Target & Mode --- */
        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | BS_GROUPBOX, 18, 84,
                               604, 166, hwnd, (HMENU)IDC_P1_GRP_MODE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(
            0, "BUTTON", "",
            WS_CHILD | WS_TABSTOP | BS_AUTORADIOBUTTON | WS_GROUP, 32, 108,
            576, 20, hwnd, (HMENU)IDC_P1_RAD_INT, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 52, 130, 556, 36,
                               hwnd, (HMENU)IDC_P1_DESC_INT, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "",
                               WS_CHILD | WS_TABSTOP | BS_AUTORADIOBUTTON, 32,
                               176, 576, 20, hwnd, (HMENU)IDC_P1_RAD_STD,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 52, 198, 556, 36,
                               hwnd, (HMENU)IDC_P1_DESC_STD, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        {
            char exe_data_probe[WAR_BYOA_MAX_PATH + 32];
            int exe_has_data = 0;

            snprintf(exe_data_probe, sizeof(exe_data_probe),
                     "%s\\DATA\\DATA.WAR", st->exe_dir);
            exe_has_data =
                (GetFileAttributesA(exe_data_probe) != INVALID_FILE_ATTRIBUTES);

            if ((st->payload_data && st->payload_size > 0) || exe_has_data) {
                CheckDlgButton(hwnd, IDC_P1_RAD_INT, BST_CHECKED);
            } else {
                CheckDlgButton(hwnd, IDC_P1_RAD_STD, BST_CHECKED);
            }
        }

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 264, 604, 18,
                               hwnd, (HMENU)IDC_P1_LBL_DST, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                               WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 18, 286,
                               492, 24, hwnd, (HMENU)IDC_P1_DST, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 518, 285,
                               104, 25, hwnd, (HMENU)IDC_P1_BROWSE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 316, 604, 20,
                               hwnd, (HMENU)IDC_P1_DST_INFO, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "",
                               WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 18, 348,
                               604, 22, hwnd, (HMENU)IDC_P1_CHK_PATCH,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);
        CheckDlgButton(hwnd, IDC_P1_CHK_PATCH, BST_CHECKED);

        ctrl = CreateWindowExA(0, "BUTTON", "",
                               WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 18, 374,
                               604, 22, hwnd, (HMENU)IDC_P1_CHK_FORCE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        /* --- Page 2: Progress --- */
        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 90, 604, 22, hwnd,
                               (HMENU)IDC_P2_STEP, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(0, PROGRESS_CLASSA, "", WS_CHILD, 18, 120, 604,
                               20, hwnd, (HMENU)IDC_P2_PROG, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

        ctrl = CreateWindowExA(
            WS_EX_CLIENTEDGE, "EDIT", "",
            WS_CHILD | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            18, 154, 604, 250, hwnd, (HMENU)IDC_P2_LOG, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        /* --- Page 3: Finish --- */
        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 92, 604, 26, hwnd,
                               (HMENU)IDC_P3_TITLE, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_title, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 132, 604, 190,
                               hwnd, (HMENU)IDC_P3_SUMMARY, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "",
                               WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 18, 344,
                               604, 24, hwnd, (HMENU)IDC_P3_CHK_LAUNCH,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);
        CheckDlgButton(hwnd, IDC_P3_CHK_LAUNCH, BST_CHECKED);

        /* --- Page 4: Uninstall --- */
        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 90, 604, 36, hwnd,
                               (HMENU)IDC_P4_LBL_INFO, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 136, 604, 18,
                               hwnd, (HMENU)IDC_P4_LBL_DST, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                               WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 18, 158,
                               492, 24, hwnd, (HMENU)IDC_P4_DST, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 518, 157,
                               104, 25, hwnd, (HMENU)IDC_P4_BROWSE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 198, 604, 60,
                               hwnd, (HMENU)IDC_P4_STATUS, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "",
                               WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 18, 276,
                               604, 22, hwnd, (HMENU)IDC_P4_CHK_PURGE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "STATIC", "", WS_CHILD, 18, 320, 604, 36,
                               hwnd, (HMENU)IDC_P4_NOTE, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        /* Bottom Divider & Footer Buttons */
        CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
                        0, 422, 640, 2, hwnd, NULL, cs->hInstance, NULL);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 18, 434,
                               130, 28, hwnd, (HMENU)IDC_BTN_UNINST_MODE,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 310, 434,
                               98, 28, hwnd, (HMENU)IDC_BTN_BACK, cs->hInstance,
                               NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        ctrl = CreateWindowExA(
            0, "BUTTON", "",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 414, 434,
            106, 28, hwnd, (HMENU)IDC_BTN_NEXT, cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font_bold, TRUE);

        ctrl = CreateWindowExA(0, "BUTTON", "", WS_CHILD | WS_TABSTOP, 526, 434,
                               96, 28, hwnd, (HMENU)IDC_BTN_CANCEL,
                               cs->hInstance, NULL);
        SendMessageA(ctrl, WM_SETFONT, (WPARAM)st->font, TRUE);

        apply_language_texts(st);
        scan_sources_into_combo(st);
        show_wizard_page(st, PAGE_SOURCE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT hdr = {0, 0, 640, 68};

        FillRect(hdc, &hdr, st ? st->white_brush : (HBRUSH)GetStockObject(WHITE_BRUSH));
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND ctrl = (HWND)lParam;
        int cid = GetDlgCtrlID(ctrl);

        if (cid == IDC_HDR_TITLE || cid == IDC_HDR_SUB) {
            SetBkColor(hdc, RGB(255, 255, 255));
            SetTextColor(hdc, cid == IDC_HDR_TITLE ? RGB(20, 20, 20)
                                                   : RGB(90, 90, 90));
            return (LRESULT)st->white_brush;
        }
        if (cid == IDC_P0_VAL_TITLE && st) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, st->src_valid ? RGB(0, 128, 32)
                                            : RGB(185, 28, 28));
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
        }
        if (cid == IDC_P3_TITLE && st) {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, st->install_ok ? RGB(0, 128, 32)
                                             : RGB(185, 28, 28));
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
        }
        break;
    }

    case WM_TIMER:
        if (wParam == IDT_RUN_INSTALL && st) {
            KillTimer(hwnd, IDT_RUN_INSTALL);
            execute_install_now(st);
            return 0;
        }
        break;

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (!st || st->busy) {
            return 0;
        }
        if (id == IDC_BTN_LANG) {
            st->lang_de = !st->lang_de;
            apply_language_texts(st);
            refresh_source_validation(st);
            show_wizard_page(st, st->page);
        } else if (id == IDC_P0_COMBO && code == CBN_SELCHANGE) {
            int sel = (int)SendMessageA(GetDlgItem(hwnd, IDC_P0_COMBO),
                                        CB_GETCURSEL, 0, 0);

            if (sel >= 0 && sel < st->source_count) {
                SetDlgItemTextA(hwnd, IDC_P0_PATH, st->sources[sel].root_path);
                st->target_edited_manually = 0;
                refresh_source_validation(st);
            }
        } else if (id == IDC_P0_SCAN) {
            st->target_edited_manually = 0;
            scan_sources_into_combo(st);
        } else if (id == IDC_P0_CHECK ||
                   (id == IDC_P0_PATH && code == EN_KILLFOCUS)) {
            refresh_source_validation(st);
        } else if (id == IDC_P0_BROWSE) {
            char chosen[WAR_BYOA_MAX_PATH];

            if (browse_for_folder_modern(
                    hwnd,
                    tr(st,
                       "Originalen Warcraft: Orcs & Humans Ordner ausw\xe4hlen",
                       "Select original Warcraft: Orcs & Humans folder"),
                    chosen, sizeof(chosen))) {
                SetDlgItemTextA(hwnd, IDC_P0_PATH, chosen);
                st->target_edited_manually = 0;
                refresh_source_validation(st);
            }
        } else if (id == IDC_P1_RAD_INT || id == IDC_P1_RAD_STD) {
            st->target_edited_manually = 0;
            sync_target_path_from_mode(st, 1);
            refresh_target_info(st);
        } else if (id == IDC_P1_DST && code == EN_CHANGE) {
            if (GetFocus() == GetDlgItem(hwnd, IDC_P1_DST)) {
                st->target_edited_manually = 1;
            }
            refresh_target_info(st);
        } else if (id == IDC_P1_BROWSE) {
            char chosen[WAR_BYOA_MAX_PATH];

            if (browse_for_folder_modern(
                    hwnd,
                    tr(st, "Zielordner ausw\xe4hlen", "Select target folder"),
                    chosen, sizeof(chosen))) {
                st->target_edited_manually = 1;
                SetDlgItemTextA(hwnd, IDC_P1_DST, chosen);
                refresh_target_info(st);
            }
        } else if (id == IDC_P4_BROWSE) {
            char chosen[WAR_BYOA_MAX_PATH];

            if (browse_for_folder_modern(
                    hwnd,
                    tr(st, "Ordner f\xfcr Deinstallation ausw\xe4hlen",
                       "Select folder to uninstall"),
                    chosen, sizeof(chosen))) {
                SetDlgItemTextA(hwnd, IDC_P4_DST, chosen);
                refresh_uninstall_status(st);
            }
        } else if (id == IDC_P4_DST && code == EN_CHANGE) {
            refresh_uninstall_status(st);
        } else if (id == IDC_BTN_UNINST_MODE) {
            show_wizard_page(st, PAGE_UNINSTALL);
        } else if (id == IDC_BTN_BACK) {
            show_wizard_page(st, PAGE_SOURCE);
        } else if (id == IDC_BTN_NEXT) {
            if (st->page == PAGE_SOURCE) {
                refresh_source_validation(st);
                if (st->src_valid) {
                    show_wizard_page(st, PAGE_TARGET);
                }
            } else if (st->page == PAGE_TARGET) {
                char dst[WAR_BYOA_MAX_PATH];

                GetDlgItemTextA(hwnd, IDC_P1_DST, dst, sizeof(dst));
                if (!dst[0]) {
                    MessageBoxA(
                        hwnd,
                        tr(st, "Bitte gib einen Zielordner an.",
                           "Please enter a target folder."),
                        "Setup", MB_OK | MB_ICONWARNING);
                    return 0;
                }
                show_wizard_page(st, PAGE_PROGRESS);
                SetTimer(hwnd, IDT_RUN_INSTALL, 40, NULL);
            } else if (st->page == PAGE_UNINSTALL) {
                execute_uninstall_now(st);
            } else if (st->page == PAGE_FINISH) {
                if (st->install_ok &&
                    IsDlgButtonChecked(hwnd, IDC_P3_CHK_LAUNCH) ==
                        BST_CHECKED) {
                    launch_installed_game(st);
                }
                PostMessageA(hwnd, WM_CLOSE, 0, 0);
            }
        } else if (id == IDC_BTN_CANCEL) {
            PostMessageA(hwnd, WM_CLOSE, 0, 0);
        }
        return 0;
    }

    case WM_CLOSE:
        if (st && st->busy) {
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

static int run_gui_wizard(HINSTANCE hInst, const unsigned char *payload,
                          size_t payload_size, const char *exe_dir)
{
    INITCOMMONCONTROLSEX icc;
    WNDCLASSEXA wc;
    WizardState st;
    HWND hwnd;
    MSG msg;
    RECT rc = {0, 0, 640, 480};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    int sx, sy, wx, wy;
    HANDLE hActCtx = INVALID_HANDLE_VALUE;
    ULONG_PTR actCookie = 0;

    {
        HMODULE u32 = GetModuleHandleA("user32.dll");
        typedef BOOL(WINAPI * SetDpiFn)(void);
        SetDpiFn pDpi = u32 ? (SetDpiFn)(void *)GetProcAddress(
                                  u32, "SetProcessDPIAware")
                            : NULL;
        if (pDpi) {
            pDpi();
        }
    }
    {
        char sys_dir[MAX_PATH];
        ACTCTXA act;

        if (GetSystemDirectoryA(sys_dir, sizeof(sys_dir)) > 0) {
            char shell_dll[MAX_PATH + 32];

            snprintf(shell_dll, sizeof(shell_dll), "%s\\shell32.dll", sys_dir);
            memset(&act, 0, sizeof(act));
            act.cbSize = sizeof(act);
            act.dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID;
            act.lpSource = shell_dll;
            act.lpResourceName = MAKEINTRESOURCEA(124);
            hActCtx = CreateActCtxA(&act);
            if (hActCtx != INVALID_HANDLE_VALUE) {
                ActivateActCtx(hActCtx, &actCookie);
            }
        }
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    memset(&icc, 0, sizeof(icc));
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    memset(&st, 0, sizeof(st));
    st.lang_de = detect_default_german();
    st.payload_data = payload;
    st.payload_size = payload_size;
    snprintf(st.exe_dir, sizeof(st.exe_dir), "%s", exe_dir);
    st.white_brush = CreateSolidBrush(RGB(255, 255, 255));
    st.font = CreateFontA(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    st.font_bold = CreateFontA(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    st.font_title = CreateFontA(-16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    st.icon_big = (HICON)LoadImageA(hInst, MAKEINTRESOURCEA(IDR_BYOA_ICON),
                                    IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    st.icon_small = (HICON)LoadImageA(hInst, MAKEINTRESOURCEA(IDR_BYOA_ICON),
                                      IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wizard_wnd_proc;
    wc.hInstance = hInst;
    wc.hIcon = st.icon_big;
    wc.hIconSm = st.icon_small;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "WarcraftForeverWizardWnd";

    RegisterClassExA(&wc);
    AdjustWindowRect(&rc, style, FALSE);
    wx = rc.right - rc.left;
    wy = rc.bottom - rc.top;
    sx = (GetSystemMetrics(SM_CXSCREEN) - wx) / 2;
    sy = (GetSystemMetrics(SM_CYSCREEN) - wy) / 2;
    if (sx < 0) {
        sx = 0;
    }
    if (sy < 0) {
        sy = 0;
    }

    hwnd = CreateWindowExA(0, wc.lpszClassName,
                           "Warcraft Orc & Humans Forever - Setup", style, sx,
                           sy, wx, wy, NULL, NULL, hInst, &st);
    if (!hwnd) {
        return 1;
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    if (st.white_brush) {
        DeleteObject(st.white_brush);
    }
    if (st.font) {
        DeleteObject(st.font);
    }
    if (st.font_bold) {
        DeleteObject(st.font_bold);
    }
    if (st.font_title) {
        DeleteObject(st.font_title);
    }
    if (st.icon_big) {
        DestroyIcon(st.icon_big);
    }
    if (st.icon_small) {
        DestroyIcon(st.icon_small);
    }
    CoUninitialize();
    if (actCookie) {
        DeactivateActCtx(0, actCookie);
    }
    if (hActCtx != INVALID_HANDLE_VALUE) {
        ReleaseActCtx(hActCtx);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine,
                   int nCmdShow)
{
    (void)hPrev;
    (void)lpCmdLine;
    (void)nCmdShow;
    int argc = __argc;
    char **argv = __argv;
#else
int main(int argc, char **argv)
{
    void *hInst = NULL;
#endif
    const unsigned char *payload = NULL;
    size_t payload_size = 0;
    char exe_dir[WAR_BYOA_MAX_PATH];
    const char *source_arg = NULL;
    const char *target_arg = NULL;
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
    int opt_quiet = 0;
    int opt_verbose = 0;
    int opt_verify_payload = 0;
    int opt_assets_only = 0;
    WarByoaDetectedSource sources[WAR_BYOA_MAX_SOURCES];
    int found_count = 0;
    int i;

    get_exe_dir(exe_dir, sizeof(exe_dir));
#ifndef BYOA_PORTABLE_INSTALLER
    get_embedded_payload(&payload, &payload_size);
#endif

    /* Launch GUI Wizard when started without CLI options */
    if (argc <= 1) {
#ifdef _WIN32
        return run_gui_wizard(hInst, payload, payload_size, exe_dir);
#else
        print_usage("Warcraft-Orc-and-Humans-Forever-Setup.exe");
        return 0;
#endif
    }

    attach_console_if_needed();

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            print_usage("Warcraft-Orc-and-Humans-Forever-Setup.exe");
            return 0;
        } else if ((strcmp(a, "-s") == 0 || strcmp(a, "--source") == 0) &&
                   i + 1 < argc) {
            source_arg = argv[++i];
        } else if ((strcmp(a, "-o") == 0 || strcmp(a, "--output") == 0 ||
                    strcmp(a, "-t") == 0 || strcmp(a, "--target") == 0) &&
                   i + 1 < argc) {
            target_arg = argv[++i];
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
        } else if (strcmp(a, "-q") == 0 || strcmp(a, "--quiet") == 0) {
            opt_quiet = 1;
        } else if (strcmp(a, "-v") == 0 || strcmp(a, "--verbose") == 0) {
            opt_verbose = 1;
        } else if (strcmp(a, "--verify-payload") == 0) {
            opt_verify_payload = 1;
        } else if (strcmp(a, "--assets-only") == 0) {
            opt_assets_only = 1;
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", a);
            return 2;
        }
    }

    if (opt_verify_payload) {
        int fcnt = 0;
        size_t rtot = 0;

        if (!payload || !war_byoa_payload_validate(payload, payload_size, &fcnt,
                                                   &rtot)) {
            fprintf(stderr,
                    "[ERROR] Embedded port payload missing or failed asset-free verification.\n");
            return WAR_BYOA_ERR_PAYLOAD;
        }
        printf("[OK] Embedded asset-free port payload verified: %d files, %u bytes raw (%u bytes packed)\n",
               fcnt, (unsigned)rtot, (unsigned)payload_size);
        return 0;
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
        WarByoaResult res;

        if (!target_arg || !*target_arg) {
            target_arg = exe_dir;
        }
        if (!opt_yes && !opt_dry_run) {
            char ans[16];

            printf("Uninstall Warcraft Orc & Humans Forever from '%s'? [y/N]: ",
                   target_arg);
            fflush(stdout);
            if (!fgets(ans, sizeof(ans), stdin) ||
                tolower((unsigned char)ans[0]) != 'y') {
                printf("Cancelled.\n");
                return 0;
            }
        }
        memset(&uopts, 0, sizeof(uopts));
        uopts.target_dir = target_arg;
        uopts.dry_run = opt_dry_run;
        uopts.purge_saves = opt_purge_saves;
        uopts.verbose = opt_verbose;
        uopts.log_cb = opt_quiet ? NULL : console_log_cb;
        res = war_byoa_uninstall(&uopts, &urep);
        if (res != WAR_BYOA_OK) {
            fprintf(stderr, "[ERROR] %s\n", urep.message);
            return (int)res;
        }
        if (!opt_quiet) {
            printf("[OK] %s\n", urep.message);
        }
        return 0;
    }

    if (!source_arg && opt_auto) {
        found_count =
            war_byoa_discover_sources(sources, WAR_BYOA_MAX_SOURCES);
        for (i = 0; i < found_count; i++) {
            WarByoaValidation val;

            if (war_byoa_validate_source(sources[i].game_dir, &val, 0, NULL,
                                         NULL)) {
                source_arg = sources[i].root_path;
                break;
            }
        }
    }
    if (!source_arg) {
        fprintf(stderr,
                "Error: No source path specified (use --source <path> or --auto).\n");
        return WAR_BYOA_ERR_NOT_FOUND;
    }
    if (!target_arg || !*target_arg) {
#ifdef BYOA_PORTABLE_INSTALLER
        target_arg = exe_dir;
#else
        WarByoaDetectedSource sdet;

        if (war_byoa_probe_path(source_arg, &sdet)) {
            target_arg = sdet.root_path;
        } else {
            target_arg = source_arg;
        }
#endif
    }

    {
        WarByoaOptions opts;
        WarByoaInstallReport rep;
        WarByoaResult res;

        memset(&opts, 0, sizeof(opts));
        opts.source_path = source_arg;
        opts.output_dir = target_arg;
        opts.mode = opt_mode;
        opts.dry_run = opt_dry_run;
        opts.force = opt_force;
        opts.no_patch = opt_no_patch;
        opts.no_launcher = opt_no_launcher;
        opts.verbose = opt_verbose;
        opts.log_cb = opt_quiet ? NULL : console_log_cb;
        if (payload && payload_size > 0) {
            opts.payload_data = payload;
            opts.payload_size = payload_size;
        } else if (!opt_assets_only) {
            opts.port_source_dir = exe_dir;
        }

        res = war_byoa_install(&opts, &rep);
        if (res != WAR_BYOA_OK) {
            fprintf(stderr, "[ERROR] %s\n", rep.message);
            return (int)res;
        }
        if (!opt_quiet) {
            printf("[OK] %s\n", rep.message);
            if (!opt_dry_run) {
                printf("  Mode           : %s\n",
                       war_byoa_install_mode_name(rep.effective_mode));
                printf("  Port Directory : %s\n", rep.port_dir);
                if (rep.launcher_path[0]) {
                    printf("  Launcher       : %s\n", rep.launcher_path);
                }
                printf("  Manifest       : %s\n", rep.manifest_path);
            }
        }
        return 0;
    }
}
