// MuLauncher - Lightweight Win32 All-in-One Server Launcher (Windows & Winlator/Wine friendly)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct ServiceEntry {
    const char* key;
    const char* name;
    const char* pattern;
    DWORD delayMs;
    bool optional;
    char resolvedExe[MAX_PATH];
    PROCESS_INFORMATION pi;
    bool hasProc;
    int restarts;
};

static ServiceEntry g_services[] = {
    { "CS",   "ConnectServer", "*ConnectServer*.exe", 2000, false, "", {0}, false, 0 },
    { "DS",   "DataServer",    "*DataServer*.exe",    2000, false, "", {0}, false, 0 },
    { "JS",   "JoinServer",    "*JoinServer*.exe",    2000, false, "", {0}, false, 0 },
    { "GS",   "GameServer",    "*GameServer.exe",     2000, false, "", {0}, false, 0 },
    { "GSCS", "GameServerCS",  "*GameServerCS*.exe",  1000, true,  "", {0}, false, 0 },
};
static const int g_serviceCount = (int)(sizeof(g_services) / sizeof(g_services[0]));

static void GetBaseDir(char* out, DWORD cap) {
    DWORD n = GetModuleFileNameA(NULL, out, cap);
    if (n == 0 || n >= cap) {
        strncpy(out, ".", cap - 1);
        out[cap - 1] = '\0';
        return;
    }
    char* slash = strrchr(out, '\\');
    if (slash) *slash = '\0';
}

static bool FindServiceExe(const char* baseDir, const char* pattern, char* outPath, DWORD cap) {
    char search[MAX_PATH];
    snprintf(search, sizeof(search), "%s\\%s", baseDir, pattern);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(search, &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            if (_stricmp(fd.cFileName, "MuLauncher.exe") != 0) {
                snprintf(outPath, cap, "%s\\%s", baseDir, fd.cFileName);
                found = true;
                break;
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return found;
}

static bool IsAlive(ServiceEntry* s) {
    if (!s->hasProc || s->pi.hProcess == NULL) return false;
    DWORD code = 0;
    if (!GetExitCodeProcess(s->pi.hProcess, &code)) return false;
    return code == STILL_ACTIVE;
}

static void CloseProcHandles(ServiceEntry* s) {
    if (s->pi.hThread)  { CloseHandle(s->pi.hThread);  s->pi.hThread = NULL; }
    if (s->pi.hProcess) { CloseHandle(s->pi.hProcess); s->pi.hProcess = NULL; }
    s->hasProc = false;
}

static void StartServiceEntry(const char* baseDir, ServiceEntry* s) {
    if (s->resolvedExe[0] == '\0') {
        if (!FindServiceExe(baseDir, s->pattern, s->resolvedExe, sizeof(s->resolvedExe))) {
            if (!s->optional) {
                printf("[MISSING] %-14s (%s)\n", s->name, s->pattern);
            }
            return;
        }
    }
    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWMINNOACTIVE;

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));

    char cmdLine[MAX_PATH + 4];
    snprintf(cmdLine, sizeof(cmdLine), "\"%s\"", s->resolvedExe);

    if (CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, 0, NULL, baseDir, &si, &pi)) {
        CloseProcHandles(s);
        s->pi = pi;
        s->hasProc = true;
    } else {
        printf("[ERROR] Failed to launch %s (err=%lu)\n", s->name, GetLastError());
    }
}

static void StopAll() {
    for (int i = g_serviceCount - 1; i >= 0; --i) {
        if (IsAlive(&g_services[i])) {
            TerminateProcess(g_services[i].pi.hProcess, 0);
            WaitForSingleObject(g_services[i].pi.hProcess, 2000);
        }
        CloseProcHandles(&g_services[i]);
    }
}

static void StartAll(const char* baseDir) {
    for (int i = 0; i < g_serviceCount; ++i) {
        if (!FindServiceExe(baseDir, g_services[i].pattern, g_services[i].resolvedExe, sizeof(g_services[i].resolvedExe))) {
            continue;
        }
        if (!IsAlive(&g_services[i])) {
            StartServiceEntry(baseDir, &g_services[i]);
            Sleep(g_services[i].delayMs);
        }
    }
}

int main() {
    char baseDir[MAX_PATH];
    GetBaseDir(baseDir, sizeof(baseDir));
    SetConsoleTitleA("testmu6 EX603 - All-in-One Launcher");

    printf("Starting testmu6 EX603 Server (Win32 All-in-One Launcher)...\n");
    StartAll(baseDir);

    bool running = true;
    while (running) {
        system("cls");
        printf("=========================================================\n");
        printf("  testmu6 EX603 - All-in-One Launcher (Win32 / Winlator)\n");
        printf("=========================================================\n");
        for (int i = 0; i < g_serviceCount; ++i) {
            ServiceEntry* s = &g_services[i];
            if (s->resolvedExe[0] == '\0' && s->optional) continue;
            if (s->resolvedExe[0] == '\0') {
                printf("[%-4s] %-14s MISSING (%s)\n", s->key, s->name, s->pattern);
            } else if (IsAlive(s)) {
                printf("[%-4s] %-14s ON   | PID: %-6lu | Restarts: %d\n",
                    s->key, s->name, (unsigned long)s->pi.dwProcessId, s->restarts);
            } else {
                s->restarts++;
                printf("[%-4s] %-14s OFF  -> Auto-Restarting (#%d)...\n",
                    s->key, s->name, s->restarts);
                StartServiceEntry(baseDir, s);
            }
        }
        printf("---------------------------------------------------------\n");
        printf("[R] Restart All    [Q] Stop All\n");

        for (int tick = 0; tick < 20; ++tick) {
            if (_kbhit()) {
                int ch = _getch();
                if (ch == 'q' || ch == 'Q') {
                    printf("\nStopping all services cleanly...\n");
                    StopAll();
                    running = false;
                    break;
                } else if (ch == 'r' || ch == 'R') {
                    printf("\nRestarting all services...\n");
                    StopAll();
                    Sleep(2000);
                    StartAll(baseDir);
                    break;
                }
            }
            Sleep(100);
        }
    }
    return 0;
}
