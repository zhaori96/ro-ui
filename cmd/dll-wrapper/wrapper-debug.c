#include <windows.h>
#include <stdio.h>
#include <stdint.h>

// Debug: Scan memory e logar TUDO que parecer UIWindow

static FILE* g_log = NULL;

static void log_msg(const char* format, ...) {
    if (!g_log) {
        g_log = fopen("ro-ui-debug.log", "a");
    }
    if (g_log) {
        va_list args;
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fflush(g_log);
    }
}

typedef struct UIWindow {
    void* vtable;
    uint8_t unknown_0x04[44];
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    int32_t visible;
    uint8_t unknown_0x44[44];
    uint32_t window_id;
} UIWindow;

// Scan com critérios MUITO relaxados para debug
void debug_scan() {
    uint8_t* start = (uint8_t*)0x00E00000;  // Região típica de heap
    uint8_t* end   = (uint8_t*)0x10000000;

    log_msg("[debug] Starting debug scan from 0x%p to 0x%p...\n", start, end);
    log_msg("[debug] Looking for ANY structure that MIGHT be UIWindow\n\n");

    int total_checked = 0;
    int candidates = 0;
    MEMORY_BASIC_INFORMATION mbi;

    for (uint8_t* addr = start; addr < end; ) {
        if (VirtualQuery(addr, &mbi, sizeof(mbi)) == 0) {
            addr += 0x1000;
            continue;
        }

        if (mbi.State != MEM_COMMIT || mbi.Protect == PAGE_NOACCESS) {
            addr += mbi.RegionSize;
            continue;
        }

        uint8_t* region_end = (uint8_t*)mbi.BaseAddress + mbi.RegionSize;
        if (region_end > end) region_end = end;

        for (uint8_t* ptr = addr; ptr < region_end - sizeof(UIWindow); ptr += 4) {
            total_checked++;

            UIWindow* wnd = (UIWindow*)ptr;

            // Critério MÍNIMO: vtable parece válido
            uintptr_t vtable_addr = (uintptr_t)wnd->vtable;
            if (vtable_addr < 0x00400000 || vtable_addr > 0x01400000) {
                continue;
            }

            // Coordenadas parecem razoáveis (pode estar fora da tela também)
            if (wnd->x < -500 || wnd->x > 2000 || wnd->y < -500 || wnd->y > 2000) {
                continue;
            }

            // Width/height positivos
            if (wnd->width < 0 || wnd->width > 2000 || wnd->height < 0 || wnd->height > 2000) {
                continue;
            }

            // Se chegou aqui, é um candidato!
            candidates++;

            log_msg("[candidate #%d] at 0x%p:\n", candidates, ptr);
            log_msg("  vtable:    0x%p\n", wnd->vtable);
            log_msg("  x:         %d\n", wnd->x);
            log_msg("  y:         %d\n", wnd->y);
            log_msg("  width:     %d\n", wnd->width);
            log_msg("  height:    %d\n", wnd->height);
            log_msg("  visible:   %d\n", wnd->visible);
            log_msg("  window_id: %u (0x%X)\n\n", wnd->window_id, wnd->window_id);

            // Logar apenas primeiros 50 candidatos
            if (candidates >= 50) {
                log_msg("[debug] Reached 50 candidates, stopping scan.\n");
                log_msg("[debug] Total addresses checked: %d\n", total_checked);
                return;
            }
        }

        addr = region_end;
    }

    log_msg("[debug] Scan complete.\n");
    log_msg("[debug] Total addresses checked: %d\n", total_checked);
    log_msg("[debug] Candidates found: %d\n\n", candidates);

    if (candidates == 0) {
        log_msg("[debug] NO CANDIDATES FOUND!\n");
        log_msg("[debug] This means either:\n");
        log_msg("[debug]   1. Structure offsets are wrong\n");
        log_msg("[debug]   2. UIWindow is not in this memory region\n");
        log_msg("[debug]   3. vtable range (0x00400000-0x01400000) is wrong\n\n");
    }
}

DWORD WINAPI debug_thread(LPVOID param) {
    Sleep(10000);  // Aguardar 10s

    log_msg("\n");
    log_msg("=========================================\n");
    log_msg("  STARTING DEBUG SCAN\n");
    log_msg("=========================================\n\n");

    debug_scan();

    log_msg("=========================================\n");
    log_msg("  DEBUG SCAN COMPLETE\n");
    log_msg("=========================================\n\n");
    log_msg("Now open Skills window (Ctrl+S) and check if any candidate has window_id=280\n");

    return 0;
}

__declspec(dllexport) void Init(void) {}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_log = fopen("ro-ui-debug.log", "w");
        if (!g_log) return TRUE;

        log_msg("===========================================\n");
        log_msg("  ro-ui DEBUG - Memory Structure Analysis\n");
        log_msg("===========================================\n\n");
        log_msg("[debug] DLL loaded\n");
        log_msg("[debug] Starting debug scan in 10 seconds...\n");
        log_msg("[debug] Please wait in-game and keep Skills window CLOSED\n\n");

        HANDLE hThread = CreateThread(NULL, 0, debug_thread, NULL, 0, NULL);
        if (hThread) {
            CloseHandle(hThread);
        }

        fclose(g_log);
        g_log = NULL;
    }

    return TRUE;
}
