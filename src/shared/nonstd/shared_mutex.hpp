#ifndef H_SHARED_MUTEX
#define H_SHARED_MUTEX

#include <shared_mutex>

namespace nonstd
{
// The core is built as C++14 and the modules as C++17, and this alias is part of exported types (the Config singleton's
// lock policy), so it must not depend on the language standard of the translation unit: libstdc++ defines
// __cpp_lib_shared_mutex only from C++17, which made a module expect std::shared_mutex where the core exports
// std::shared_timed_mutex and no module with a Config singleton could be loaded on Linux. MSVC has one type for both.
#if defined(_MSC_FULL_VER) && _MSC_FULL_VER >= 190023918 && !defined(_USING_V110_SDK71_)
    using shared_mutex = std::shared_mutex;
#else
    using shared_mutex = std::shared_timed_mutex;
#endif
}

#endif