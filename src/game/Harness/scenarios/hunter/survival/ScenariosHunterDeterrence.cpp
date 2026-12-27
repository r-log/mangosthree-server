/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "combat/ThreatManager.h"
#include "spells/pipeline/Spell.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterDeterrence.cpp
 * @brief What Deterrence does to the hunter (2581) and what Feign Death does to a cast aimed at him (2582).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2581 `hunter-deterrence`: a level 85 orc hunter and a Camel 25 yards ahead. The first step puts the Camel's
         * Shadow Word: Pain 589 on him with its tick held at 1000 and reads one tick. The second starts a melee attack
         * and Auto Shot, casts Deterrence 19263 and reads which of the two still run; it then stops both and tries
         * Arcane Shot, a melee attack and Auto Shot anew; at its read it takes the tick of the Camel's 589
         * and the two auras that come with Deterrence, cancels 19263 and reads the two auras again.
         *
         * `ran=<melee>/<auto>,left=<melee>/<auto>,shot=<ok|pacified|..>,melee=<yes|no>,auto=<on|off>,
         * tick=<before>/<in>,held=<auras>,after=<auras>`, `ran` before Deterrence and `left` right after it. OK
         * `ran=yes/on,left=no/off,shot=pacified,melee=no,auto=off,tick=1000/700,held=67801+114406,after=none`; BUG
         * `ran=yes/on,left=yes/on,shot=ok,melee=yes,auto=on,tick=1000/1000,held=67801,after=67801`.
         */
        class HunterDeterrence : public HunterProofScenario
        {
        public:
            HunterDeterrence() : HunterProofScenario("hunter-deterrence", 2581, "hunterDeterrence") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kAutoShot, kArcane, kDeterrence }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(4000, 3600), WaitRead(4500, 3500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19263: 72 fields, fnv 376ed5b6
{ 19263, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 184 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 287 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 264 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 67801: 72 fields, fnv 20740c78
{ 67801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 288 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 185 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAmplitude", 1065353216 }, { "eff2.EffectAura", 28 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 114406: 26 fields, fnv 5f7c107c
{ 114406, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 589: 26 fields, fnv cb49aeac
{ 589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1042603311 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    m_from = m_rec.Packets().size();
                    if (k == 0)
                    {
                        EnemyCastsAt(*camel, *p, kPain);
                        Aura* pain = p->Auras().GetAura(kPain, EFFECT_INDEX_0);
                        if (pain)
                        {
                            pain->GetModifier()->m_amount = 1000;
                        }
                        m_rec.Note(std::string("the Camel's Shadow Word: Pain on him: ") + Word(pain != NULL));
                        return;
                    }
                    ReadyCast(*p, kAutoShot);
                    bool const shooting = StartAutoShot(*p, *camel);
                    p->Combat().Attack(camel, true);
                    m_ran = Running(*p, shooting);
                    ReadyCast(*p, kDeterrence);
                    p->CastSpell(p, kDeterrence, false);
                    m_left = Running(*p, AutoShotOn(*p));
                    p->Combat().AttackStop();
                    StopAutoShot(*p);
                    ReadyCast(*p, kArcane);
                    m_shot = ShotResult(*p, *camel);
                    m_melee = p->Combat().Attack(camel, true);
                    ReadyCast(*p, kAutoShot);
                    StartAutoShot(*p, *camel);
                    At(kAutoReadMs, [this]()
                    {
                        Player* him = StagedPlayer();
                        m_auto = him && AutoShotOn(*him);
                    });
                    return;
                }
                std::vector<int64> const ticks = TicksSince(m_rec, m_from, *camel, kPain);
                (k == 0 ? m_tickBefore : m_tickIn) = ticks.empty() ? -1 : ticks.front();
                if (k == 1)
                {
                    m_held = Both(*p);
                    p->Auras().RemoveAurasDueToSpellByCancel(kDeterrence);
                    m_after = Both(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const line = "ran=" + m_ran + ",left=" + m_left + ",shot=" + m_shot + ",melee=" +
                                         Word(m_melee) + ",auto=" + (m_auto ? "on" : "off") + ",tick=" +
                                         std::to_string(m_tickBefore) + "/" +
                                         std::to_string(m_tickIn) + ",held=" + m_held + ",after=" + m_after;
                bool const ok = line == "ran=yes/on,left=no/off,shot=pacified,melee=no,auto=off,tick=1000/700,"
                                        "held=67801+114406,after=none";
                std::string const detail = "Deterrence stops the attack and Auto Shot, refuses them and Arcane Shot, "
                                           "takes 30% off and its two other auras leave with it";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kArcane = 3044;
            static constexpr uint32 kDeterrence = 19263;
            static constexpr uint32 kReflect = 67801;
            static constexpr uint32 kReduction = 114406;
            static constexpr uint32 kPain = 589;
            static constexpr uint32 kAutoReadMs = 300;  ///< a refused Auto Shot goes off at the next update
            static constexpr size_t kSteps = 2;

            /// What the server's check answers to his own Arcane Shot at the Camel now.
            static std::string ShotResult(Player& p, Creature& camel)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kArcane);
                if (!info)
                {
                    return "nospell";
                }
                Spell* spell = new Spell(&p, info, false);
                spell->m_targets.setUnitTarget(&camel);
                SpellCastResult const result = spell->CheckCast(true);
                delete spell;
                return result == SPELL_FAILED_PACIFIED ? std::string("pacified") : RefusalName(result);
            }

            /// `<yes|no>/<on|off>`: whether his melee attack runs, and Auto Shot.
            static std::string Running(Player const& p, bool autoShot)
            {
                return std::string(Word(p.getVictim() != NULL)) + "/" + (autoShot ? "on" : "off");
            }

            /// The two auras that come with Deterrence, those he holds: `67801+114406`, one of them, or `none`.
            static std::string Both(Player const& p)
            {
                std::string held;
                for (uint32 spell : { kReflect, kReduction })
                {
                    if (p.Auras().HasAura(spell))
                    {
                        held += (held.empty() ? "" : "+") + std::to_string(spell);
                    }
                }
                return held.empty() ? "none" : held;
            }

            size_t m_from = 0;
            std::string m_ran = "unread";
            std::string m_left = "unread";
            std::string m_shot = "unread";
            std::string m_held = "unread";
            std::string m_after = "unread";
            bool m_melee = false;
            bool m_auto = false;
            int64 m_tickBefore = -1;
            int64 m_tickIn = -1;
        };

        /**
         * S2582 `hunter-feign`: the same hunter, the Camel in combat with him. One step: the Camel begins a 1.7 s
         * Shadow Bolt 686 at him, he feigns death after 1 s; his threat on the Camel and his combat are read right
         * after, the bolt's damage once it could have landed.
         *
         * `bolt=<hit|none>,threat=<n>,combat=<yes|no>`; `refused` for a bolt that did not start. OK
         * `bolt=none,threat=0,combat=no`; BUG `bolt=hit,threat=0,combat=no`.
         */
        class HunterFeign : public HunterProofScenario
        {
        public:
            HunterFeign() : HunterProofScenario("hunter-feign", 2582, "hunterFeign") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kFeign }; }

            std::vector<Step> Steps() const override { return { WaitRead(6000, 5500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 5384: 26 fields, fnv 5004de99
{ 5384, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 66 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (m_started)
                    {
                        m_bolt = DamagesSince(m_rec, m_from, *camel, kBolt).empty() ? "none" : "hit";
                    }
                    EnemyCastDone(*camel);
                    return;
                }
                camel->Combat().SetInCombatWith(p);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().GetThreatManager().addThreat(p, 500.0f);
                Force(*camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(*camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                m_started = EnemyStartsCast(*camel, *p, kBolt);
                if (!m_started)
                {
                    m_bolt = "refused";
                }
                ObjectGuid const caster = camel->GetObjectGuid();
                At(kFeignAtMs, [this, caster]() { FeignNow(caster); });
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                std::string const line = "bolt=" + m_bolt + ",threat=" + std::to_string(m_threat) + ",combat=" +
                                         m_combat;
                bool const ok = line == "bolt=none,threat=0,combat=no";
                std::string const detail = "Feign Death breaks the cast aimed at him and drops his threat and combat";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFeign = 5384;
            static constexpr uint32 kBolt = 686;
            static constexpr uint32 kFeignAtMs = 1000;
            static constexpr uint32 kAfterFeignMs = 200;
            static constexpr size_t kSteps = 1;

            void FeignNow(ObjectGuid caster)
            {
                Player* p = StagedPlayer();
                if (!p || Finished())
                {
                    return;
                }
                ReadyCast(*p, kFeign);
                p->CastSpell(p, kFeign, false);
                At(kAfterFeignMs, [this, caster]()
                {
                    Player* him = StagedPlayer();
                    Creature* foe = him ? him->GetMap()->GetAnyTypeCreature(caster) : NULL;
                    if (foe)
                    {
                        m_threat = int64(foe->Combat().GetThreatManager().getThreat(him));
                        m_combat = Word(him->IsInCombat());
                    }
                });
            }

            size_t m_from = 0;
            bool m_started = false;
            std::string m_bolt = "unread";
            std::string m_combat = "unread";
            int64 m_threat = -1;
        };
    }

    void RegisterHunterDeterrenceScenarios(Runner& r)
    {
        r.Register(new HunterDeterrence());
        r.Register(new HunterFeign());
    }
}
