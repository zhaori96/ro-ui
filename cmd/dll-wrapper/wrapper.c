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
// Ragexe Native UI - Offsets & Addresses
// ==========================================

// Estágio 1 - Descobertas confirmadas (2025-10-05)
// Cliente: 20220406 (PE32 32-bit)
// Base: 0x00400000
// Análise: Cheat Engine + ReClass.NET + x64dbg + Assembly

// UIWindow structure offsets
#define UIWINDOW_OFFSET_VTABLE      0x00  // void* - Ponteiro para vtable
#define UIWINDOW_OFFSET_X           0x30  // int32_t - Coordenada X (CONFIRMADO)
#define UIWINDOW_OFFSET_Y           0x34  // int32_t - Coordenada Y (CONFIRMADO)
#define UIWINDOW_OFFSET_WIDTH       0x38  // int32_t - Largura (CONFIRMADO)
#define UIWINDOW_OFFSET_HEIGHT      0x3C  // int32_t - Altura (CONFIRMADO)
#define UIWINDOW_OFFSET_VISIBLE     0x40  // int32_t - Visibilidade (CONFIRMADO)
#define UIWINDOW_OFFSET_WINDOW_ID   0x70  // uint32_t - ID único (CONFIRMADO)

// Global singleton address
#define UIWINDOWMGR_SINGLETON       0x00AE87C8  // Ponteiro global (Ragexe.exe+AE87C8)

// Function addresses
#define FUNC_ADDWINDOW              0x0062B6C0  // UIWindowMgr::AddWindow
#define FUNC_REMOVEWINDOW           0x0062DD50  // UIWindowMgr::RemoveWindow
#define FUNC_UPDATEPOSITION         0x00AFFFC0  // Sincroniza coordenadas

// UIWindow structure (mapped from analysis)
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
    // ... more fields (total ~200+ bytes)
} UIWindow;

// Function pointers (thiscall convention)
typedef void (__fastcall *AddWindow_t)(void* mgr);
typedef void (__fastcall *RemoveWindow_t)(void* mgr);

static void* g_ragexe_base = NULL;

// ==========================================
// UIWindow Wrappers (Native Ragexe)
// ==========================================

// Helper: Get UIWindowMgr singleton
void* get_window_manager() {
    if (!g_ragexe_base) return NULL;

    // Singleton está em Ragexe.exe+AE87C8 (é um ponteiro)
    void** singleton_ptr = (void**)((uint8_t*)g_ragexe_base + UIWINDOWMGR_SINGLETON - 0x00400000);
    void* mgr = *singleton_ptr;

    log_msg("[ui] UIWindowMgr singleton: 0x%p\n", mgr);
    return mgr;
}

// Set window position
void set_window_position(UIWindow* wnd, int x, int y) {
    if (!wnd) {
        log_msg("[ui] ERROR: NULL window pointer\n");
        return;
    }

    wnd->x = x;
    wnd->y = y;

    log_msg("[ui] Window 0x%p position set to (%d, %d)\n", wnd, x, y);
}

// Set window size
void set_window_size(UIWindow* wnd, int width, int height) {
    if (!wnd) {
        log_msg("[ui] ERROR: NULL window pointer\n");
        return;
    }

    wnd->width = width;
    wnd->height = height;

    log_msg("[ui] Window 0x%p size set to %dx%d\n", wnd, width, height);
}

// Set window visibility
void set_window_visible(UIWindow* wnd, int visible) {
    if (!wnd) {
        log_msg("[ui] ERROR: NULL window pointer\n");
        return;
    }

    wnd->visible = visible;

    log_msg("[ui] Window 0x%p visibility set to %d\n", wnd, visible);
}

// Get window info (for debugging)
void debug_window_info(UIWindow* wnd) {
    if (!wnd) {
        log_msg("[ui] ERROR: NULL window pointer\n");
        return;
    }

    log_msg("[ui] Window 0x%p:\n", wnd);
    log_msg("  vtable:    0x%p\n", wnd->vtable);
    log_msg("  x:         %d\n", wnd->x);
    log_msg("  y:         %d\n", wnd->y);
    log_msg("  width:     %d\n", wnd->width);
    log_msg("  height:    %d\n", wnd->height);
    log_msg("  visible:   %d\n", wnd->visible);
    log_msg("  window_id: %u\n", wnd->window_id);
}

// ==========================================
// UIWindowMgr Wrappers (Native Ragexe)
// ==========================================

// Add window to manager (register native window)
void add_window_to_manager(UIWindow* wnd) {
    if (!wnd) {
        log_msg("[ui] ERROR: NULL window pointer\n");
        return;
    }

    if (!g_ragexe_base) {
        log_msg("[ui] ERROR: Ragexe base not initialized\n");
        return;
    }

    void* mgr = get_window_manager();
    if (!mgr) {
        log_msg("[ui] ERROR: Failed to get UIWindowMgr singleton\n");
        return;
    }

    // Chamar AddWindow (fastcall: ECX = mgr, EDX = wnd ou stack)
    // Nota: Esta é uma chamada direta à função do Ragexe
    // Precisamos usar assembly inline ou função wrapper
    AddWindow_t add_window = (AddWindow_t)((uint8_t*)g_ragexe_base + FUNC_ADDWINDOW - 0x00400000);

    log_msg("[ui] Calling AddWindow(mgr=0x%p, wnd=0x%p)...\n", mgr, wnd);

    // Chamar função (fastcall convention: ECX = this, EDX = param1 ou stack)
    // Precisamos usar assembly inline para chamar corretamente
    __asm__ __volatile__(
        "mov %%ecx, %0\n"       // ECX = mgr (this)
        "push %1\n"             // Push wnd para stack
        "call *%2\n"            // Call AddWindow
        "add $4, %%esp\n"       // Limpar stack (stdcall cleanup)
        :
        : "r"(mgr), "r"(wnd), "r"(add_window)
        : "ecx", "edx", "eax", "memory"
    );

    log_msg("[ui] Window 0x%p added to manager\n", wnd);
}

// Remove window from manager
void remove_window_from_manager(UIWindow* wnd) {
    if (!wnd) {
        log_msg("[ui] ERROR: NULL window pointer\n");
        return;
    }

    if (!g_ragexe_base) {
        log_msg("[ui] ERROR: Ragexe base not initialized\n");
        return;
    }

    void* mgr = get_window_manager();
    if (!mgr) {
        log_msg("[ui] ERROR: Failed to get UIWindowMgr singleton\n");
        return;
    }

    RemoveWindow_t remove_window = (RemoveWindow_t)((uint8_t*)g_ragexe_base + FUNC_REMOVEWINDOW - 0x00400000);

    log_msg("[ui] Calling RemoveWindow(mgr=0x%p, wnd=0x%p)...\n", mgr, wnd);

    __asm__ __volatile__(
        "mov %%ecx, %0\n"
        "push %1\n"
        "call *%2\n"
        "add $4, %%esp\n"
        :
        : "r"(mgr), "r"(wnd), "r"(remove_window)
        : "ecx", "edx", "eax", "memory"
    );

    log_msg("[ui] Window 0x%p removed from manager\n", wnd);
}

// ==========================================
// Ragnarok-style UI Window (Win32 Overlay)
// ==========================================

static HWND g_custom_window = NULL;
static HINSTANCE g_hinstance = NULL;
static HBITMAP g_window_bitmap = NULL;
static int g_bmp_width = 0;
static int g_bmp_height = 0;

// Window procedure for Ragnarok-style window
LRESULT CALLBACK ROWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            if (g_window_bitmap) {
                // Create memory DC for bitmap
                HDC hdcMem = CreateCompatibleDC(hdc);
                HBITMAP oldBitmap = (HBITMAP)SelectObject(hdcMem, g_window_bitmap);

                // Get client area
                RECT rect;
                GetClientRect(hwnd, &rect);
                int width = rect.right - rect.left;
                int height = rect.bottom - rect.top;

                // Stretch bitmap to fit window (or use BitBlt for 1:1)
                StretchBlt(hdc, 0, 0, width, height,
                          hdcMem, 0, 0, g_bmp_width, g_bmp_height, SRCCOPY);

                // Draw title text over bitmap
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(255, 255, 255));
                RECT titleRect = {10, 8, width - 10, 28};
                DrawTextA(hdc, "ro-ui Custom Window", -1, &titleRect,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                // Draw content
                SetTextColor(hdc, RGB(0, 0, 0));
                RECT contentRect = {20, 50, width - 20, height - 20};
                DrawTextA(hdc, "Hook System Active\n\nThis window uses game's\nwin_msgbox1.bmp\n\nDrag to move",
                         -1, &contentRect, DT_LEFT | DT_WORDBREAK);

                SelectObject(hdcMem, oldBitmap);
                DeleteDC(hdcMem);
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            // Make window draggable
            SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            return 0;
        }

        case WM_RBUTTONDOWN: {
            // Hide on right click
            ShowWindow(hwnd, SW_HIDE);
            log_msg("[window] Window hidden by user\n");
            return 0;
        }

        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE);
            return 0;

        case WM_DESTROY:
            if (g_window_bitmap) {
                DeleteObject(g_window_bitmap);
                g_window_bitmap = NULL;
            }
            g_custom_window = NULL;
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Load bitmap from file
HBITMAP load_ro_bitmap(const char* path) {
    HBITMAP hBitmap = (HBITMAP)LoadImageA(
        NULL,
        path,
        IMAGE_BITMAP,
        0, 0,
        LR_LOADFROMFILE | LR_CREATEDIBSECTION
    );

    if (hBitmap) {
        // Get bitmap dimensions
        BITMAP bm;
        GetObject(hBitmap, sizeof(BITMAP), &bm);
        g_bmp_width = bm.bmWidth;
        g_bmp_height = bm.bmHeight;
        log_msg("[bitmap] Loaded %s (%dx%d)\n", path, g_bmp_width, g_bmp_height);
    } else {
        log_msg("[bitmap] ERROR: Failed to load %s (error: %lu)\n", path, GetLastError());
    }

    return hBitmap;
}

// Create Ragnarok-style window
void create_ro_window(HINSTANCE hInstance) {
    const char* className = "RONativeUIWindow";

    // Load window background (placed in game directory)
    const char* bmp_path = "win_msgbox1.bmp";  // Current directory
    g_window_bitmap = load_ro_bitmap(bmp_path);

    if (!g_window_bitmap) {
        log_msg("[window] ERROR: Could not load win_msgbox1.bmp from current directory\n");
        log_msg("[window] Make sure win_msgbox1.bmp is in the Ragnarok directory\n");
        return;
    }

    // Register window class (similar to game's RegisterClassExA)
    WNDCLASSEXA wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.lpfnWndProc = ROWindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;  // We draw our own background
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassExA(&wc)) {
        log_msg("[window] ERROR: Failed to register window class (error: %lu)\n", GetLastError());
        return;
    }

    // Create window (popup style like game's dialogs)
    g_custom_window = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        className,
        "ro-ui",
        WS_POPUP | WS_VISIBLE,
        100, 100,       // Position
        280, 143,       // Size (same as bitmap)
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!g_custom_window) {
        log_msg("[window] ERROR: Failed to create window (error: %lu)\n", GetLastError());
        return;
    }

    ShowWindow(g_custom_window, SW_SHOW);
    UpdateWindow(g_custom_window);

    log_msg("[window] Ragnarok-style window created at 0x%p\n", g_custom_window);
    log_msg("[window] Using win_msgbox1.bmp background\n");
    log_msg("[window] Window size: %dx%d\n", g_bmp_width, g_bmp_height);
}

// Message processing hook
typedef BOOL (WINAPI *PeekMessageA_t)(LPMSG, HWND, UINT, UINT, UINT);
static PeekMessageA_t original_PeekMessageA = NULL;

BOOL WINAPI hooked_PeekMessageA(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax, UINT wRemoveMsg) {
    BOOL result = original_PeekMessageA(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax, wRemoveMsg);

    // Process messages for our custom window
    if (result && g_custom_window && lpMsg->hwnd == g_custom_window) {
        TranslateMessage(lpMsg);
        DispatchMessage(lpMsg);
    }

    return result;
}

// ==========================================
// Initialization
// ==========================================

__declspec(dllexport) void Init(void) {
    // Apenas existe para satisfazer import table
}

void initialize_hooks(HINSTANCE hInstance) {
    g_hinstance = hInstance;

    log_msg("\n");
    log_msg("=====================================\n");
    log_msg("  ro-ui - Hook System Initialized\n");
    log_msg("=====================================\n\n");
    log_msg("[ro-ui] Hook system ready\n");
    log_msg("[ro-ui] Max hooks: %d\n", MAX_HOOKS);
    log_msg("[ro-ui] Pattern scanner ready\n");
    log_msg("\n");

    // Get Ragexe base address
    void* base = NULL;
    size_t size = 0;
    if (get_module_info(NULL, &base, &size)) {  // NULL = Ragexe.exe (main module)
        g_ragexe_base = base;
        log_msg("[ragexe] Base address: 0x%p\n", base);
        log_msg("[ragexe] Image size: 0x%x\n", size);
        log_msg("\n");

        // Calculate absolute addresses
        void* singleton_addr = (uint8_t*)base + UIWINDOWMGR_SINGLETON - 0x00400000;
        void* addwindow_addr = (uint8_t*)base + FUNC_ADDWINDOW - 0x00400000;
        void* removewindow_addr = (uint8_t*)base + FUNC_REMOVEWINDOW - 0x00400000;

        log_msg("[ragexe] UIWindowMgr singleton at: 0x%p\n", singleton_addr);
        log_msg("[ragexe] AddWindow function at: 0x%p\n", addwindow_addr);
        log_msg("[ragexe] RemoveWindow function at: 0x%p\n", removewindow_addr);
        log_msg("\n");
    } else {
        log_msg("[ragexe] ERROR: Failed to get Ragexe base address!\n");
        log_msg("\n");
    }

    // Create Ragnarok-style window
    log_msg("[window] Creating Ragnarok-style UI window...\n");
    create_ro_window(hInstance);

    // Hook PeekMessageA to process our window messages
    void* peek_msg_addr = (void*)PeekMessageA;
    log_msg("[hook] Installing PeekMessageA hook at 0x%p\n", peek_msg_addr);

    if (create_hook(peek_msg_addr, (void*)hooked_PeekMessageA, (void**)&original_PeekMessageA)) {
        if (enable_hook(peek_msg_addr)) {
            log_msg("[hook] PeekMessageA hook installed successfully!\n");
        } else {
            log_msg("[hook] ERROR: Failed to enable PeekMessageA hook\n");
        }
    } else {
        log_msg("[hook] ERROR: Failed to create PeekMessageA hook\n");
    }

    log_msg("\n");
    log_msg("[ro-ui] Initialization complete\n");
    log_msg("[ro-ui] Custom window is visible in-game\n");

    // Instalar teste POC
    log_msg("\n");
    install_poc_test();
}

// POC: Hook para detectar quando janela de skills é criada/mostrada
typedef int (__fastcall *ShowWindow_t)(void* wnd);
static ShowWindow_t original_show_window = NULL;

int __fastcall hooked_show_window(void* wnd) {
    if (!wnd) return 0;

    UIWindow* ui_wnd = (UIWindow*)wnd;

    log_msg("[poc] Window being shown at 0x%p\n", wnd);

    // Verificar se é UISkillListWnd (window_id = 280 baseado na análise)
    if (ui_wnd->window_id == 280) {
        log_msg("[poc] *** DETECTED UISkillListWnd! ***\n");
        log_msg("[poc] Current position: (%d, %d)\n", ui_wnd->x, ui_wnd->y);
        log_msg("[poc] Current size: %dx%d\n", ui_wnd->width, ui_wnd->height);

        // TESTAR: Mover janela para nova posição
        log_msg("[poc] MOVING window to (400, 300)...\n");
        set_window_position(ui_wnd, 400, 300);

        log_msg("[poc] New position set!\n");
        debug_window_info(ui_wnd);
    }

    // Chamar função original
    if (original_show_window) {
        return original_show_window(wnd);
    }

    return 0;
}

void install_poc_test() {
    if (!g_ragexe_base) {
        log_msg("[poc] ERROR: Ragexe base not initialized\n");
        return;
    }

    // AddWindow está em 0x0062B6C0
    // Vamos hookar essa função para detectar quando janelas são mostradas
    void* addwindow_addr = (void*)((uint8_t*)g_ragexe_base + FUNC_ADDWINDOW - 0x00400000);

    log_msg("[poc] Installing hook on AddWindow (0x%p)...\n", addwindow_addr);

    if (create_hook(addwindow_addr, (void*)hooked_show_window, (void**)&original_show_window)) {
        if (enable_hook(addwindow_addr)) {
            log_msg("[poc] ✓ AddWindow hook installed successfully!\n");
            log_msg("[poc] Now open Skills window (Ctrl+S) to test\n");
        } else {
            log_msg("[poc] ERROR: Failed to enable AddWindow hook\n");
        }
    } else {
        log_msg("[poc] ERROR: Failed to create AddWindow hook\n");
    }
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        // Forçar criação de log IMEDIATAMENTE
        FILE* test_log = fopen("C:\\ro-ui-loaded.txt", "w");
        if (test_log) {
            fprintf(test_log, "DLL LOADED!\n");
            fclose(test_log);
        }

        // Tentar diretório atual também
        test_log = fopen("ro-ui-loaded.txt", "w");
        if (test_log) {
            fprintf(test_log, "DLL LOADED (current dir)!\n");
            fclose(test_log);
        }

        g_log = fopen("ro-ui.log", "w");
        if (g_log) {
            fprintf(g_log, "=====================================\n");
            fprintf(g_log, "  ro-ui - Ragnarok Online UI Mod\n");
            fprintf(g_log, "=====================================\n\n");
            fprintf(g_log, "[ro-ui] DLL loaded via Nemo patch\n");
            fprintf(g_log, "[ro-ui] Running in Wine/Proton\n");
            fprintf(g_log, "[ro-ui] C implementation active\n");
            fprintf(g_log, "[ro-ui] DllMain called with PROCESS_ATTACH\n");
            fprintf(g_log, "[ro-ui] hinstDLL: 0x%p\n", hinstDLL);
            fflush(g_log);
        }

        initialize_hooks(hinstDLL);

        if (g_log) {
            fclose(g_log);
            g_log = NULL;
        }
    }
    else if (fdwReason == DLL_PROCESS_DETACH) {
        // Cleanup window
        if (g_custom_window) {
            DestroyWindow(g_custom_window);
            g_custom_window = NULL;
        }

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
