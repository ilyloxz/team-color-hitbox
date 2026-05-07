#include <windows.h>
#include "jvm.h"
#include "minecraft.h"
#include "renderer.h"
#include "hooks.h"

static HMODULE g_module = nullptr;
static bool g_running = false;

static DWORD WINAPI main_thread(LPVOID param) {
    // Wait for the game to fully load
    Sleep(3000);

    // Attach to the JVM
    if (!jvm::attach()) {
        MessageBoxA(nullptr, "Failed to attach to JVM.\nMake sure Lunar Client is running.",
                    "TeamColorHitbox", MB_OK | MB_ICONERROR);
        FreeLibraryAndExitThread(g_module, 1);
        return 1;
    }

    JNIEnv* env = jvm::get_env();
    if (!env) {
        MessageBoxA(nullptr, "Failed to get JNI environment.",
                    "TeamColorHitbox", MB_OK | MB_ICONERROR);
        jvm::detach();
        FreeLibraryAndExitThread(g_module, 1);
        return 1;
    }

    // Wait until in-game
    int attempts = 0;
    while (!minecraft::init(env) && attempts < 60) {
        Sleep(1000);
        attempts++;
    }

    if (!minecraft::is_in_game(env)) {
        // Wait for the player to join a world
        int wait = 0;
        while (!minecraft::is_in_game(env) && wait < 120) {
            Sleep(1000);
            wait++;
        }
    }

    // Install render hook
    if (!hooks::install()) {
        MessageBoxA(nullptr, "Failed to hook wglSwapBuffers.\nOpenGL may not be initialized yet.",
                    "TeamColorHitbox", MB_OK | MB_ICONERROR);
        jvm::detach();
        FreeLibraryAndExitThread(g_module, 1);
        return 1;
    }

    g_running = true;

    // Main loop - check for eject key (DELETE key)
    while (g_running) {
        if (GetAsyncKeyState(VK_DELETE) & 1) {
            g_running = false;
            break;
        }

        // Toggle hitboxes with INSERT key
        if (GetAsyncKeyState(VK_INSERT) & 1) {
            renderer::config.enabled = !renderer::config.enabled;
        }

        // Toggle through walls with HOME key
        if (GetAsyncKeyState(VK_HOME) & 1) {
            renderer::config.through_walls = !renderer::config.through_walls;
        }

        // Toggle filled mode with END key
        if (GetAsyncKeyState(VK_END) & 1) {
            renderer::config.filled = !renderer::config.filled;
        }

        // Increase line width with PAGE UP
        if (GetAsyncKeyState(VK_PRIOR) & 1) {
            if (renderer::config.line_width < 5.0f)
                renderer::config.line_width += 0.5f;
        }

        // Decrease line width with PAGE DOWN
        if (GetAsyncKeyState(VK_NEXT) & 1) {
            if (renderer::config.line_width > 1.0f)
                renderer::config.line_width -= 0.5f;
        }

        Sleep(50);
    }

    // Cleanup
    hooks::remove();
    jvm::detach();
    Sleep(200);

    FreeLibraryAndExitThread(g_module, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE thread = CreateThread(nullptr, 0, main_thread, nullptr, 0, nullptr);
        if (thread) CloseHandle(thread);
    }
    return TRUE;
}
