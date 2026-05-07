#include "jvm.h"

namespace jvm {

static JavaVM* g_vm = nullptr;
static JNIEnv* g_env = nullptr;

typedef jint(JNICALL* JNI_GetCreatedJavaVMs_t)(JavaVM**, jsize, jsize*);

bool attach() {
    HMODULE jvm_dll = GetModuleHandleA("jvm.dll");
    if (!jvm_dll) return false;

    auto get_vms = (JNI_GetCreatedJavaVMs_t)GetProcAddress(jvm_dll, "JNI_GetCreatedJavaVMs");
    if (!get_vms) return false;

    jsize count = 0;
    if (get_vms(&g_vm, 1, &count) != JNI_OK || count == 0) return false;

    jint res = g_vm->AttachCurrentThread((void**)&g_env, nullptr);
    return res == JNI_OK && g_env != nullptr;
}

void detach() {
    if (g_vm) {
        g_vm->DetachCurrentThread();
        g_env = nullptr;
    }
}

JNIEnv* get_env() {
    return g_env;
}

JavaVM* get_vm() {
    return g_vm;
}

} // namespace jvm
