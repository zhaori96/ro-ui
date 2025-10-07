#include <windows.h>
#include <stdio.h>

// Versão SAFE - Remove o hook, apenas loga que DLL está ativa

static FILE* g_log = NULL;

static void log_msg(const char* format, ...) {
    if (!g_log) {
        g_log = fopen("ro-ui-safe.log", "a");
    }
    if (g_log) {
        va_list args;
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fflush(g_log);
    }
}

__declspec(dllexport) void Init(void) {
    // Vazio
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_log = fopen("ro-ui-safe.log", "w");
        if (!g_log) return TRUE;

        log_msg("=========================================\n");
        log_msg("  ro-ui SAFE - DLL Ativa (SEM HOOKS)\n");
        log_msg("=========================================\n\n");
        log_msg("[safe] DLL carregada com sucesso\n");
        log_msg("[safe] hinstDLL: 0x%p\n", hinstDLL);
        log_msg("\n");
        log_msg("Próximos passos:\n");
        log_msg("1. Analisar assembly de AddWindow no disassembler\n");
        log_msg("2. Descobrir calling convention real\n");
        log_msg("3. Ou usar abordagem diferente (buscar janelas por scanning)\n");
        log_msg("\n");
        log_msg("O jogo deve funcionar normalmente agora.\n");

        fclose(g_log);
        g_log = NULL;
    }

    return TRUE;
}
