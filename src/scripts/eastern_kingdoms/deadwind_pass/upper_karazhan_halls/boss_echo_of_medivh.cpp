#include "scriptPCH.h"
#include "upper_karazhan_halls.h"

enum
{
    SPELL_ENRAGE = 8269,
    SPELL_GUARDIANS_IRE = 51109,
    SPELL_MEDIVHS_FURY = 51110,
    SPELL_GAZE_OF_THE_GUARDIAN = 51111,
    SPELL_PYROBLAST = 51112,
    SPELL_FLAMESTRIKE = 51113,
    SPELL_FROST_NOVA = 51114,
    SPELL_ARCANE_BLAST = 51116,
    SPELL_FROSTBOLT = 51118,
    SPELL_ARCANE_MISSILES = 51120,
    SPELL_SHADOWBOLT = 51122,
    SPELL_SHADOWFORM = 51125,
    SPELL_DOOM_OF_MEDIVH_BLAST = 40004,
    SPELL_DOOM_OF_MEDIVH_DISPELLED = 40005,
    SPELL_DOOM_OF_MEDIVH = 40006,
    SPELL_CORRUPTION_OF_MEDIVH = 52674,

    NPC_UNSTOPPABLE_INFERNAL = 59995,
    NPC_LINGERING_DOOM = 60062,
};

struct npc_echo_of_medivhAI : public ScriptedAI
{
    npc_echo_of_medivhAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        Reset();

    }

    bool m_phase2;
    bool m_phase3;
    bool m_phase4;
    uint32 m_nextSpell;
    uint32 m_shadowBoltTimer;
    uint32 m_doomTimer;
    uint32 m_corruptionTimer;
    uint32 m_spreadTimer;
    ObjectGuid m_corrupted;

    void Reset() override
    {
        m_phase2 = false;
        m_phase3 = false;
        m_phase4 = false;
        m_nextSpell = 0;
        m_shadowBoltTimer = 18000;
        m_doomTimer = urand(6500, 16000);
        m_corruptionTimer = urand(25000, 28000);
        m_spreadTimer = 0;
        m_corrupted.Clear();
    }

    // Every 21 seconds one more stack on the whole raid; the fifth tears it apart.
    void DoomOfMedivh()
    {
        std::vector<Player*> doomed;
        for (auto const& ref : m_creature->GetMap()->GetPlayers())
        {
            Player* player = ref.getSource();
            if (!player || !player->IsAlive() || player->IsGameMaster() || !player->IsWithinDistInMap(m_creature, 100.0f))
                continue;
            m_creature->CastSpell(player, SPELL_DOOM_OF_MEDIVH, true);
            SpellAuraHolder* holder = player->GetSpellAuraHolder(SPELL_DOOM_OF_MEDIVH);
            if (holder && holder->GetStackAmount() >= 5)
                doomed.push_back(player);
        }
        for (Player* player : doomed)
        {
            player->RemoveAurasDueToSpell(SPELL_DOOM_OF_MEDIVH);
            m_creature->CastSpell(player, SPELL_DOOM_OF_MEDIVH_DISPELLED, true);
            if (Creature* doom = m_creature->SummonCreature(NPC_LINGERING_DOOM, player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_COMBAT_OR_CORPSE_DESPAWN, 30000))
                doom->CastSpell(doom, SPELL_DOOM_OF_MEDIVH_BLAST, true);
        }
    }

    // It leaps over to those who stand close after six seconds.
    void SpreadCorruption()
    {
        Player* corrupted = m_creature->GetMap()->GetPlayer(m_corrupted);
        if (!corrupted || !corrupted->IsAlive() || !corrupted->HasAura(SPELL_CORRUPTION_OF_MEDIVH))
            return;
        for (auto const& ref : m_creature->GetMap()->GetPlayers())
        {
            Player* player = ref.getSource();
            if (player && player != corrupted && player->IsAlive() && !player->IsGameMaster() && player->IsWithinDistInMap(corrupted, 8.0f) && !player->HasAura(SPELL_CORRUPTION_OF_MEDIVH)) // distance estimated
                m_creature->CastSpell(player, SPELL_CORRUPTION_OF_MEDIVH, true);
        }
    }

    void JustSummoned(Creature* summon) override { summon->SetInCombatWithZone(); }

    void SpellHit(SpellCaster* /*pCaster*/, SpellEntry const* pSpellEntry) override
    {
        if (pSpellEntry->HasEffect(SPELL_EFFECT_INTERRUPT_CAST))
        {
            m_creature->CastSpell(m_creature, SPELL_GUARDIANS_IRE, true);

            if (SpellAuraHolder* pAura = m_creature->GetSpellAuraHolder(SPELL_GUARDIANS_IRE))
            {
                if (pAura->GetStackAmount() >= 4)
                    m_creature->CastSpell(m_creature, SPELL_MEDIVHS_FURY, true);
            }
        }
    }

    void UpdateAI(const uint32 diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (upper_karazhan_bossAI::Ready(m_doomTimer, diff))
        {
            m_doomTimer = 21000;
            DoomOfMedivh();
        }

        if (upper_karazhan_bossAI::Ready(m_corruptionTimer, diff))
        {
            if (Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, nullptr, SELECT_FLAG_PLAYER))
            {
                m_creature->CastSpell(target, SPELL_CORRUPTION_OF_MEDIVH, true);
                m_corrupted = target->GetObjectGuid();
                m_corruptionTimer = urand(24500, 26700);
                m_spreadTimer = 6000;
            }
        }

        if (m_spreadTimer && upper_karazhan_bossAI::Ready(m_spreadTimer, diff))
            SpreadCorruption();

        bool const shadowform = m_creature->HasAura(SPELL_SHADOWFORM);
        if (shadowform)
            upper_karazhan_bossAI::Ready(m_shadowBoltTimer, diff);

        if (m_creature->IsNonMeleeSpellCasted())
            return;

        if (m_creature->GetHealthPercent() < 80.0f && !m_phase2)
        {
            m_phase2 = true;
            m_creature->SummonCreature(NPC_UNSTOPPABLE_INFERNAL, 0, 0, 0, 0, TEMPSUMMON_TIMED_COMBAT_OR_CORPSE_DESPAWN, 30000);
            return;
        }

        if (m_creature->GetHealthPercent() < 50.0f && !m_phase3)
        {
            m_phase3 = true;
            m_creature->CastSpell(m_creature, SPELL_SHADOWFORM, true);
            m_creature->SummonCreature(NPC_UNSTOPPABLE_INFERNAL, 0, 0, 0, 0, TEMPSUMMON_TIMED_COMBAT_OR_CORPSE_DESPAWN, 30000);
            return;
        }

        if (m_creature->GetHealthPercent() < 20.0f && !m_phase4)
        {
            m_phase4 = true;
            m_creature->CastSpell(m_creature, SPELL_ENRAGE, true);
            m_creature->CastSpell(m_creature, SPELL_MEDIVHS_FURY, true);
            m_creature->SummonCreature(NPC_UNSTOPPABLE_INFERNAL, 0, 0, 0, 0, TEMPSUMMON_TIMED_COMBAT_OR_CORPSE_DESPAWN, 30000);
            return;
        }

        if (shadowform && !m_shadowBoltTimer)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_SHADOWBOLT) == CAST_OK)
            {
                m_shadowBoltTimer = 20000;                  // estimated
                return;
            }
        }

        // Always the same order, one spell after the other.
        static uint32 const spells[] = { SPELL_PYROBLAST, SPELL_FROST_NOVA, SPELL_ARCANE_BLAST, SPELL_GAZE_OF_THE_GUARDIAN, SPELL_FLAMESTRIKE, SPELL_FROSTBOLT };
        uint32 const spellId = spells[m_nextSpell];
        Unit* target = m_creature->GetVictim();
        if (spellId == SPELL_FLAMESTRIKE || spellId == SPELL_FROSTBOLT || spellId == SPELL_PYROBLAST)
            if (Unit* other = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, spellId, SELECT_FLAG_IN_LOS | SELECT_FLAG_PLAYER))
                target = other;
        if (DoCastSpellIfCan(target, spellId) == CAST_OK)
        {
            m_nextSpell = (m_nextSpell + 1) % (sizeof(spells) / sizeof(spells[0]));
            return;
        }

        DoMeleeAttackIfReady();
    }
};

// 40006 - Doom of Medivh: dispelling it hurts and leaves an enemy behind
struct spell_doom_of_medivh : public AuraScript
{
    void OnAfterApply(Aura* aura, bool apply) override
    {
        if (apply || aura->GetRemoveMode() != AURA_REMOVE_BY_DISPEL)
            return;
        Unit* target = aura->GetTarget();
        Unit* caster = aura->GetCaster();
        if (!caster || !caster->IsAlive() || !caster->IsInCombat())
            return;
        caster->CastSpell(target, SPELL_DOOM_OF_MEDIVH_DISPELLED, true);
        caster->SummonCreature(NPC_LINGERING_DOOM, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_COMBAT_OR_CORPSE_DESPAWN, 30000);
    }
};

CreatureAI* GetAI_npc_echo_of_medivh(Creature* pCreature)
{
    return new npc_echo_of_medivhAI(pCreature);
}

void AddSC_boss_echo_of_medivh()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "npc_echo_of_medivh";
    newscript->GetAI = &GetAI_npc_echo_of_medivh;
    newscript->RegisterSelf();

    RegisterUpperKarazhanAura<spell_doom_of_medivh>("spell_doom_of_medivh");
}
