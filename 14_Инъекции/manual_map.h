#pragma once

#ifdef _WIN32

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <filesystem>
#include <string>

namespace injection {

struct ManualMapResult {
    void *remoteBase = nullptr;
    unsigned long entryExitCode = 0;
};

// Ручное отображение x64 PE (DLL) в чужой процесс:
//   - резервирует память под SizeOfImage;
//   - копирует заголовки и секции;
//   - применяет релокации (DIR64 / HIGHLOW) при отличии базы;
//   - разрешает импорты через LoadLibraryA/GetProcAddress инжектора;
//   - выставляет PAGE_* по характеристикам секций;
//   - вызывает точку входа (DllMainCRTStartup) с (base, DLL_PROCESS_ATTACH, nullptr).
// DLL не попадает в список модулей процесса (PEB Ldr) и не видна LoadLibrary.
// Ограничения: x64, без TLS-колбэков и delay-load импортов.
bool manualMapDll(HANDLE process, const std::filesystem::path &dllPath,
                  ManualMapResult *result, std::string *error);

}  // namespace injection

#endif  // _WIN32
