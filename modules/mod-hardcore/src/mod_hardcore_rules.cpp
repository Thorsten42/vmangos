// mod-hardcore: the rules of the hardcore mode, on the hooks of the core.
#include "mod_hardcore_internal.h"
#include "Mcm/McmHooks.h"

namespace mod_hardcore
{
    namespace
    {
        template<class T>
        T* Args(McmHookArgs const* args)
        {
            return args && args->size >= sizeof(T) ? const_cast<T*>(static_cast<T const*>(args)) : nullptr;
        }

        // ---- grace: a short immunity after a login, a lost socket or a transport ----
        void OnGraceEvent(McmHookPlayerGraceEvent* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            if (!IsHc(player))
                return;
            // a transport teleport and a lost socket: 20 seconds; a move on a transport (against falls from its glitches): 10
            SetImmunity(player, hook->stage == 1 ? 10 : 20);
        }

        void OnEnvDamage(McmHookPlayerEnvDamage* hook)
        {
            Player* player = static_cast<Player*>(hook->player);
            switch (hook->stage)
            {
                case 0: // environmental damage
                case 1: // fatigue and breath timers
                    if (HasImmunity(player))
                        hook->veto = 1;
                    break;
                case 2: // a fall under the map: only the graveyard teleport, no damage
                    if (IsHc(player))
                        hook->veto = 1;
                    break;
                case 3: // fall damage: a tenth
                    if (IsHc(player))
                        hook->damage /= 10;
                    break;
                default:
                    break;
            }
        }

        void OnCreatureCanAggro(McmHookCreatureCanAggro* hook)
        {
            Unit const* target = static_cast<Unit const*>(hook->target);
            switch (hook->stage)
            {
                case 0: // proximity aggro
                case 2: // a pet's line of sight
                    if (HasImmunity(target))
                        hook->result = 1;
                    break;
                default:
                    break;
            }
        }
    }

    class HardcoreRulesPlayer : public PlayerScript
    {
    public:
        HardcoreRulesPlayer() : PlayerScript("mod-hardcore_rules", { PLAYERHOOK_ON_LOGIN }) {}

        void OnLogin(Player* player) override
        {
            // safe for a moment after login
            if (IsHc(player))
                SetImmunity(player, 20);
        }
    };

    void RegisterRules()
    {
        McmWantHook(MCM_HOOK_PLAYER_GRACE_EVENT);
        McmWantHook(MCM_HOOK_PLAYER_ENV_DAMAGE);
        McmWantHook(MCM_HOOK_CREATURE_CAN_AGGRO);
        new HardcoreRulesPlayer();
    }

    bool OnRulesHook(uint32 id, McmHookArgs const* args)
    {
        switch (id)
        {
            case MCM_HOOK_PLAYER_GRACE_EVENT:
                if (auto* hook = Args<McmHookPlayerGraceEvent>(args))
                    OnGraceEvent(hook);
                break;
            case MCM_HOOK_PLAYER_ENV_DAMAGE:
                if (auto* hook = Args<McmHookPlayerEnvDamage>(args))
                    OnEnvDamage(hook);
                break;
            case MCM_HOOK_CREATURE_CAN_AGGRO:
                if (auto* hook = Args<McmHookCreatureCanAggro>(args))
                    OnCreatureCanAggro(hook);
                break;
            default:
                break;
        }
        return false;
    }
}
