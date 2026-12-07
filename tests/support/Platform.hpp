#ifndef DRIFT_CORE_TEST_PLATFORM_HPP
#define DRIFT_CORE_TEST_PLATFORM_HPP

// What the tests ask of the system they run on, said once for POSIX and once for Windows (DS-913): a thread with a
// stack of a size the test chooses, and an environment variable set or removed for the length of a test.

#include <cstddef>
#include <cstdlib>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX  // windows.h would make min and max macros, and std::numeric_limits<T>::max() unreadable
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <pthread.h>
#endif

namespace drift {
namespace core {
namespace test {

/// Runs a function on a thread of its own with a stack of `bytes`, and waits for it: a walk that must not recurse as
/// deep as its input is checked on a stack much smaller than a program's.
class SmallStack {
 public:
  using Body = void* (*)(void*);
  /// True when the thread ran to its end.
  static bool run(std::size_t bytes, Body body, void* argument) {
#ifdef _WIN32
    struct Call {
      Body body;
      void* argument;
    } call{body, argument};
    const auto start = [](LPVOID p) -> DWORD {
      const Call* c = static_cast<const Call*>(p);
      c->body(c->argument);
      return 0;
    };
    HANDLE worker = CreateThread(nullptr, bytes, start, &call, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
    if (worker == nullptr) return false;
    WaitForSingleObject(worker, INFINITE);
    CloseHandle(worker);
    return true;
#else
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, bytes);
    pthread_t worker;
    const bool started = pthread_create(&worker, &attributes, body, argument) == 0;
    if (started) pthread_join(worker, nullptr);
    pthread_attr_destroy(&attributes);
    return started;
#endif
  }
};

/// An environment variable set or removed.
class Environment {
 public:
  static void set(const std::string& name, const std::string& value) {
#ifdef _WIN32
    _putenv_s(name.c_str(), value.c_str());
#else
    setenv(name.c_str(), value.c_str(), 1);
#endif
  }
  static void unset(const std::string& name) {
#ifdef _WIN32
    _putenv_s(name.c_str(), "");
#else
    unsetenv(name.c_str());
#endif
  }
};

}  // namespace test
}  // namespace core
}  // namespace drift

#endif
