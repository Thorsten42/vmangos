// MCM: the one-time layout additions of MC4 (variant E), made before API 1.0 is declared. See MCM-ADAPTER.md, "Reserved block and store".
//
// MCM_RESERVED_BLOCK is the last member of WorldObject, Unit, Creature, Player, GameObject and Map: four spare 64-bit
// words and one extension pointer. It is PRIVATE to the core: a module never reads or writes it. The core uses m_mcmExt of
// WorldObject and Map for the keyed module store (McmStore.h); the other words are spare for later minors, so the class does
// not change its size or any offset.
#ifndef MANGOS_MCM_RESERVED_H
#define MANGOS_MCM_RESERVED_H

#include <cstddef>
#include <cstdint>

// The one friend of every block: static_asserts and the store use it, nothing else does.
struct McmReservedAccess
{
    template<class T> static constexpr std::size_t ReservedOffset() { return offsetof(T, m_mcmReserved); }
    template<class T> static constexpr std::size_t ExtOffset() { return offsetof(T, m_mcmExt); }
    template<class T> static void*& Ext(T& object) { return object.m_mcmExt; }
};

// Frees the store a WorldObject or Map hung on its m_mcmExt (calls every destroy callback of the module data). Core function.
void McmStoreRelease(void*& ext);

#define MCM_RESERVED_BLOCK \
    private: \
        friend struct McmReservedAccess; \
        std::uint64_t m_mcmReserved[4] = {}; \
        void* m_mcmExt = nullptr

#endif
