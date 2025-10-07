#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdint.h>

// Teste gradual de funcionalidades

static FILE* g_log = NULL;

static void log_msg(const char* format, ...) {
    if (!g_log) {
        g_log = fopen("ro-ui-test.log", "a");
    }
    if (g_log) {
        va_list args;
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fflush(g_log);
    }
}

// Offsets do Estágio 1
#define UIWINDOW_OFFSET_X           0x30
#define UIWINDOW_OFFSET_Y           0x34
#define UIWINDOW_OFFSET_WIDTH       0x38
#define UIWINDOW_OFFSET_HEIGHT      0x3C
#define UIWINDOW_OFFSET_VISIBLE     0x40
#define UIWINDOW_OFFSET_WINDOW_ID   0x70

#define UIWINDOWMGR_SINGLETON       0x00AE87C8
#define FUNC_ADDWINDOW              0x0062B6C0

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

static void* g_ragexe_base = NULL;

// Get module base and size
int get_module_info(const char* module_name, void** base, size_t* size) {
    HMODULE hModule = GetModuleHandleA(module_name);
    if (!hModule) {
        log_msg("[test] ERROR: GetModuleHandleA(%s) returned NULL\n", module_name ? module_name : "NULL");
        return 0;
    }

    MODULEINFO mod_info;
    if (!GetModuleInformation(GetCurrentProcess(), hModule, &mod_info, sizeof(mod_info))) {
        log_msg("[test] ERROR: GetModuleInformation failed (error: %lu)\n", GetLastError());
        return 0;
    }

    *base = mod_info.lpBaseOfDll;
    *size = mod_info.SizeOfImage;

    log_msg("[test] Module '%s': base=0x%p, size=0x%x\n", module_name ? module_name : "Ragexe.exe", *base, *size);
    return 1;
}

__declspec(dllexport) void Init(void) {
    // Função vazia para Nemo
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_log = fopen("ro-ui-test.log", "w");
        if (!g_log) {
            return TRUE; // Falhar silenciosamente
        }

        log_msg("=====================================\n");
        log_msg("  ro-ui TEST - Carregamento Gradual\n");
        log_msg("=====================================\n\n");
        log_msg("[test] DLL loaded at 0x%p\n", hinstDLL);

        // TESTE 1: GetModuleHandleA(NULL)
        log_msg("\n[TEST 1] GetModuleHandleA(NULL)...\n");
        void* base = NULL;
        size_t size = 0;

        if (get_module_info(NULL, &base, &size)) {
            g_ragexe_base = base;
            log_msg("[test] ✓ Ragexe base: 0x%p\n", base);

            // Calcular endereços absolutos
            void* singleton_addr = (uint8_t*)base + UIWINDOWMGR_SINGLETON - 0x00400000;
            void* addwindow_addr = (uint8_t*)base + FUNC_ADDWINDOW - 0x00400000;

            log_msg("[test] ✓ UIWindowMgr singleton: 0x%p\n", singleton_addr);
            log_msg("[test] ✓ AddWindow function: 0x%p\n", addwindow_addr);

            // Tentar ler o ponteiro do singleton (sem __try por enquanto)
            void** singleton_ptr = (void**)singleton_addr;
            void* mgr = *singleton_ptr;
            log_msg("[test] ✓ UIWindowMgr instance: 0x%p\n", mgr);
        } else {
            log_msg("[test] ✗ FAILED to get module info\n");
        }

        // TESTE 2: VirtualAlloc (usado pelo hook system)
        log_msg("\n[TEST 2] VirtualAlloc test...\n");
        void* test_mem = VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (test_mem) {
            log_msg("[test] ✓ VirtualAlloc success: 0x%p\n", test_mem);
            VirtualFree(test_mem, 0, MEM_RELEASE);
        } else {
            log_msg("[test] ✗ VirtualAlloc FAILED (error: %lu)\n", GetLastError());
        }

        // TESTE 3: VirtualProtect (usado pelo hook system)
        log_msg("\n[TEST 3] VirtualProtect test...\n");
        char test_buffer[16] = {0};
        DWORD old_protect;
        if (VirtualProtect(test_buffer, sizeof(test_buffer), PAGE_EXECUTE_READWRITE, &old_protect)) {
            log_msg("[test] ✓ VirtualProtect success\n");
            VirtualProtect(test_buffer, sizeof(test_buffer), old_protect, &old_protect);
        } else {
            log_msg("[test] ✗ VirtualProtect FAILED (error: %lu)\n", GetLastError());
        }

        log_msg("\n=====================================\n");
        log_msg("  Testes Concluídos\n");
        log_msg("=====================================\n");

        if (g_log) {
            fclose(g_log);
            g_log = NULL;
        }
    }

    return TRUE;
}
