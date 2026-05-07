#pragma once

#include <jni.h>
#include <windows.h>

namespace jvm {

bool attach();
void detach();
JNIEnv* get_env();
JavaVM* get_vm();

} // namespace jvm
