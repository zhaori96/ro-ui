#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>

// POC: Hook em AddWindow para detectar e mover janela de Skills

// ==========================================
// Logging
// ==========================================

static FILE* g_log = NULL;

static void log_msg(const char* format, ...) {
    if (!g_log) {
        g_log = fopen("ro-ui-poc.log", "a");
    }
    if (g_log) {
        va_list args;
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fflush(g_log);
    }
}

// ==========================================
// Hook System (simplificado)
// ==========================================

typedef struct {
    void* target;
    void* detour;
    void* trampoline;
    uint8_t original_bytes[16];
    size_t original_size;
    int enabled;
} Hook;

#define MAX_HOOKS 8
static Hook g_hooks[MAX_HOOKS];
static int g_hook_count = 0;

static size_t get_instruction_length(uint8_t* code) {
    if (code[0] == 0xE9) return 5;
    if (code[0] >= 0x50 && code[0] <= 0x5F) return 1;
    return 1;
}

int create_hook(void* target, void* detour, void** original) {
    if (g_hook_count >= MAX_HOOKS) return 0;

    Hook* hook = &g_hooks[g_hook_count];
    hook->target = target;
    hook->detour = detour;
    hook->enabled = 0;

    size_t total_size = 0;
    uint8_t* code = (uint8_t*)target;
    while (total_size < 5) {
        total_size += get_instruction_length(code + total_size);
    }
    hook->original_size = total_size;
    memcpy(hook->original_bytes, target, total_size);

    hook->trampoline = VirtualAlloc(NULL, total_size + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!hook->trampoline) {
        log_msg("[hook] ERROR: VirtualAlloc failed\n");
        return 0;
    }

    memcpy(hook->trampoline, hook->original_bytes, total_size);
    uint8_t* jmp_back = (uint8_t*)hook->trampoline + total_size;
    jmp_back[0] = 0xE9;
    *(int32_t*)(jmp_back + 1) = (int32_t)((uint8_t*)target + total_size - (jmp_back + 5));

    if (original) {
        *original = hook->trampoline;
    }

    log_msg("[hook] Created hook: target=0x%p, detour=0x%p, trampoline=0x%p\n", target, detour, hook->trampoline);

    g_hook_count++;
    return 1;
}

int enable_hook(void* target) {
    for (int i = 0; i < g_hook_count; i++) {
        if (g_hooks[i].target == target) {
            Hook* hook = &g_hooks[i];

            DWORD old_protect;
            if (!VirtualProtect(target, hook->original_size, PAGE_EXECUTE_READWRITE, &old_protect)) {
                log_msg("[hook] ERROR: VirtualProtect failed\n");
                return 0;
            }

            uint8_t* code = (uint8_t*)target;
            code[0] = 0xE9;
            *(int32_t*)(code + 1) = (int32_t)((uint8_t*)hook->detour - (code + 5));

            for (size_t j = 5; j < hook->original_size; j++) {
                code[j] = 0x90;
            }

            VirtualProtect(target, hook->original_size, old_protect, &old_protect);

            hook->enabled = 1;
            log_msg("[hook] Enabled hook at 0x%p\n", target);
            return 1;
        }
    }
    return 0;
}

// ==========================================
// Ragexe Offsets
// ==========================================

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

// ==========================================
// POC: Hook AddWindow
// ==========================================

// Hook apenas para logar parâmetros SEM acessar memória (evitar crash)
typedef int (__fastcall *AddWindow_t)(void* mgr, void* edx, void* param1, void* param2);
static AddWindow_t original_add_window = NULL;
static int g_hook_triggered = 0;

int __fastcall hooked_add_window(void* mgr, void* edx, void* param1, void* param2) {
    g_hook_triggered++;

    log_msg("[poc] AddWindow called! (count: %d)\n", g_hook_triggered);
    log_msg("[poc]   ECX (mgr) = 0x%p\n", mgr);
    log_msg("[poc]   EDX      = 0x%p\n", edx);
    log_msg("[poc]   param1   = 0x%p\n", param1);
    log_msg("[poc]   param2   = 0x%p\n", param2);

    // Verificar qual parâmetro é o ponteiro UIWindow
    // Critério: ponteiro válido (> 0x00400000)
    uintptr_t addr1 = (uintptr_t)param1;
    uintptr_t addr2 = (uintptr_t)param2;

    if (addr1 > 0x00400000 && addr1 < 0x7FFFFFFF) {
        log_msg("[poc]   param1 might be UIWindow pointer\n");
    }
    if (addr2 > 0x00400000 && addr2 < 0x7FFFFFFF) {
        log_msg("[poc]   param2 might be UIWindow pointer\n");
    }

    log_msg("\n");

    // Chamar original SEM tentar acessar ponteiros ainda
    return original_add_window(mgr, edx, param1, param2);
}

// ==========================================
// Initialization
// ==========================================

__declspec(dllexport) void Init(void) {
    // Vazio
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_log = fopen("ro-ui-poc.log", "w");
        if (!g_log) return TRUE;

        log_msg("=========================================\n");
        log_msg("  ro-ui POC - Native Window Manipulation\n");
        log_msg("=========================================\n\n");

        // Get Ragexe base
        HMODULE hRagexe = GetModuleHandleA(NULL);
        if (!hRagexe) {
            log_msg("[poc] ERROR: GetModuleHandleA failed\n");
            fclose(g_log);
            return TRUE;
        }

        g_ragexe_base = (void*)hRagexe;
        log_msg("[poc] Ragexe base: 0x%p\n", g_ragexe_base);

        // Calculate AddWindow address
        void* addwindow_addr = (uint8_t*)g_ragexe_base + FUNC_ADDWINDOW - 0x00400000;
        log_msg("[poc] AddWindow at: 0x%p\n", addwindow_addr);

        // Install hook
        log_msg("[poc] Installing AddWindow hook...\n");

        if (create_hook(addwindow_addr, (void*)hooked_add_window, (void**)&original_add_window)) {
            if (enable_hook(addwindow_addr)) {
                log_msg("[poc] ✓ Hook installed successfully!\n");
                log_msg("[poc] Now open Skills window (Ctrl+S) to test\n");
            } else {
                log_msg("[poc] ✗ Failed to enable hook\n");
            }
        } else {
            log_msg("[poc] ✗ Failed to create hook\n");
        }

        log_msg("\n");
        fclose(g_log);
        g_log = NULL;
    }

    return TRUE;
}
