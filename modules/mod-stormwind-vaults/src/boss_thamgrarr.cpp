// SPDX-License-Identifier: GPL-2.0-or-later
#include "scriptPCH.h"
#include <cstdint>

namespace mod_stormwind_vaults
{


using namespace std;

struct boss_thamgrarrAI final : ScriptedAI {
    explicit boss_thamgrarrAI(Creature *creature) : ScriptedAI(creature) {
        boss_thamgrarrAI::Reset();
    }

    void Reset() override {
        // His spells need 50000 mana; the base template has none. The rows set it in the template (as_rows), the
        // restore puts 0 back, so with the module the mana stays here.
        me->SetMaxPower(POWER_MANA, 50000);
        me->SetPower(POWER_MANA, 50000);
    }

    void Aggro(Unit *) override {
        _lastUpdateTick = 0;
        _iceBlockPhase = eIceBlockPhases::PhaseOne;

        _lastSpellEventProcessedAt = 0;
        _spellEventQueue.Reset();
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::RainOfFire), Seconds(6));
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::Fireball), Seconds(10));
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::KnockAway), Seconds(12), Seconds(14));
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::IceBlock), Milliseconds(400));

        _lastTextEventProcessedAt = 0;
        _textEventQueue.Reset();
        _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::AggroTham), Milliseconds(0));
        _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::AggroGrarr), Milliseconds(0));
    }

    void JustDied(Unit *) override {
        // Said here, not queued: UpdateAI no longer runs once he is dead.
        me->MonsterSendTextToZone("Defeated by mongrels...", CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, nullptr, _nameTham);
        me->MonsterSendTextToZone("Tham, Grarr not feel so good...", CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, nullptr, _nameGrarr);
    }

    void UpdateAI(const uint32_t diff) override {
        _lastUpdateTick += diff;

        if (!me->SelectHostileTarget() || !me->GetVictim()) {
            return;
        }

        _spellEventQueue.Update(diff);

        switch (const auto nextEvent = PopSpellEvent(); nextEvent) {
            case eSpellEvents::EventNone:
                DoMeleeAttackIfReady();
                break;
            case eSpellEvents::RainOfFire:
                if (!SpellEventRainOfFirePredicate()) {
                    _spellEventQueue.Repeat(Milliseconds(400));
                    break;
                }

                SpellEventRainOfFireHandler();
                break;
            case eSpellEvents::Fireball:
                if (!SpellEventFireballPredicate()) {
                    _spellEventQueue.Repeat(Milliseconds(400));
                    break;
                }

                SpellEventFireballHandler();
                break;
            case eSpellEvents::KnockAway:
                if (!SpellEventSlamPredicate()) {
                    _spellEventQueue.Repeat(Milliseconds(400));
                    break;
                }

                SpellEventSlamHandler();
                break;
            case eSpellEvents::IceBlock:
                if (!SpellEventIceBlockPredicate()) {
                    _spellEventQueue.Repeat(Milliseconds(400));
                    break;
                }

                SpellEventIceBlockHandler();
                break;
        }

        // We update the text event queue after spell event processing, because spell events may want to queue up text events.
        _textEventQueue.Update(diff);

        switch (const auto nextEvent = PopTextEvent(); nextEvent) {
            case eTextEvents::EventNone:
                break;
            case eTextEvents::AggroTham:
                me->MonsterSendTextToZone("Finally, something to amuse me.", CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, nullptr, _nameTham);
                break;
            case eTextEvents::AggroGrarr:
                me->MonsterSendTextToZone("Kill them, kill them all!", CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, nullptr, _nameGrarr);
                break;
            case eTextEvents::RainOfFireTham:
                me->MonsterSendTextToZone("Death comes from above.", CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, nullptr, _nameTham);
                break;
            case eTextEvents::RainOfFireGrarr:
                me->MonsterSendTextToZone("Grarr sees puny people dance! Dance more for Grarr!", CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, nullptr, _nameGrarr);
                break;
            case eTextEvents::KnockAwayTham:
                me->MonsterSendTextToZone("You're making me angry!", CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, nullptr, _nameTham);
                break;
            case eTextEvents::KnockAwayGrarr:
                me->MonsterSendTextToZone("Back, stay back!", CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, nullptr, _nameGrarr);
                break;
            case eTextEvents::IceBlockTham:
                me->MonsterSendTextToZone("I will not fail!", CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, nullptr, _nameTham);
                break;
            case eTextEvents::IceBlockGrarr:
                me->MonsterSendTextToZone("Grarr starting to feel cold...", CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, nullptr, _nameGrarr);
                break;
        }
    }

private:
    enum eSpellIds {
        SpellFireball = 25306,
        SpellKnockAway = 18670,
        SpellIceBlock = 11958,
        SpellRainOfFire = 19717,
    };

    enum class eSpellEvents {
        EventNone,
        Fireball,
        KnockAway,
        IceBlock,
        RainOfFire,
    };

    enum class eTextEvents {
        EventNone,
        AggroTham,
        AggroGrarr,
        RainOfFireTham,
        RainOfFireGrarr,
        KnockAwayTham,
        KnockAwayGrarr,
        IceBlockTham,
        IceBlockGrarr,
    };

    enum class eIceBlockPhases {
        PhaseOne,
        Finished
    };

    EventMap _spellEventQueue;
    EventMap _textEventQueue;
    uint32_t _lastUpdateTick = 0;
    uint32_t _lastSpellEventProcessedAt = 0;
    uint32_t _lastTextEventProcessedAt = 0;
    const uint32_t _minimumTicksBetweenSpellEvents = 4000;
    const uint32_t _minimumTicksBetweenTextEvents = 1250;
    const char *_nameTham = "Tham";
    const char *_nameGrarr = "Grarr";
    eIceBlockPhases _iceBlockPhase = eIceBlockPhases::PhaseOne;

    [[nodiscard]]
    eSpellEvents PopSpellEvent() {
        // If we're popping events too quickly, return EventNone.
        if (_lastUpdateTick - _lastSpellEventProcessedAt < _minimumTicksBetweenSpellEvents) {
            return eSpellEvents::EventNone;
        }

        const auto poppedEvent = static_cast<eSpellEvents>(_spellEventQueue.ExecuteEvent());
        // If we successfully popped an event, update the tick counter.
        if (poppedEvent != eSpellEvents::EventNone) {
            _lastSpellEventProcessedAt = _lastUpdateTick;
        }
        return poppedEvent;
    }

    [[nodiscard]]
    eTextEvents PopTextEvent() {
        // If we're popping events too quickly, return EventNone.
        if (_lastUpdateTick - _lastTextEventProcessedAt < _minimumTicksBetweenTextEvents) {
            return eTextEvents::EventNone;
        }

        const auto poppedEvent = static_cast<eTextEvents>(_textEventQueue.ExecuteEvent());
        // If we successfully popped an event, update the tick counter.
        if (poppedEvent != eTextEvents::EventNone) {
            _lastTextEventProcessedAt = _lastUpdateTick;
        }
        return poppedEvent;
    }

    [[nodiscard]]
    bool SpellEventRainOfFirePredicate() const {
        return !me->IsNonMeleeSpellCasted();
    }

    void SpellEventRainOfFireHandler() {
        DoCast(me->GetVictim(), SpellRainOfFire);
        _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::RainOfFireTham), Milliseconds(0));
        _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::RainOfFireGrarr), Milliseconds(0));
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::RainOfFire), Seconds(18), Seconds(20));
    }

    [[nodiscard]]
    bool SpellEventFireballPredicate() const {
        return !me->IsNonMeleeSpellCasted();
    }

    void SpellEventFireballHandler() {
        const auto randomPlayer = GetRandomPlayerInRange(30.f, true, nullptr);
        if (randomPlayer == nullptr) {
            // Failed to find a player, just return and try again.
            _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::Fireball), Milliseconds(400));
            return;
        }
        DoCast(randomPlayer, SpellFireball);
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::Fireball), Seconds(10));
    }

    [[nodiscard]]
    bool SpellEventSlamPredicate() const {
        return !me->IsNonMeleeSpellCasted();
    }

    void SpellEventSlamHandler() {
        DoCast(me->GetVictim(), SpellKnockAway);
        _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::KnockAwayTham), Milliseconds(0));
        _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::KnockAwayGrarr), Milliseconds(0));
        _spellEventQueue.ScheduleEvent(static_cast<uint32_t>(eSpellEvents::KnockAway), Seconds(12), Seconds(14));
    }

     [[nodiscard]]
    bool SpellEventIceBlockPredicate() const {
        if (me->IsNonMeleeSpellCasted()) {
            return false;
        }

        switch (_iceBlockPhase) {
            case eIceBlockPhases::PhaseOne:
                return me->GetHealthPercent() <= 10;
            case eIceBlockPhases::Finished:
            default:
                return false;
        }
    }

    void SpellEventIceBlockHandler() {
        DoCast(me, SpellIceBlock);
        switch (_iceBlockPhase) {
            case eIceBlockPhases::PhaseOne:
                _iceBlockPhase = eIceBlockPhases::Finished;
                _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::IceBlockTham), Milliseconds(0));
                _textEventQueue.ScheduleEvent(static_cast<uint32_t>(eTextEvents::IceBlockGrarr), Milliseconds(0));
                break;
            case eIceBlockPhases::Finished:
                break;
        }
    }
};

CreatureAI *GetAI_boss_thamgrarr(Creature *creature) {
    return new boss_thamgrarrAI(creature);
}

void AddSC_boss_thamgrarr() {
    auto pScript = new Script;
    pScript->Name = "boss_thamgrarr";
    pScript->GetAI = &GetAI_boss_thamgrarr;
    pScript->RegisterSelf();
}

} // namespace mod_stormwind_vaults
