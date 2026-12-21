#pragma once

#include <string>
#include <string_view>

namespace injection {

enum class Method {
    LoadLibraryRemote, // CreateRemoteThread(LoadLibraryW) — классика
    NtCreateThreadEx,  // то же, но через NtCreateThreadEx (обходит часть user-mode хуков)
    QueueUserApc,      // APC в поток цели, который ждёт в alertable-состоянии
    EarlyBird,         // APC в главный поток процесса, созданного CREATE_SUSPENDED
    ThreadHijack,      // SuspendThread + SetThreadContext + ResumeThread
    ManualMap,         // ручное отображение PE-образа без LoadLibrary/регистрации в PEB
    LdPreload          // POSIX: LD_PRELOAD / DYLD_INSERT_LIBRARIES (только запуск child)
};

inline const char *methodName(Method method) {
    switch (method) {
        case Method::LoadLibraryRemote: return "loadlibrary";
        case Method::NtCreateThreadEx: return "ntcreatethreadex";
        case Method::QueueUserApc: return "apc";
        case Method::EarlyBird: return "earlybird";
        case Method::ThreadHijack: return "threadhijack";
        case Method::ManualMap: return "manualmap";
        case Method::LdPreload: return "ld_preload";
    }
    return "unknown";
}

inline bool parseMethod(std::string_view text, Method &out) {
    if (text == "loadlibrary" || text == "load_library" || text == "load-library") {
        out = Method::LoadLibraryRemote;
        return true;
    }
    if (text == "ntcreatethreadex" || text == "nt") {
        out = Method::NtCreateThreadEx;
        return true;
    }
    if (text == "apc" || text == "queueuserapc") {
        out = Method::QueueUserApc;
        return true;
    }
    if (text == "earlybird" || text == "early_bird" || text == "early-bird") {
        out = Method::EarlyBird;
        return true;
    }
    if (text == "threadhijack" || text == "hijack" || text == "thread_hijack") {
        out = Method::ThreadHijack;
        return true;
    }
    if (text == "manualmap" || text == "manual_map" || text == "manual-map") {
        out = Method::ManualMap;
        return true;
    }
    if (text == "ld_preload" || text == "ldpreload" || text == "preload") {
        out = Method::LdPreload;
        return true;
    }
    return false;
}

inline const char *methodDescription(Method method) {
    switch (method) {
        case Method::LoadLibraryRemote:
            return "CreateRemoteThread + LoadLibraryW (классическое внедрение DLL)";
        case Method::NtCreateThreadEx:
            return "NtCreateThreadEx + LoadLibraryW (нативный запуск потока)";
        case Method::QueueUserApc:
            return "QueueUserAPC(LoadLibraryW) в поток цели в alertable-ожидании";
        case Method::EarlyBird:
            return "CreateProcess(CREATE_SUSPENDED) + QueueUserAPC + ResumeThread";
        case Method::ThreadHijack:
            return "Thread hijacking: SuspendThread + SetThreadContext(RIP) + ResumeThread";
        case Method::ManualMap:
            return "Manual map: ручное отображение PE-секций, релокаций и импортов";
        case Method::LdPreload:
            return "LD_PRELOAD / DYLD_INSERT_LIBRARIES (подключение загрузчиком при старте)";
    }
    return "unknown";
}

}  // namespace injection
