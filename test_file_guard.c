/* Tests file_guard.c with real files: a wrong current folder, and a file that another handle keeps for itself for a moment. */
#include <windows.h>
static char folder[MAX_PATH];
#define FILE_TEST
#define GAME_FOLDER folder
#include "file_guard.c"

static int failed;
static void check(int ok, const char *what) { printf("%-6s %s\n", ok ? "ok" : "FAILED", what); failed += !ok; }
static void *__cdecl plain(const char *name, const char *mode) { return fopen(name, mode); }
static HANDLE keeper;
static DWORD WINAPI let_go(LPVOID unused) { (void)unused; Sleep(120); CloseHandle(keeper); return 0; }

int main(void) {
    char temp[MAX_PATH], file[MAX_PATH + 20], line[8] = "";
    GetTempPathA(sizeof temp, temp);
    snprintf(folder, sizeof folder, "%sfile_guard_test\\", temp);
    CreateDirectoryA(folder, NULL);
    snprintf(file, sizeof file, "%sSKY.DAT", folder);
    snprintf(g_log, sizeof g_log, "%stest.log", folder);
    FILE *f = fopen(file, "wb");
    fputs("sky", f);
    fclose(f);
    uint8_t *code = VirtualAlloc(NULL, 16, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    code[0] = 0xE9;
    *(int32_t *)(void *)(code + 1) = (int32_t)((uint8_t *)(void *)plain - (code + 5));
    Open open = (Open)(void *)code;
    SetCurrentDirectoryA(temp);
    check(!open("SKY.DAT", "rb"), "without the add-on the wrong folder gives no file");
    check(install(code), "install");
    f = open("SKY.DAT", "rb");
    check(f && fgets(line, sizeof line, f) && !strcmp(line, "sky"), "with it the file opens");
    if (f) fclose(f);
    SetCurrentDirectoryA(folder);
    keeper = CreateFileA(file, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    HANDLE thread = CreateThread(NULL, 0, let_go, NULL, 0, NULL);
    f = open("SKY.DAT", "rb");
    check(f != NULL, "a file that is taken for a moment opens too");
    if (f) fclose(f);
    WaitForSingleObject(thread, INFINITE);
    DWORD start = GetTickCount();
    check(!open("NOTHING.DAT", "rb") && GetTickCount() - start < 15, "a file that does not exist is no file, at once");
    f = open("NEW.DAT", "wb");
    check(f != NULL, "writing is not touched");
    if (f) fclose(f);
    code[0] = 0x90;
    check(!install(code), "other code stays");
    SetCurrentDirectoryA(temp);
    static const char *const names[] = {"SKY.DAT", "NEW.DAT", "test.log"};
    for (int i = 0; i < 3; i++) { snprintf(file, sizeof file, "%s%s", folder, names[i]); DeleteFileA(file); }
    RemoveDirectoryA(folder);
    printf("%d failed\n", failed);
    return failed;
}
