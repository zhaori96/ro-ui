#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>

// ==========================================
// Hook System - MinHook-style inline hooks
// ==========================================

typedef struct {
    void* target;      // Original function address
    void* detour;      // Our hook function
    void* trampoline;  // Original bytes backup
    uint8_t original_bytes[16];
    size_t original_size;
    int enabled;
} Hook;

#define MAX_HOOKS 64
static Hook g_hooks[MAX_HOOKS];
static int g_hook_count = 0;
static FILE* g_log = NULL;

// Helper: Write to log file
static void log_msg(const char* format, ...) {
    if (!g_log) {
        g_log = fopen("ro-ui.log", "a");
    }
    if (g_log) {
        va_list args;
        va_start(args, format);
        vfprintf(g_log, format, args);
        va_end(args);
        fflush(g_log);
    }
}

// Helper: Calculate instruction length (simplified x86)
static size_t get_instruction_length(uint8_t* code) {
    // Simplified: assume 5 bytes for JMP (0xE9)
    // Real implementation would need full x86 disassembler
    if (code[0] == 0xE9) return 5;  // JMP rel32
    if (code[0] == 0xFF && code[1] == 0x25) return 6;  // JMP [mem]

    // Most common single-byte instructions
    if (code[0] >= 0x50 && code[0] <= 0x5F) return 1;  // PUSH/POP reg
    if (code[0] == 0xC3) return 1;  // RET
    if (code[0] == 0x90) return 1;  // NOP

    // Default: assume 1 byte (this is incomplete but sufficient for testing)
    return 1;
}

// Create a hook
int create_hook(void* target, void* detour, void** original) {
    if (g_hook_count >= MAX_HOOKS) {
        log_msg("[hook] ERROR: Maximum hooks reached\n");
        return 0;
    }

    Hook* hook = &g_hooks[g_hook_count];
    hook->target = target;
    hook->detour = detour;
    hook->enabled = 0;

    // Save original bytes (need at least 5 bytes for JMP)
    size_t total_size = 0;
    uint8_t* code = (uint8_t*)target;
    while (total_size < 5) {
        size_t len = get_instruction_length(code + total_size);
        total_size += len;
    }
    hook->original_size = total_size;
    memcpy(hook->original_bytes, target, total_size);

    // Allocate trampoline (original bytes + JMP back)
    hook->trampoline = VirtualAlloc(NULL, total_size + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!hook->trampoline) {
        log_msg("[hook] ERROR: Failed to allocate trampoline\n");
        return 0;
    }

    // Build trampoline: original bytes + JMP back to (target + total_size)
    memcpy(hook->trampoline, hook->original_bytes, total_size);
    uint8_t* jmp_back = (uint8_t*)hook->trampoline + total_size;
    jmp_back[0] = 0xE9;  // JMP rel32
    *(int32_t*)(jmp_back + 1) = (int32_t)((uint8_t*)target + total_size - (jmp_back + 5));

    if (original) {
        *original = hook->trampoline;
    }

    log_msg("[hook] Created hook at 0x%p -> 0x%p (trampoline: 0x%p)\n", target, detour, hook->trampoline);

    g_hook_count++;
    return 1;
}

// Enable a hook
int enable_hook(void* target) {
    for (int i = 0; i < g_hook_count; i++) {
        if (g_hooks[i].target == target) {
            Hook* hook = &g_hooks[i];

            // Make target writable
            DWORD old_protect;
            if (!VirtualProtect(target, hook->original_size, PAGE_EXECUTE_READWRITE, &old_protect)) {
                log_msg("[hook] ERROR: Failed to make target writable\n");
                return 0;
            }

            // Write JMP to detour
            uint8_t* code = (uint8_t*)target;
            code[0] = 0xE9;  // JMP rel32
            *(int32_t*)(code + 1) = (int32_t)((uint8_t*)hook->detour - (code + 5));

            // Fill remaining bytes with NOP
            for (size_t j = 5; j < hook->original_size; j++) {
                code[j] = 0x90;  // NOP
            }

            // Restore protection
            VirtualProtect(target, hook->original_size, old_protect, &old_protect);

            hook->enabled = 1;
            log_msg("[hook] Enabled hook at 0x%p\n", target);
            return 1;
        }
    }
    return 0;
}

// Disable a hook
int disable_hook(void* target) {
    for (int i = 0; i < g_hook_count; i++) {
        if (g_hooks[i].target == target) {
            Hook* hook = &g_hooks[i];

            DWORD old_protect;
            if (!VirtualProtect(target, hook->original_size, PAGE_EXECUTE_READWRITE, &old_protect)) {
                return 0;
            }

            memcpy(target, hook->original_bytes, hook->original_size);
            VirtualProtect(target, hook->original_size, old_protect, &old_protect);

            hook->enabled = 0;
            log_msg("[hook] Disabled hook at 0x%p\n", target);
            return 1;
        }
    }
    return 0;
}

// ==========================================
// Pattern Scanning
// ==========================================

void* find_pattern(void* base, size_t size, const char* pattern, const char* mask) {
    size_t pattern_len = strlen(mask);

    for (size_t i = 0; i < size - pattern_len; i++) {
        uint8_t* addr = (uint8_t*)base + i;
        int found = 1;

        for (size_t j = 0; j < pattern_len; j++) {
            if (mask[j] == 'x' && addr[j] != (uint8_t)pattern[j]) {
                found = 0;
                break;
            }
        }

        if (found) {
            log_msg("[scan] Found pattern at 0x%p\n", addr);
            return addr;
        }
    }

    return NULL;
}

// Get module base and size
int get_module_info(const char* module_name, void** base, size_t* size) {
    HMODULE hModule = GetModuleHandleA(module_name);
    if (!hModule) {
        log_msg("[scan] ERROR: Module '%s' not found\n", module_name);
        return 0;
    }

    MODULEINFO mod_info;
    if (!GetModuleInformation(GetCurrentProcess(), hModule, &mod_info, sizeof(mod_info))) {
        log_msg("[scan] ERROR: Failed to get module info for '%s'\n", module_name);
        return 0;
    }

    *base = mod_info.lpBaseOfDll;
    *size = mod_info.SizeOfImage;

    log_msg("[scan] Module '%s': base=0x%p, size=0x%x\n", module_name, *base, *size);
    return 1;
}

// ==========================================
// Test Hook - GetTickCount
// ==========================================

typedef DWORD (WINAPI *GetTickCount_t)(void);
static GetTickCount_t original_GetTickCount = NULL;
static int hook_call_count = 0;

DWORD WINAPI hooked_GetTickCount(void) {
    hook_call_count++;

    // Log every 1000 calls to avoid spam
    if (hook_call_count % 1000 == 0) {
        log_msg("[hook] GetTickCount called %d times\n", hook_call_count);
    }

    // Call original function
    return original_GetTickCount();
}

// ==========================================
// Initialization
// ==========================================

__declspec(dllexport) void Init(void) {
    // Apenas existe para satisfazer import table
}

void initialize_hooks() {
    log_msg("\n");
    log_msg("=====================================\n");
    log_msg("  ro-ui - Hook System Initialized\n");
    log_msg("=====================================\n\n");
    log_msg("[ro-ui] Hook system ready\n");
    log_msg("[ro-ui] Max hooks: %d\n", MAX_HOOKS);
    log_msg("[ro-ui] Pattern scanner ready\n");
    log_msg("\n");

    // Test hook: GetTickCount
    void* get_tick_count_addr = (void*)GetTickCount;
    log_msg("[test] Installing test hook on GetTickCount at 0x%p\n", get_tick_count_addr);

    if (create_hook(get_tick_count_addr, (void*)hooked_GetTickCount, (void**)&original_GetTickCount)) {
        if (enable_hook(get_tick_count_addr)) {
            log_msg("[test] GetTickCount hook installed successfully!\n");
            log_msg("[test] Hook will log every 1000 calls\n");
        } else {
            log_msg("[test] ERROR: Failed to enable GetTickCount hook\n");
        }
    } else {
        log_msg("[test] ERROR: Failed to create GetTickCount hook\n");
    }

    log_msg("\n");
    log_msg("[ro-ui] Hook installation complete\n");
    log_msg("[ro-ui] Monitoring game activity...\n");
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_log = fopen("ro-ui.log", "w");
        if (g_log) {
            fprintf(g_log, "=====================================\n");
            fprintf(g_log, "  ro-ui - Ragnarok Online UI Mod\n");
            fprintf(g_log, "=====================================\n\n");
            fprintf(g_log, "[ro-ui] DLL loaded via Nemo patch\n");
            fprintf(g_log, "[ro-ui] Running in Wine/Proton\n");
            fprintf(g_log, "[ro-ui] C implementation active\n");
            fflush(g_log);
        }

        initialize_hooks();

        if (g_log) {
            fclose(g_log);
            g_log = NULL;
        }
    }
    else if (fdwReason == DLL_PROCESS_DETACH) {
        // Cleanup hooks
        for (int i = 0; i < g_hook_count; i++) {
            if (g_hooks[i].enabled) {
                disable_hook(g_hooks[i].target);
            }
            if (g_hooks[i].trampoline) {
                VirtualFree(g_hooks[i].trampoline, 0, MEM_RELEASE);
            }
        }

        if (g_log) {
            log_msg("[ro-ui] Cleanup complete\n");
            fclose(g_log);
            g_log = NULL;
        }
    }
    return TRUE;
}
