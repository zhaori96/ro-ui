// DLL Proxy para carregar ro-ui.dll
//
// Este proxy substitui cps.dll (DLL pequena não-crítica)
// Ao ser carregado, ele:
// 1. Carrega a cps.dll original (renomeada para cps_original.dll)
// 2. Carrega ro-ui.dll
// 3. Encaminha todas as chamadas para cps_original.dll

#include <windows.h>
#include <stdio.h>

static HMODULE g_original_dll = NULL;
static HMODULE g_roui_dll = NULL;

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        // Criar arquivo de log para debug
        FILE* log = fopen("cps-proxy.log", "w");
        if (log) {
            fprintf(log, "[proxy] cps.dll proxy loaded\n");
            fflush(log);

            // Carregar DLL original
            g_original_dll = LoadLibraryA("cps_original.dll");
            if (g_original_dll) {
                fprintf(log, "[proxy] cps_original.dll loaded at 0x%p\n", g_original_dll);
            } else {
                fprintf(log, "[proxy] ERROR: Failed to load cps_original.dll (error: %lu)\n", GetLastError());
            }

            // Carregar ro-ui.dll
            g_roui_dll = LoadLibraryA("ro-ui.dll");
            if (g_roui_dll) {
                fprintf(log, "[proxy] ro-ui.dll loaded at 0x%p\n", g_roui_dll);

                // Chamar Init() se existir
                typedef void (*InitFunc)(void);
                InitFunc init = (InitFunc)GetProcAddress(g_roui_dll, "Init");
                if (init) {
                    fprintf(log, "[proxy] Calling ro-ui.dll::Init()...\n");
                    init();
                    fprintf(log, "[proxy] Init() completed\n");
                } else {
                    fprintf(log, "[proxy] WARNING: Init() not found in ro-ui.dll\n");
                }
            } else {
                fprintf(log, "[proxy] ERROR: Failed to load ro-ui.dll (error: %lu)\n", GetLastError());
            }

            fclose(log);
        }
    }
    else if (fdwReason == DLL_PROCESS_DETACH) {
        if (g_roui_dll) {
            FreeLibrary(g_roui_dll);
        }
        if (g_original_dll) {
            FreeLibrary(g_original_dll);
        }
    }

    return TRUE;
}
