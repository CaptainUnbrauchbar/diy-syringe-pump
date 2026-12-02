#include "dll_loader.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>

namespace {
char g_error[256] = "";
}

void* dllLoad(const char* path) {
  HMODULE h = LoadLibraryA(path);
  if (!h) snprintf(g_error, sizeof g_error, "LoadLibrary(%s) failed: error %lu", path, GetLastError());
  return h;
}

void* dllSymbol(void* dll, const char* name) {
  return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(dll), name));
}

void dllFree(void* dll) { FreeLibrary(static_cast<HMODULE>(dll)); }

const char* dllError() { return g_error; }
