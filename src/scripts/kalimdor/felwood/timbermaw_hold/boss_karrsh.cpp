#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_CRUSHING_MAUL       = 33034,
    SPELL_SPEAR_OF_TIMBERMAW  = 33037,
    SPELL_FURIOUS_ROAR        = 33039,
    SPELL_STOMP               = 33043,
    SPELL_DEMON_WITHIN        = 33045,
    SPELL_SEED_OF_CORRUPTION  = 33046,
    SPELL_SEED_EXPLOSION      = 33047,
    SPELL_FEL_STOMP           = 33048,
    SPELL_SWEEP               = 40712,

    NPC_TIMBERMAW_SENTINEL    = 51297
};

struct boss_karrshAI : public timbermaw_bossAI
{
    explicit boss_karrshAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_KARRSH) { boss_karrshAI::Reset(); }

    bool m_demon;
    uint32 m_maul, m_sweep, m_spear, m_roar;
    uint32 m_demonWithin, m_seed, m_felStomp;

    void Reset() override
    {
        m_demon = false;
        m_maul = 9000;
        m_sweep = 37500;
        m_spear = 45000;
        m_roar = 49500;
        m_demonWithin = 8000;
        m_seed = 5000;
        m_felStomp = 20000;
    }

    // Both blows push the target back and make him look for the next one.
    void SpellHitTarget(Unit* target, SpellEntry const* spell) override
    {
        if (spell->Id == SPELL_CRUSHING_MAUL)
            DoModifyThreatPercent(target, -100);
        else if (spell->Id == SPELL_FURIOUS_ROAR && target == m_creature->GetVictim())
        {
            target->KnockBackFrom(m_creature, 15.0f, 7.0f);
            DoModifyThreatPercent(target, -100);
        }
    }

    void BecomeDemon()
    {
        if (DoCastSpellIfCan(m_creature, SPELL_STOMP, CF_TRIGGERED | CF_INTERRUPT_PREVIOUS) != CAST_OK)
            return;

        m_demon = true;
        m_creature->RemoveAurasDueToSpell(SPELL_SPEAR_OF_TIMBERMAW);
        for (float angle : { 1.6f, 4.7f })
        {
            float x, y, z;
            m_creature->GetNearPoint(m_creature, x, y, z, 1.0f, 8.0f, m_creature->GetOrientation() + angle);
            if (Creature* sentinel = m_creature->SummonCreature(NPC_TIMBERMAW_SENTINEL, x, y, z, m_creature->GetOrientation(), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 120000))
                sentinel->SetInCombatWithZone();
        }
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (!m_demon && m_creature->GetHealthPercent() < 50.0f)
            BecomeDemon();

        if (!m_demon)
        {
            CastWhenReady(m_maul, diff, m_creature->GetVictim(), SPELL_CRUSHING_MAUL, 20000);
            CastWhenReady(m_sweep, diff, m_creature, SPELL_SWEEP, 40000, CF_TRIGGERED);
            CastWhenReady(m_spear, diff, m_creature, SPELL_SPEAR_OF_TIMBERMAW, HOUR * IN_MILLISECONDS);
            CastWhenReady(m_roar, diff, m_creature, SPELL_FURIOUS_ROAR, 12000);
        }
        else
        {
            CastWhenReady(m_demonWithin, diff, m_creature, SPELL_DEMON_WITHIN, 8000);
            CastWhenReady(m_seed, diff, RandomPlayer(), SPELL_SEED_OF_CORRUPTION, urand(5000, 8000), CF_AURA_NOT_PRESENT);
            CastWhenReady(m_felStomp, diff, m_creature, SPELL_FEL_STOMP, 20000);
        }

        DoMeleeAttackIfReady();
    }
};

// 33046 - Seed of Corruption: bursts on the players around when it ends, however it ends
struct spell_karrsh_seed_of_corruption : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetEffIndex() != EFFECT_INDEX_0)
            return;

        Unit* caster = aura->GetCaster();
        Unit* target = aura->GetTarget();
        if (!caster || !caster->IsAlive() || !target->IsInWorld())
            return;

        std::list<Player*> players;
        target->GetAlivePlayerListInRange(target, players, 10.0f);
        for (Player* player : players)
            if (player != target)
                caster->CastSpell(player, SPELL_SEED_EXPLOSION, true);
    }
};

// 40712 - Sweep: his next blows also strike those beside the target
struct spell_karrsh_sweep : public AuraScript
{
    optional<SpellAuraProcResult> OnProc(Unit* owner, Unit* victim, uint32 amount, int32 /*originalAmount*/, Aura* /*aura*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/) override
    {
        if (!victim || !amount)
            return SPELL_AURA_PROC_FAILED;

        std::list<Player*> players;
        owner->GetAlivePlayerListInRange(owner, players, 10.0f);
        int32 damage = amount;
        for (Player* player : players)
        {
            if (player == victim || !owner->HasInArc(player, M_PI_F))
                continue;
            owner->CastCustomSpell(player, 40713, damage, {}, {}, true);
            return SPELL_AURA_PROC_OK;
        }
        return SPELL_AURA_PROC_FAILED;
    }
};

void AddSC_boss_karrsh()
{
    RegisterTimbermawAI<boss_karrshAI>("boss_karrsh");
    RegisterTimbermawAura<spell_karrsh_seed_of_corruption>("spell_karrsh_seed_of_corruption");
    RegisterTimbermawAura<spell_karrsh_sweep>("spell_karrsh_sweep");
}
