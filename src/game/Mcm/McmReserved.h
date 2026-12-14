// MCM: the one-time layout additions of MC4 (variant E), made before API 1.0 is declared. See MCM-ADAPTER.md, "ABI contract".
//
// MCM_RESERVED_BLOCK is the last member of WorldObject, Unit, Creature, Player, GameObject and Map: four spare 64-bit
// words and one extension pointer. A later minor takes a new member from the spare words, or hangs a core-private struct
// on m_mcmExt, so the class does not change its size or any offset. Nothing reads them yet.
#ifndef MANGOS_MCM_RESERVED_H
#define MANGOS_MCM_RESERVED_H

#include <cstdint>

#define MCM_RESERVED_BLOCK \
    public: \
        std::uint64_t m_mcmReserved[4] = {}; \
        void* m_mcmExt = nullptr

#endif
