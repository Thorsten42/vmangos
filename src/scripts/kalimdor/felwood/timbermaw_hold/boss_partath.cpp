#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_CHIEFTAIN_OF_WITHERMAW   = 34741,
    SPELL_WITHERMAW_RITUAL         = 34742,
    SPELL_LEECHING_STRIKE          = 34743,
    SPELL_DARK_LEECH               = 34745,
    SPELL_DARK_LEECH_DAMAGE        = 34746,
    SPELL_DARK_LEECH_HEAL          = 34747,
    SPELL_SHADE_OF_THE_WITHERMAW   = 34748,
    SPELL_ILLUMINATION_HEAL        = 34750,
    SPELL_ILLUMINATION_AURA        = 34751,
    SPELL_CAUTERIZING_FIRE         = 34752,
    SPELL_WITHERING_REJUVENATION   = 34753,
    SPELL_WITHERBOLT               = 34754
};

struct boss_partathAI : public timbermaw_bossAI
{
    explicit boss_partathAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_PARTATH) { boss_partathAI::Reset(); }

    bool m_ritualDone;
    uint32 m_leech, m_strike, m_shade;

    void Reset() override
    {
        m_ritualDone = false;
        m_leech = 12200;
        m_strike = 19200;
        m_shade = 51300;
    }

    std::list<Creature*> GetIlluminators() const
    {
        std::list<Creature*> illuminators;
        m_creature->GetCreatureListWithEntryInGrid(illuminators, NPC_ILLUMINATOR, 100.0f);
        return illuminators;
    }

    void Aggro(Unit* who) override
    {
        timbermaw_bossAI::Aggro(who);
        DoCastSpellIfCan(m_creature, SPELL_CHIEFTAIN_OF_WITHERMAW, CF_TRIGGERED);
        for (Creature* illuminator : GetIlluminators())
            if (illuminator->IsAlive() && !illuminator->IsInCombat())
                illuminator->AI()->AttackStart(who);
    }

    void EnterEvadeMode() override
    {
        timbermaw_bossAI::EnterEvadeMode();
        for (Creature* illuminator : GetIlluminators())
            if (!illuminator->IsAlive())
                illuminator->Respawn();
    }

    // The light of the Illuminators burns the shade away.
    void SpellHit(SpellCaster* /*caster*/, SpellEntry const* spell) override
    {
        if (spell->Id == SPELL_ILLUMINATION_HEAL)
            m_creature->RemoveAurasDueToSpell(SPELL_SHADE_OF_THE_WITHERMAW);
    }

    void JustSummoned(Creature* summon) override
    {
        timbermaw_bossAI::JustSummoned(summon);
        summon->SetInCombatWithZone();
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (!m_ritualDone && m_creature->GetHealthPercent() < 50.0f)
            m_ritualDone = DoCastSpellIfCan(m_creature, SPELL_WITHERMAW_RITUAL) == CAST_OK;

        CastWhenReady(m_shade, diff, m_creature, SPELL_SHADE_OF_THE_WITHERMAW, 52000);
        CastWhenReady(m_strike, diff, m_creature->GetVictim(), SPELL_LEECHING_STRIKE, 23500);
        CastWhenReady(m_leech, diff, RandomPlayer(), SPELL_DARK_LEECH, urand(13500, 19500));

        DoMeleeAttackIfReady();
    }
};

struct npc_withermaw_illuminatorAI : public ScriptedAI
{
    explicit npc_withermaw_illuminatorAI(Creature* creature) : ScriptedAI(creature) { npc_withermaw_illuminatorAI::Reset(); }

    uint32 m_fire, m_rejuvenation;

    void Reset() override
    {
        m_fire = urand(9000, 10000);
        m_rejuvenation = urand(24000, 30000);
    }

    void Aggro(Unit* who) override
    {
        DoCastSpellIfCan(m_creature, SPELL_ILLUMINATION_AURA, CF_TRIGGERED | CF_AURA_NOT_PRESENT);
        if (Creature* partath = GetPartath())
            if (!partath->IsInCombat())
                partath->AI()->AttackStart(who);
    }

    void EnterEvadeMode() override
    {
        m_creature->RemoveAurasDueToSpell(SPELL_ILLUMINATION_AURA);
        ScriptedAI::EnterEvadeMode();
    }

    Creature* GetPartath() const
    {
        ScriptedInstance* instance = static_cast<ScriptedInstance*>(m_creature->GetInstanceData());
        Creature* partath = instance ? instance->GetSingleCreatureFromStorage(NPC_PARTATH) : nullptr;
        return partath && partath->IsAlive() ? partath : nullptr;
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_rejuvenation, diff))
        {
            Unit* target = GetPartath();
            if (DoCastSpellIfCan(target ? target : m_creature, SPELL_WITHERING_REJUVENATION) == CAST_OK)
                m_rejuvenation = 28000;
        }
        if (timbermaw_bossAI::Ready(m_fire, diff))
            if (Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_CAUTERIZING_FIRE, SELECT_FLAG_PLAYER))
                if (DoCastSpellIfCan(target, SPELL_CAUTERIZING_FIRE) == CAST_OK)
                    m_fire = urand(9000, 11000);

        DoMeleeAttackIfReady();
    }
};

struct npc_withermaw_shadowkeeperAI : public ScriptedAI
{
    explicit npc_withermaw_shadowkeeperAI(Creature* creature) : ScriptedAI(creature) { npc_withermaw_shadowkeeperAI::Reset(); }

    uint32 m_bolt;

    void Reset() override { m_bolt = 6000; }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (timbermaw_bossAI::Ready(m_bolt, diff))
            if (Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_WITHERBOLT, SELECT_FLAG_PLAYER))
                if (DoCastSpellIfCan(target, SPELL_WITHERBOLT) == CAST_OK)
                    m_bolt = 6000;

        DoMeleeAttackIfReady();
    }
};

// 34745 - Dark Leech: hurts when it ends; run out it also heals Partath
struct spell_dark_leech : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        AuraRemoveMode const mode = aura->GetRemoveMode();
        Unit* caster = aura->GetCaster();
        if (apply || !caster || !caster->IsAlive() || (mode != AURA_REMOVE_BY_EXPIRE && mode != AURA_REMOVE_BY_DISPEL))
            return;

        caster->CastSpell(aura->GetTarget(), SPELL_DARK_LEECH_DAMAGE, true);
        if (mode == AURA_REMOVE_BY_EXPIRE)
            caster->CastSpell(caster, SPELL_DARK_LEECH_HEAL, true);
    }
};

void AddSC_boss_partath()
{
    RegisterTimbermawAI<boss_partathAI>("boss_partath");
    RegisterTimbermawAI<npc_withermaw_illuminatorAI>("npc_withermaw_illuminator");
    RegisterTimbermawAI<npc_withermaw_shadowkeeperAI>("npc_withermaw_shadowkeeper");
    RegisterTimbermawAura<spell_dark_leech>("spell_dark_leech");
}
