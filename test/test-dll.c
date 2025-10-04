#include <windows.h>
#include <stdio.h>

__declspec(dllexport) void Init(void) {
    FILE *f = fopen("C:\\Ragnarok\\test-init.log", "w");
    if (!f) f = fopen("test-init.log", "w");
    if (f) {
        fprintf(f, "Init() called!\n");
        fclose(f);
    }
    MessageBoxA(NULL, "Test DLL Init() called!", "Test", MB_OK);
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        FILE *f = fopen("C:\\Ragnarok\\test-dllmain.log", "w");
        if (!f) f = fopen("test-dllmain.log", "w");
        if (f) {
            fprintf(f, "DllMain() called!\n");
            fclose(f);
        }
    }
    return TRUE;
}
