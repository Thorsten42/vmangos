// MCM: the core side of the guarded extension hooks (Mcm/McmHooks.h, ids from MCM_HOOK_PLAYER_HONOR_RANK_DISPLAY on).
// A call site asks McmHookWanted(id) first: without a module that called McmWantHook(id) it costs one array read and the
// args are never built. With one, McmFireHook sends the args to every WorldScript (OnMcmHook).
//
//   if (McmHookWanted(MCM_HOOK_X))
//   {
//       McmHookX args;
//       McmHookInit(args, MCM_HOOK_X);        // size, id, every other field zero
//       args.player = this;
//       McmFireHook(args);
//       if (args.result) ...
//   }
#ifndef MANGOS_MCM_HOOK_CALL_H
#define MANGOS_MCM_HOOK_CALL_H

#include "Mcm/McmHooks.h"
#include "ScriptMgr.h"
#include "ScriptObjects.h"

// set by McmWantHook (McmExtensions.cpp) while the modules register; read-only once the world runs
extern bool g_mcmHookWanted[MCM_HOOK_WANT_LIMIT];

inline bool McmHookWanted(uint32 id)
{
    return id < MCM_HOOK_WANT_LIMIT && g_mcmHookWanted[id];
}

template<class T>
inline void McmHookInit(T& args, uint32 id)
{
    args = T();
    args.size = sizeof(T);
    args.id = id;
}

// true when one of the WorldScripts answered "handled"
template<class T>
inline bool McmFireHook(T& args)
{
    bool handled = false;
    ScriptRegistry<WorldScript>::ForEach([&](WorldScript* script) { if (script->OnMcmHook(args.id, &args)) handled = true; });
    return handled;
}

#endif
