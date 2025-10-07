#include <windows.h>
#include <stdio.h>

// Versão MINIMALISTA para testar se DLL carrega

__declspec(dllexport) void Init(void) {
    // Função vazia, apenas para Nemo patch
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        // Criar log IMEDIATAMENTE
        FILE* log = fopen("ro-ui-minimal.log", "w");
        if (log) {
            fprintf(log, "=================================\n");
            fprintf(log, "  ro-ui MINIMAL - DLL LOADED!\n");
            fprintf(log, "=================================\n\n");
            fprintf(log, "[minimal] DLL carregou com sucesso!\n");
            fprintf(log, "[minimal] hinstDLL: 0x%p\n", hinstDLL);
            fprintf(log, "[minimal] Ragexe pode carregar DLLs via Nemo patch\n");
            fprintf(log, "\n");
            fprintf(log, "Próximo passo: adicionar funcionalidades gradualmente\n");
            fflush(log);
            fclose(log);
        }

        // Tentar criar em C:\ também (para debug)
        log = fopen("C:\\ro-ui-minimal.log", "w");
        if (log) {
            fprintf(log, "DLL LOADED VIA NEMO PATCH!\n");
            fclose(log);
        }
    }

    return TRUE;
}
