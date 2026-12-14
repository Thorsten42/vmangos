#include "ScriptObjects.h"
#include "Log.h"

namespace
{
    class ModProbeWorldScript : public WorldScript
    {
    public:
        ModProbeWorldScript()
            : WorldScript("mod_probe_world", { WORLDHOOK_ON_STARTUP })
        {
        }

        void OnStartup() override
        {
            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "[mod-probe] module loaded.");
        }
    };
}

void Addmod_probeScripts()
{
    new ModProbeWorldScript();
}
