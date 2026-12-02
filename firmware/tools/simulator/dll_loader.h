#pragma once
// LoadLibrary/GetProcAddress/FreeLibrary without windows.h in the callers (its macros clash with the
// Arduino stub, e.g. INPUT).
void* dllLoad(const char* path);
void* dllSymbol(void* dll, const char* name);
void dllFree(void* dll);
const char* dllError();  // text of the last failed load
