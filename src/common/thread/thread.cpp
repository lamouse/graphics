module;

#ifdef __APPLE__
#include <mach/mach.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#if defined(__Bitrig__) || defined(__DragonFly__) || defined(__FreeBSD__) || defined(__OpenBSD__)
#include <pthread_np.h>
#else
#include <pthread.h>
#endif
#include <sched.h>
#endif
#ifndef _WIN32
#include <unistd.h>
#endif

#ifdef __FreeBSD__
#define cpu_set_t cpuset_t
#endif
#include <string>
#include <cstring>
#ifdef __linux__
#include <algorithm>
#include <sys/resource.h>
#include "logger.hpp"
#endif

module common.thread;

import :thread;
namespace {
#ifdef __linux__
    constexpr int NICE_AUDIO = -16;
    constexpr int NICE_URGENT_DISPLAY = -8;
    constexpr int NICE_DISPLAY = -4;
    constexpr int NICE_DEFAULT = 0;
    constexpr int NICE_BACKGROUND = 10;

    int LowestAllowedNice() {
        static const int lowest = [] {
            rlimit limit{};
            if (getrlimit(RLIMIT_NICE, &limit) != 0) {
                return 0;
            }
            if (limit.rlim_cur >= 40) {
                return -20;
            }
            return 20 - static_cast<int>(limit.rlim_cur);
        }();
        return lowest;
    }

    int NiceValueForPriority(common::thread::ThreadPriority priority) {
        const int wanted = [priority] {
            switch (priority) {
                case common::thread::ThreadPriority::Low: return NICE_BACKGROUND;
                case common::thread::ThreadPriority::Normal: return NICE_DEFAULT;
                case common::thread::ThreadPriority::High: return NICE_DISPLAY;
                case common::thread::ThreadPriority::VeryHigh: return NICE_URGENT_DISPLAY;
                case common::thread::ThreadPriority::Critical: return NICE_AUDIO;
                default: return NICE_DEFAULT;
            }
        }();
        return (std::max)(wanted, (std::min)(NICE_DEFAULT, LowestAllowedNice()));
    }
#endif

}
namespace common::thread {
#ifdef _WIN32

void SetCurrentThreadPriority(ThreadPriority new_priority) {
    auto* handle = GetCurrentThread();
    int windows_priority = 0;
    switch (new_priority) {
        case ThreadPriority::Low:
            windows_priority = THREAD_PRIORITY_BELOW_NORMAL;
            break;
        case ThreadPriority::Normal:
            windows_priority = THREAD_PRIORITY_NORMAL;
            break;
        case ThreadPriority::High:
            windows_priority = THREAD_PRIORITY_ABOVE_NORMAL;
            break;
        case ThreadPriority::VeryHigh:
            windows_priority = THREAD_PRIORITY_HIGHEST;
            break;
        case ThreadPriority::Critical:
            windows_priority = THREAD_PRIORITY_TIME_CRITICAL;
            break;
        default:
            windows_priority = THREAD_PRIORITY_NORMAL;
            break;
    }
    SetThreadPriority(handle, windows_priority);
}

#else

void SetCurrentThreadPriority(::common::thread::ThreadPriority new_priority) {
    const int nice_value = NiceValueForPriority(new_priority);
    if (setpriority(PRIO_PROCESS, 0, nice_value) != 0) {
        LOG_DEBUG(Common, "Could not set thread nice value to {}: {}", nice_value,
                  GetLastErrorMsg());
    }
}

#endif

#ifdef _MSC_VER
namespace {
auto UTF8ToUTF16W(const std::string& str) -> std::wstring {
    if (str.empty()) {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), nullptr, 0);
    std::wstring wstr(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), wstr.data(), len);
    return wstr;
}
}  // namespace

// Sets the debugger-visible name of the current thread.
void SetCurrentThreadName(const char* name) {
    SetThreadDescription(GetCurrentThread(), UTF8ToUTF16W(name).data());
}

#else  // !MSVC_VER, so must be POSIX threads

// MinGW with the POSIX threading model does not support pthread_setname_np
#if !defined(_WIN32) || defined(_MSC_VER)
void SetCurrentThreadName(const char* name) {
#ifdef __APPLE__
    pthread_setname_np(name);
#elif defined(__Bitrig__) || defined(__DragonFly__) || defined(__FreeBSD__) || defined(__OpenBSD__)
    pthread_set_name_np(pthread_self(), name);
#elif defined(__NetBSD__)
    pthread_setname_np(pthread_self(), "%s", (void*)name);
#elif defined(__linux__)
    // Linux limits thread names to 15 characters and will outright reject any
    // attempt to set a longer name with ERANGE.
    int ret = pthread_setname_np(pthread_self(), name);
    if (ret == ERANGE) {
        // Linux limits thread names to 15 characters and will outright reject any
        // attempt to set a longer name with ERANGE.
        char buf[16];
        size_t const len = std::min<size_t>(std::strlen(name), sizeof(buf) - 1);
        std::memcpy(buf, name, len);
        buf[len] = '\0';
        pthread_setname_np(pthread_self(), buf);
    }
#else
    pthread_setname_np(pthread_self(), name);
#endif
}
#endif

#if defined(_WIN32)
void SetCurrentThreadName(const char* name) {
    // Do Nothing on MingW
}
#endif

#endif

}  // namespace common::thread