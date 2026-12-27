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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueStealthBreak.cpp
 * @brief What breaks a rogue's stealth and who sees him: hits during Vanish (2855), Shadow Dance through Vanish (2856)
 * and stealth detection by a second rogue (2859).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2855 `rogue-vanish-held`: the Camel's Moonfire 8921 lands on him 0.5 s after Vanish, read 1 s after Vanish
         * and again at 3.3 s, before the next tick; then he vanishes anew and the Camel casts Faerie Fire 770.
         *
         * `hits=<direct damage lines of the Moonfire>,held=<11327 on him>,after=<1784|none>,faerie=<whether 11327
         * stayed on him through Faerie Fire>`.
         */
        class RogueVanishHeld : public RogueProofScenario
        {
        public:
            RogueVanishHeld() : RogueProofScenario("rogue-vanish-held", 2855, "rogueVanishHeld") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kHitAtMs), WaitRead(kAfterAtMs - kHitAtMs, kHeldReadMs), Wait(kHitAtMs), Wait(kHitAtMs),
                         WaitRead(kFaerieStepMs, kHeldReadMs) };
            }

            std::vector<uint32> KitSpells() const override { return { kStealth, kVanish }; }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1856: 72 fields, fnv 715488a6
{ 1856, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18461 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 11327 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18461: not in Spell.dbc
{ 18461, { { "absent", 1 } } },
// 11327: 72 fields, fnv 82124cb3
{ 11327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 770: 26 fields, fnv c80073e3
{ 770, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 91565 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91565: 49 fields, fnv f0db3011
{ 91565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                if (k == 1)
                {
                    m_hits = DamagesSince(m_rec, m_from, *camel, kMoonfire).size();
                    m_held = Holds(p, kVanishHidden) == 1;
                }
                else if (k == 2)
                {
                    m_after = Holds(p, kStealth) == 1;
                }
                else if (k == 4)
                {
                    m_faerie = Holds(p, kFaerieFireDebuff) != 1 ? "missed" : Word(Holds(p, kVanishHidden) == 1);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_vanished != 2)
                {
                    return "BUG(a step did not run or Vanish was refused)";
                }
                std::string const value = "hits=" + std::to_string(m_hits) + ",held=" + Word(m_held) +
                                          ",after=" + (m_after ? std::to_string(kStealth) : std::string("none")) +
                                          ",faerie=" + m_faerie;
                bool const ok = m_hits == 1 && m_held && m_after && m_faerie == "no";
                std::string const detail = "damage in Vanish leaves him hidden and Stealth follows; Faerie Fire "
                                           "uncovers him";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            void Act(uint32 k, Player& p, Creature& camel)
            {
                DropForced();
                if (k == 0 || k == 3)
                {
                    if (k == 3)
                    {
                        p.Auras().RemoveAurasDueToSpell(kMoonfire);
                    }
                    ReadyAgain(p, kVanish);
                    m_vanished += Strike(p, p, kVanish) == SPELL_CAST_OK && Holds(&p, kVanishHidden) == 1 ? 1 : 0;
                }
                else if (k == 1)
                {
                    m_from = m_rec.Packets().size();
                    CamelCasts(camel, p, kMoonfire);
                }
                else if (k == 4)
                {
                    CamelCasts(camel, p, kFaerieFire);
                }
            }

            /// `spell` cast by the Camel at him, triggered (it has no mana), a hit that is not resisted or critical.
            static void CamelCasts(Creature& camel, Player& p, uint32 spell)
            {
                Force(camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                camel.CastSpell(&p, spell, true);
            }

            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kFaerieFire = 770;
            static constexpr uint32 kFaerieFireDebuff = 91565;
            static constexpr uint32 kHitAtMs = 500;
            static constexpr uint32 kHeldReadMs = 500;
            static constexpr uint32 kAfterAtMs = 3000;     ///< the second wait's end: the next step reads at 3.3 s
            static constexpr uint32 kFaerieStepMs = 1000;
            static constexpr size_t kSteps = 5;

            size_t m_from = 0;
            size_t m_hits = 0;
            uint32 m_vanished = 0;
            bool m_held = false;
            bool m_after = false;
            std::string m_faerie = "unread";
        };

        /**
         * S2856 `rogue-vanish-dance`: Shadow Dance 51713, Vanish 2 s later, read 1 s after it; then his stealth
         * cancelled.
         *
         * `dance=<51713 on him>,hidden=<the stealth he holds>,form=<his form>,after=<his form without stealth>`.
         */
        class RogueVanishDance : public RogueProofScenario
        {
        public:
            RogueVanishDance() : RogueProofScenario("rogue-vanish-dance", 2856, "rogueVanishDance") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kVanishAtMs), WaitRead(kCancelAfterMs, kReadAfterMs), Wait(kCancelReadMs) };
            }

            std::vector<uint32> KitSpells() const override { return { kShadowDance, kStealth, kVanish }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1856: 72 fields, fnv 715488a6
{ 1856, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 18461 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 11327 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18461: not in Spell.dbc
{ 18461, { { "absent", 1 } } },
// 11327: 72 fields, fnv 82124cb3
{ 11327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 51713: 49 fields, fnv cab65f78
{ 51713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 275 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35323958527872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 36 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 13 }, { "eff2.EffectSpellClassMask.Flags", 1024 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        m_cast += Strike(*p, *p, kShadowDance) == SPELL_CAST_OK ? 1 : 0;
                    }
                    else if (k == 1)
                    {
                        ReadyAgain(*p, kVanish);
                        m_cast += Strike(*p, *p, kVanish) == SPELL_CAST_OK ? 1 : 0;
                    }
                    else
                    {
                        LeaveStealth(*p);
                    }
                    return;
                }
                if (k == 1)
                {
                    uint32 const hidden = Holds(p, kVanishHidden) ? kVanishHidden : Holds(p, kStealth) ? kStealth : 0;
                    m_value = std::string("dance=") + Word(Holds(p, kShadowDance) == 1) +
                              ",hidden=" + std::to_string(hidden) + ",form=" + std::to_string(uint32(FormOf(*p)));
                }
                else if (k == 2)
                {
                    m_value += ",after=" + std::to_string(uint32(FormOf(*p)));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || m_cast != 2)
                {
                    return "BUG(a step did not run or a cast was refused)";
                }
                bool const ok = m_value == "dance=yes,hidden=11327,form=30,after=13";
                std::string const detail = "Shadow Dance goes on through Vanish and shows again after it";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowDance = 51713;
            static constexpr uint32 kVanishAtMs = 2000;
            static constexpr uint32 kReadAfterMs = 1000;
            static constexpr uint32 kCancelAfterMs = 1500;
            static constexpr uint32 kCancelReadMs = 500;
            static constexpr size_t kSteps = 3;

            uint32 m_cast = 0;
            std::string m_value;
        };

        /**
         * S2859 `rogue-detection`: two level 85 rogues outside his group hold Detect Traps 2836 (stealth detection of
         * misc value 1) and face him from 12 and from 5 yards. He enters Stealth and each is asked whether he sees him.
         *
         * `far=<seen|hidden>,near=<seen|hidden>`.
         */
        class RogueDetection : public RogueProofScenario
        {
        public:
            RogueDetection() : RogueProofScenario("rogue-detection", 2859, "rogueDetection") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kStealth }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2836: 49 fields, fnv d939f9cd
{ 2836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 17 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 19 }, { "eff1.EffectBasePoints", 300 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                m_far = Viewer(p, kFarYards);
                m_near = Viewer(p, kNearYards);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    m_stealthed = EnterStealth(*p);
                }
                else if (m_far && m_near)
                {
                    m_value = std::string("far=") + Seen(*p, *m_far) + ",near=" + Seen(*p, *m_near);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_stealthed || m_value.empty())
                {
                    return "BUG(the step did not run, no viewer or no Stealth)";
                }
                bool const ok = m_value == "far=hidden,near=seen";
                std::string const detail = "Detect Traps adds nothing to the range at which a stealthed rogue is seen";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A level 85 orc rogue `yards` ahead of him, facing him, in no group, with Detect Traps on; NULL when the
            /// spawn or the passive failed.
            Player* Viewer(Player& p, float yards)
            {
                float const facing = p.Where().Facing();
                float const x = p.Where().X() + yards * std::cos(facing);
                float const y = p.Where().Y() + yards * std::sin(facing);
                Player* viewer = SpawnPlayer(x, y, Ground(x, y, p.Where().Z()),
                                             Geometry::Placement::NormalizeOrientation(facing + 3.14159265f),
                                             CLASS_ROGUE);
                if (!viewer)
                {
                    return NULL;
                }
                viewer->setFactionForRace(RACE_ORC);
                viewer->SetLevel(85);
                viewer->InitStatsForLevel(true);
                viewer->CastSpell(viewer, kDetectTraps, true);
                return viewer->Auras().HasAura(kDetectTraps) ? viewer : NULL;
            }

            /// Whether `viewer` sees `him`, by the rule that asks for detection.
            static char const* Seen(Player& him, Player const& viewer)
            {
                return him.IsVisibleForOrDetect(&viewer, &viewer, true) ? "seen" : "hidden";
            }

            static constexpr uint32 kDetectTraps = 2836;
            static constexpr float kFarYards = 12.0f;
            static constexpr float kNearYards = 5.0f;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            Player* m_far = NULL;
            Player* m_near = NULL;
            bool m_stealthed = false;
            std::string m_value;
        };
    }

    void RegisterRogueStealthBreakScenarios(Runner& r)
    {
        r.Register(new RogueVanishHeld());
        r.Register(new RogueVanishDance());
        r.Register(new RogueDetection());
    }
}
