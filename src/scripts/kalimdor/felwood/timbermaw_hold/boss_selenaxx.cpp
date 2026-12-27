#include "scriptPCH.h"
#include "timbermaw_hold.h"

enum
{
    SPELL_OVERFLOWING_ENERGY   = 41366,
    SPELL_EMPOWERED            = 41367,
    SPELL_DOOMSDAY             = 41368,
    SPELL_DOOM                 = 41369,
    SPELL_TAINT_OF_THE_SATYR   = 41370,
    SPELL_ADDICTIVE_POWER      = 41371,
    SPELL_RAIN_OF_DESTRUCTION  = 41372,
    SPELL_CORRUPTION           = 41373,
    SPELL_SATYR_CLAWS          = 41375,
    SPELL_IMPISH_FIENDS        = 41376,
    SPELL_IMPISH_FIRE          = 41377,
    SPELL_FEAR                 = 41378,
    SPELL_SHADOW_BOLT          = 41379,
    SPELL_BEAM_VISUAL          = 36764,

    NPC_FOULHEART_WARLOCK      = 62944,

    DOOM_LIMIT                 = 12
};

struct boss_selenaxxAI : public timbermaw_bossAI
{
    explicit boss_selenaxxAI(Creature* creature) : timbermaw_bossAI(creature, TYPE_SELENAXX) { boss_selenaxxAI::Reset(); }

    uint32 m_wave;
    uint32 m_rain, m_corruption, m_claws, m_beam;
    bool m_beamOn;
    ObjectGuid m_catcher;

    void Reset() override
    {
        m_wave = 0;
        m_rain = 2000;
        m_corruption = 24000;
        m_claws = 20000;
        m_beam = 4900;
        StopBeam();
    }

    void JustSummoned(Creature* summon) override
    {
        timbermaw_bossAI::JustSummoned(summon);
        summon->SetInCombatWithZone();
    }

    void JustDied(Unit* killer) override
    {
        StopBeam();
        timbermaw_bossAI::JustDied(killer);
    }

    Creature* GetGeode() const { return m_instance ? m_instance->GetSingleCreatureFromStorage(NPC_CORRUPTED_GEODE) : nullptr; }

    void StopBeam()
    {
        m_beamOn = false;
        ReleaseCatcher();
        m_creature->RemoveAurasDueToSpell(SPELL_EMPOWERED);
        if (Creature* geode = GetGeode())
        {
            geode->SetUInt32Value(UNIT_CHANNEL_SPELL, 0);
            geode->SetChannelObjectGuid(ObjectGuid());
        }
    }

    void ReleaseCatcher()
    {
        if (!m_catcher.IsEmpty())
            m_creature->RemoveAurasDueToSpell(SPELL_ADDICTIVE_POWER);
        if (Player* catcher = m_creature->GetMap()->GetPlayer(m_catcher))
            catcher->RemoveAurasDueToSpell(SPELL_EMPOWERED);
        m_catcher.Clear();
    }

    // The first player who stands between the geode and Selenaxx catches the beam.
    Player* FindCatcher(Creature* geode) const
    {
        float const length = geode->GetDistance2d(m_creature);
        float const angle = geode->GetAngle(m_creature);
        Player* catcher = nullptr;
        float nearest = length;
        for (Player* player : RandomPlayers(40, 60.0f))
        {
            float const distance = geode->GetDistance2d(player);
            float const offset = geode->GetAngle(player) - angle;
            if (std::cos(offset) <= 0.0f || distance * std::abs(std::sin(offset)) > 2.0f)
                continue;
            float const along = distance * std::cos(offset);
            if (along < nearest)
            {
                nearest = along;
                catcher = player;
            }
        }
        return catcher;
    }

    // Once a second. The beam empowers whoever stands in it, and doom gathers on Selenaxx while nobody does.
    void UpdateBeam()
    {
        Creature* geode = GetGeode();
        // It still held him at 46 yards, but two of four recorded raids never met the beam: the limit is estimated.
        if (!geode || !geode->IsAlive() || !geode->IsWithinDist(m_creature, 50.0f))
        {
            if (m_beamOn)
                StopBeam();
            return;
        }
        if (!m_beamOn)
        {
            m_beamOn = true;
            geode->CastSpell(geode, SPELL_OVERFLOWING_ENERGY, true);
            return;
        }

        Player* catcher = FindCatcher(geode);
        geode->SetUInt32Value(UNIT_CHANNEL_SPELL, SPELL_BEAM_VISUAL);
        geode->SetChannelObjectGuid(catcher ? catcher->GetObjectGuid() : m_creature->GetObjectGuid());

        if (!catcher)
        {
            ReleaseCatcher();
            if (!m_creature->HasAura(SPELL_EMPOWERED))
                geode->CastSpell(m_creature, SPELL_EMPOWERED, true);
            m_creature->CastSpell(m_creature, SPELL_DOOM, true);
            SpellAuraHolder const* doom = m_creature->GetSpellAuraHolder(SPELL_DOOM);
            if (doom && doom->GetStackAmount() >= DOOM_LIMIT)
            {
                m_creature->RemoveAurasDueToSpell(SPELL_DOOM);
                m_creature->CastSpell(m_creature, SPELL_DOOMSDAY, true);
            }
            return;
        }

        m_creature->RemoveAurasDueToSpell(SPELL_EMPOWERED);
        catcher->CastSpell(catcher, SPELL_TAINT_OF_THE_SATYR, true);
        if (m_catcher != catcher->GetObjectGuid())
        {
            ReleaseCatcher();
            m_catcher = catcher->GetObjectGuid();
            catcher->CastSpell(m_creature, SPELL_ADDICTIVE_POWER, true);
            geode->CastSpell(catcher, SPELL_EMPOWERED, true);
        }
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_wave < 4 && m_creature->GetHealthPercent() <= 80.0f - 20.0f * m_wave)
            if (DoCastSpellIfCan(m_creature, SPELL_IMPISH_FIENDS, CF_FORCE_CAST) == CAST_OK)
                ++m_wave;

        if (Ready(m_beam, diff))
        {
            UpdateBeam();
            m_beam = 1000;
        }

        // on whoever stands farthest away
        CastWhenReady(m_rain, diff, m_creature->SelectAttackingTarget(ATTACKING_TARGET_FARTHEST, 0, nullptr, SELECT_FLAG_PLAYER), SPELL_RAIN_OF_DESTRUCTION, 10000);
        CastWhenReady(m_claws, diff, m_creature->GetVictim(), SPELL_SATYR_CLAWS, urand(5000, 20000));
        if (Ready(m_corruption, diff))
        {
            for (Player* player : RandomPlayers(8))
                m_creature->CastSpell(player, SPELL_CORRUPTION, true);
            m_corruption = 24000;
        }
        DoMeleeAttackIfReady();
    }
};

// The waves: flameslingers throw fire, warlocks fear and throw shadow.
struct npc_impish_fiendAI : public ScriptedAI
{
    explicit npc_impish_fiendAI(Creature* creature) : ScriptedAI(creature) { npc_impish_fiendAI::Reset(); }

    uint32 m_bolt, m_fear;

    void Reset() override
    {
        m_bolt = urand(500, 3000);
        m_fear = urand(5000, 9000);
    }

    void UpdateAI(uint32 const diff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        bool const warlock = m_creature->GetEntry() == NPC_FOULHEART_WARLOCK;
        if (warlock && timbermaw_bossAI::Ready(m_fear, diff) && DoCastSpellIfCan(m_creature, SPELL_FEAR) == CAST_OK)
            m_fear = 18000;
        if (timbermaw_bossAI::Ready(m_bolt, diff))
            if (DoCastSpellIfCan(m_creature->GetVictim(), warlock ? SPELL_SHADOW_BOLT : SPELL_IMPISH_FIRE) == CAST_OK)
                m_bolt = 3000;

        DoMeleeAttackIfReady();
    }
};

// 41376 - Impish Fiends: a wave has to come while the last one still stands, which a creature's
// guardians would prevent
struct spell_impish_fiends : public SpellScript
{
    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const override
    {
        Unit* caster = spell->m_casterUnit;
        if (!caster || spell->m_spellInfo->Effect[effIdx] != SPELL_EFFECT_SUMMON_GUARDIAN)
            return true;

        for (int32 i = spell->m_spellInfo->CalculateSimpleValue(effIdx); i > 0; --i)
        {
            float x, y, z;
            caster->GetNearPoint(caster, x, y, z, 1.0f, frand(6.0f, 14.0f), frand(0.0f, 2 * M_PI_F));
            caster->SummonCreature(spell->m_spellInfo->EffectMiscValue[effIdx], x, y, z, 0.0f, TEMPSUMMON_TIMED_OR_CORPSE_DESPAWN, 300000);
        }
        return false;
    }
};

void AddSC_boss_selenaxx()
{
    RegisterTimbermawAI<boss_selenaxxAI>("boss_selenaxx");
    RegisterTimbermawAI<npc_impish_fiendAI>("npc_impish_fiend");
    RegisterTimbermawSpell<spell_impish_fiends>("spell_impish_fiends");
}
