#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

// POC: Memory Scanner para encontrar e modificar UIWindow

static FILE* g_log = NULL;

static void log_msg(const char* format, ...) {
    if (!g_log) {
        g_log = fopen("ro-ui-scanner.log", "a");
    }
    if (g_log) {
        va_list args;
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fflush(g_log);
    }
}

// UIWindow structure
typedef struct UIWindow {
    void* vtable;                   // 0x00
    uint8_t unknown_0x04[44];       // 0x04-0x2F
    int32_t x;                      // 0x30
    int32_t y;                      // 0x34
    int32_t width;                  // 0x38
    int32_t height;                 // 0x3C
    int32_t visible;                // 0x40
    uint8_t unknown_0x44[44];       // 0x44-0x6F
    uint32_t window_id;             // 0x70
} UIWindow;

// Scan memory for UISkillListWnd (window_id = 280) usando VirtualQuery
UIWindow* scan_for_skill_window() {
    uint8_t* start = (uint8_t*)0x01000000;
    uint8_t* end   = (uint8_t*)0x0FFFFFFF;

    log_msg("[scan] Scanning memory from 0x%p to 0x%p...\n", start, end);

    int candidates = 0;
    int regions_scanned = 0;
    MEMORY_BASIC_INFORMATION mbi;

    for (uint8_t* addr = start; addr < end; ) {
        // Usar VirtualQuery para verificar região válida
        if (VirtualQuery(addr, &mbi, sizeof(mbi)) == 0) {
            addr += 0x1000;
            continue;
        }

        // Apenas regiões committed e legíveis
        if (mbi.State != MEM_COMMIT ||
            (mbi.Protect != PAGE_READWRITE &&
             mbi.Protect != PAGE_READONLY &&
             mbi.Protect != PAGE_EXECUTE_READWRITE)) {
            addr += mbi.RegionSize;
            continue;
        }

        regions_scanned++;

        // Escanear dentro desta região válida
        uint8_t* region_end = (uint8_t*)mbi.BaseAddress + mbi.RegionSize;
        if (region_end > end) region_end = end;

        for (uint8_t* ptr = addr; ptr < region_end - sizeof(UIWindow); ptr += 4) {
            UIWindow* wnd = (UIWindow*)ptr;

            // Validação:
            uintptr_t vtable_addr = (uintptr_t)wnd->vtable;
            if (vtable_addr < 0x00400000 || vtable_addr > 0x01400000) {
                continue;
            }

            if (wnd->window_id != 280) {
                continue;
            }

            if (wnd->x < 0 || wnd->x > 1920 || wnd->y < 0 || wnd->y > 1080) {
                continue;
            }

            if (wnd->width <= 0 || wnd->width > 800 || wnd->height <= 0 || wnd->height > 600) {
                continue;
            }

            candidates++;
            log_msg("[scan] CANDIDATE #%d at 0x%p:\n", candidates, ptr);
            log_msg("       vtable=%p, window_id=%u\n", wnd->vtable, wnd->window_id);
            log_msg("       x=%d, y=%d, size=%dx%d, visible=%d\n",
                    wnd->x, wnd->y, wnd->width, wnd->height, wnd->visible);

            return wnd;
        }

        addr = region_end;
    }

    log_msg("[scan] Scan complete. Regions=%d, Candidates=%d\n", regions_scanned, candidates);
    return NULL;
}

// Thread que faz scan periódico
DWORD WINAPI scanner_thread(LPVOID param) {
    Sleep(5000);  // Aguardar 5s para jogo carregar

    log_msg("\n[scanner] Starting periodic scan...\n");
    log_msg("[scanner] Press Ctrl+S to open Skills window\n\n");

    int scan_count = 0;

    while (1) {
        Sleep(2000);  // Scan a cada 2 segundos

        scan_count++;
        log_msg("[scanner] Scan #%d...\n", scan_count);

        UIWindow* wnd = scan_for_skill_window();

        if (wnd && wnd->visible == 1) {
            log_msg("[scanner] *** FOUND VISIBLE UISkillListWnd! ***\n");
            log_msg("[scanner] Address: 0x%p\n", wnd);
            log_msg("[scanner] BEFORE: x=%d, y=%d\n", wnd->x, wnd->y);

            // MODIFICAR POSIÇÃO
            wnd->x = 400;
            wnd->y = 300;

            log_msg("[scanner] AFTER: x=%d, y=%d\n", wnd->x, wnd->y);
            log_msg("[scanner] ✓ Window position modified!\n\n");

            // Parar scanning após modificar
            log_msg("[scanner] POC complete. Stopping scanner.\n");
            break;
        }
    }

    return 0;
}

__declspec(dllexport) void Init(void) {
    // Vazio
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_log = fopen("ro-ui-scanner.log", "w");
        if (!g_log) return TRUE;

        log_msg("===========================================\n");
        log_msg("  ro-ui POC - Memory Scanning Approach\n");
        log_msg("===========================================\n\n");
        log_msg("[scanner] DLL loaded\n");
        log_msg("[scanner] Starting background scanner thread...\n\n");

        // Criar thread de scanning em background
        HANDLE hThread = CreateThread(NULL, 0, scanner_thread, NULL, 0, NULL);
        if (hThread) {
            log_msg("[scanner] ✓ Scanner thread started\n");
            CloseHandle(hThread);
        } else {
            log_msg("[scanner] ✗ Failed to create scanner thread\n");
        }

        fclose(g_log);
        g_log = NULL;
    }

    return TRUE;
}
