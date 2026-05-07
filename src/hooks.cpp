#include "hooks.h"
#include "jvm.h"
#include "minecraft.h"
#include "renderer.h"

#include <GL/gl.h>
#include <cstring>

namespace hooks {

typedef BOOL(WINAPI* wglSwapBuffers_t)(HDC);
static wglSwapBuffers_t original_wglSwapBuffers = nullptr;
static BYTE original_bytes[5] = {};
static BYTE jmp_bytes[5] = {};
static bool hooked = false;

static void unpatch() {
    if (!original_wglSwapBuffers || !hooked) return;
    DWORD old_protect;
    void* addr = reinterpret_cast<void*>(original_wglSwapBuffers);
    VirtualProtect(addr, 5, PAGE_EXECUTE_READWRITE, &old_protect);
    memcpy(addr, original_bytes, 5);
    VirtualProtect(addr, 5, old_protect, &old_protect);
}

static void repatch() {
    if (!original_wglSwapBuffers || !hooked) return;
    DWORD old_protect;
    void* addr = reinterpret_cast<void*>(original_wglSwapBuffers);
    VirtualProtect(addr, 5, PAGE_EXECUTE_READWRITE, &old_protect);
    memcpy(addr, jmp_bytes, 5);
    VirtualProtect(addr, 5, old_protect, &old_protect);
}

static BOOL WINAPI hooked_wglSwapBuffers(HDC hdc) {
    unpatch();

    JNIEnv* env = jvm::get_env();
    if (env && minecraft::is_in_game(env)) {
        float partial_ticks = minecraft::get_partial_ticks(env);
        CameraData camera = minecraft::get_camera(env, partial_ticks);
        auto players = minecraft::get_players(env, partial_ticks);
        renderer::render_hitboxes(players, camera, partial_ticks);
    }

    BOOL result = original_wglSwapBuffers(hdc);

    repatch();

    return result;
}

bool install() {
    HMODULE opengl = GetModuleHandleA("opengl32.dll");
    if (!opengl) return false;

    original_wglSwapBuffers = (wglSwapBuffers_t)GetProcAddress(opengl, "wglSwapBuffers");
    if (!original_wglSwapBuffers) return false;

    void* addr = reinterpret_cast<void*>(original_wglSwapBuffers);

    DWORD old_protect;
    VirtualProtect(addr, 5, PAGE_EXECUTE_READWRITE, &old_protect);
    memcpy(original_bytes, addr, 5);

    jmp_bytes[0] = 0xE9;
    DWORD rel_addr = (DWORD)((BYTE*)hooked_wglSwapBuffers - (BYTE*)addr - 5);
    memcpy(jmp_bytes + 1, &rel_addr, 4);

    memcpy(addr, jmp_bytes, 5);
    VirtualProtect(addr, 5, old_protect, &old_protect);

    hooked = true;
    return true;
}

void remove() {
    unpatch();
    hooked = false;
}

} // namespace hooks
