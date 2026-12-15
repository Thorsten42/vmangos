#ifndef MCM_CORE_API_H
#define MCM_CORE_API_H

// One instance of the core's state for the core and every dynamic module (Windows): data and registries a module uses live in
// mangosd.exe. A module (MCM_MODULE_DLL, set by modules/CMakeLists.txt) imports them; everything else exports them. Linux: -rdynamic, empty.
#if defined(_WIN32) && defined(_MSC_VER)
#  ifdef MCM_MODULE_DLL
#    define MCM_CORE_API __declspec(dllimport)
#  else
#    define MCM_CORE_API __declspec(dllexport)
#  endif
#else
#  define MCM_CORE_API
#endif

#endif
