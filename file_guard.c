/* AppRecipes.FileGuard.asi 1.0.0: opens a file of GTA San Andreas 1.0 US again when opening it failed.
 *
 * The game goes to a folder, for example data, and then opens its files there by their short names. It does not check whether that worked,
 * and crashes when it reads. Opening fails when another program or mod has just gone to another folder, or keeps the file for itself for
 * a moment. When a file that exists could not be opened for reading, we open it by its full name, up to TRIES times. The log has the
 * reason. Files that do not exist stay as they are, because the game asks for some of them only to see whether they are there. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef FILE_TEST
#define OPEN_FILE ((uint8_t *)0x538900u)       /* CFileMgr::OpenFile: jmp fopen */
#define GAME_FOLDER ((const char *)0xB71A60u)  /* CFileMgr::ms_dirName: the folder that the game is in, with a backslash at the end */
#endif
#define TRIES 25
#define PAUSE_MS 20
#define LINES 40

typedef void *(__cdecl *Open)(const char *name, const char *mode);
static Open g_open;
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static void *__cdecl open_file(const char *name, const char *mode) {
    static int lines;
    SetLastError(0);
    void *file = g_open(name, mode);
    if (file || !name || !mode || mode[0] != 'r') return file;
    DWORD reason = GetLastError();
    char path[MAX_PATH * 2], now[MAX_PATH] = "";
    snprintf(path, sizeof path, "%s%s", strchr(name, ':') ? "" : GAME_FOLDER, name);
    DWORD kind = GetFileAttributesA(path);
    if (kind == INVALID_FILE_ATTRIBUTES || kind & FILE_ATTRIBUTE_DIRECTORY) return NULL;
    GetCurrentDirectoryA(sizeof now, now);
    int tries = 0;
    while (!file && tries < TRIES) {
        if (tries++) Sleep(PAUSE_MS);
        file = g_open(path, mode);
    }
    if (lines < LINES && ++lines)
        log_line("Opening %s failed (Windows error %lu, the current folder was %s). %s after %d more tries.", path, reason, now, file ? "It worked" : "It still failed", tries);
    return file;
}

static int install(uint8_t *code) {
    DWORD protection;
    if (code[0] != 0xE9 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return 0;
    int32_t *offset = (int32_t *)(void *)(code + 1);
    g_open = (Open)(void *)(code + 5 + *offset);
    *offset = (int32_t)((uint8_t *)(void *)open_file - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return 1;
}

#ifndef FILE_TEST
BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
    char *dot = strrchr(g_log, '.');
    if (!n || n >= MAX_PATH || !dot) return TRUE;
    strcpy(dot, ".log");
    log_line(install(OPEN_FILE) ? "1.0.0 on." : "The code that opens files is not what we expect: off.");
    return TRUE;
}
#endif
