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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockImpendingDoom.cpp
 * @brief Impending Doom's scenario: its third rank (85108) with Bane of Doom, Shadow Bolt and Metamorphosis known.
 * Order 1347.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1347 `warlock-impending-doom`: Impending Doom's third rank (85108, put on him by call as a passive aura during
         * step 1), Bane of Doom (603), Shadow Bolt (686) and Metamorphosis (47241) known. Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: the value of Bane of Doom's second effect (the chance, 20) read for the Camel, the talent put on
         *     him, the value read again (the talent's +30 on it: 50), Bane of Doom cast at the Camel; the step lasts 15.6 s,
         *     which holds the bane's first tick (15 s after the cast) and 0.6 s;
         *  2. at 15.9 s: the Ebon Imp the tick may have summoned looked for among his guardians and ended; Metamorphosis
         *     cast; the step lasts 2.0 s;
         *  3. to 5. at 17.9 s and every 4.0 s: Metamorphosis' cooldown read, Shadow Bolt cast at the Camel (3 s and its
         *     flight);
         *  6. at 29.9 s: the cooldown read; the step lasts 0.6 s.
         *
         * `impending-doom`: `impending-doom=chance=<the effect's value before the talent>/<with it>,imps=<Ebon Imps found
         * at step 2>,cuts=<Metamorphosis cooldown cuts of 10 s or more seen between the reads>/<Shadow Bolts cast>`. OK at
         * `chance=20/50` (the engine's modifier, the flat +30 of the talent's first effect on the second effect of Bane of
         * Doom; the value is read as the script reads it, with the effect's own value as its points) and the bane held:
         * a proof line on the master and the head. The Ebon Imp (20% a tick without the talent, 50% with it) and the cut
         * (15% a Shadow Bolt's hit, 15 s) are rolls, counted and not judged: the master has no row for the cut (0) and
         * rolls the imp at 20%.
         */
        class WarlockImpendingDoom : public WarlockProcScenario
        {
        public:
            WarlockImpendingDoom() : WarlockProcScenario("warlock-impending-doom", 1347, "impending-doom") {}

        protected:
            std::vector<uint32> Spells() const override { return { kBaneOfDoom, kShadowBolt, kMetamorphosis }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBaneMs), Wait(kFormMs), Wait(kBoltMs), Wait(kBoltMs), Wait(kBoltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const more = {
                    // 85108: 49 fields, fnv 0546bbe8
                    { 85108, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18662: 26 fields, fnv e7341601
                    { 18662, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 50675 }, { "eff0.EffectMiscValue_1", 3092 }, { "eff0.ImplicitTarget_0", 63 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47241: 72 fields, fnv 7283bd5c
                    { 47241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 142 }, { "eff1.EffectBasePoints", 600 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 70368744177664 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            /// Bane of Doom's second effect for `camel` as the script reads it: the effect's own value handed to the engine
            /// as its points, so that only the warlock's modifiers change it.
            static int64 ChanceOf(Player* p, Creature* camel)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kBaneOfDoom);
                if (!info)
                {
                    return -1;
                }
                int32 const own = info->CalculateSimpleValue(EFFECT_INDEX_1);
                return int64(p->Combat().CalculateSpellDamage(camel, info, EFFECT_INDEX_1, &own));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kBaneStep)
                {
                    reads["before"] = ChanceOf(p, camel);
                    PutAura(p, kImpendingDoomRank3);
                    reads["talent"] = Holds(p, kImpendingDoomRank3);
                    reads["after"] = ChanceOf(p, camel);
                    SpellEntry const* info = sSpellStore.LookupEntry(kBaneOfDoom);
                    reads["bare"] = info ? int64(p->Combat().CalculateSpellDamage(camel, info, EFFECT_INDEX_1)) : -1;
                    reads["cast"] = int64(CastAsHandler(p, kBaneOfDoom, camel, uint8(k + 1)));
                    reads["bane"] = Holds(camel, kBaneOfDoom);
                    m_rec.Note("the chance of his Bane of Doom: " + std::to_string(reads["before"]) + " without Impending Doom rank 3 (" + U(kImpendingDoomRank3) +
                               "), " + std::to_string(reads["after"]) + " with it (" + (reads["talent"] ? "held" : "not held") +
                               "); the engine's call with no points of its own answers " + std::to_string(reads["bare"]) + "; he casts Bane of Doom at the Camel: cast " +
                               U(uint32(reads["cast"])) + ", the Camel " + (reads["bane"] ? "holds" : "does not hold") + " it");
                    return;
                }
                if (k == kFormStep)
                {
                    Pet* imp = p->FindGuardianWithEntry(kEbonImp);
                    reads["imp"] = imp ? 1 : 0;
                    if (imp)
                    {
                        imp->Unsummon(PET_SAVE_AS_DELETED, p);
                    }
                    reads["cast"] = int64(CastAsHandler(p, kMetamorphosis, camel, uint8(k + 1)));
                    reads["form"] = p->GetShapeshiftForm() != FORM_NONE ? 1 : 0;
                    m_rec.Note(std::string("0.6 s after the bane's first tick: ") + (reads["imp"] ? "an Ebon Imp stands (ended)" : "no Ebon Imp") +
                               "; he casts Metamorphosis: cast " + U(uint32(reads["cast"])) + ", " + (reads["form"] ? "in a form" : "not in a form"));
                    return;
                }
                reads["delay"] = int64(p->GetSpellCooldownDelay(kMetamorphosis));
                m_rec.Note(std::string("Metamorphosis' cooldown ") + (reads["delay"] > 0 ? "runs" : "does not run"));
                if (k >= kFirstBolt && k < kEndStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kShadowBolt, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Bolt at the Camel: cast " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kBaneStep, "cast") == int64(kBaneOfDoom) && Kept(st, kBaneStep, "bane") == 1 && Kept(st, kBaneStep, "talent") == 1;

                int64 const before = Kept(st, kBaneStep, "before");
                int64 const after = Kept(st, kBaneStep, "after");

                // The cooldown cuts seen: a read 10 s or more below the one before it (the clock runs a second or two
                // between two reads, the cut is 15 s).
                uint32 cuts = 0;
                for (uint32 k = kFirstBolt + 1; k <= kEndStep; ++k)
                {
                    int64 const was = Kept(st, k - 1, "delay");
                    int64 const now = Kept(st, k, "delay");
                    if (was > 0 && now >= 0 && was - now >= kCutSeenSeconds)
                    {
                        ++cuts;
                    }
                }

                std::string const value = "impending-doom=chance=" + std::to_string(before) + "/" + std::to_string(after) + ",imps=" +
                                          std::to_string(Kept(st, kFormStep, "imp")) + ",cuts=" + U(cuts) + "/" + U(kBolts);
                bool const ok = ran && before == kBaseChance && after == kBaseChance + kRankThreeFlat;
                std::string const detail =
                    "Bane of Doom's chance to summon an Ebon Imp (its second effect, " + U(uint32(kBaseChance)) + ") is raised by Impending Doom rank 3 (" +
                    U(kImpendingDoomRank3) + ") by the flat " + U(uint32(kRankThreeFlat)) + " of its first effect, which reads the second effect of the bane by its class mask, to " +
                    U(uint32(kBaseChance + kRankThreeFlat)) + " as the script reads it; the summon (20%, 50% with the talent) and the cut of Metamorphosis' cooldown "
                    "(15% a Shadow Bolt hit, 15 s) are rolls, counted and not judged";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kMetamorphosis = 47241;
            static constexpr uint32 kImpendingDoomRank3 = 85108;  ///< the flat +30 on Bane of Doom's second effect, a 15% chance to cut Metamorphosis' cooldown by 15 s
            static constexpr uint32 kEbonImp = 50675;             ///< the creature Bane of Doom's summon (18662) makes
            static constexpr int64 kBaseChance = 20;              ///< Bane of Doom's second effect: "a $s2% chance to summon a Demon guardian"
            static constexpr int64 kRankThreeFlat = 30;           ///< Impending Doom rank 3's first effect
            static constexpr int64 kCutSeenSeconds = 10;
            static constexpr uint32 kBolts = 3;
            static constexpr uint32 kBaneMs = 15600;              ///< the bane's tick at 15 s and 0.6 s
            static constexpr uint32 kFormMs = 2000;
            static constexpr uint32 kBoltMs = 4000;               ///< Shadow Bolt's 3 s cast, its flight and a margin
            static constexpr uint32 kEndMs = 600;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kBaneStep = 0;
            static constexpr uint32 kFormStep = 1;
            static constexpr uint32 kFirstBolt = 2;
            static constexpr uint32 kEndStep = 5;
        };

        /**
         * S3020 `warlock-ebon-imp-health`: the Ebon Imp (50675) that Bane of Doom's summon (18662) makes, cast at the Camel by
         * call. A second later its maximum health and its least melee damage are read.
         *
         * `ebonimp`: `ebonimp=health=<maximum health>,damage=<the least melee damage, whole>`. OK when it has 50,000 health
         * or more (the level 85 stats of a guardian, 77,490 before its auras). The base has the template's 5 health (BUG).
         * Needs the world row of 50675.
         */
        class WarlockEbonImpHealth : public WarlockProcScenario
        {
        public:
            WarlockEbonImpHealth() : WarlockProcScenario("warlock-ebon-imp-health", 3020, "ebonimp") {}

        protected:
            std::vector<uint32> Spells() const override { return { kBaneOfDoom }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kSummonMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                // 18662: 26 fields, fnv e7341601
                prints.push_back({ 18662, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 50675 }, { "eff0.EffectMiscValue_1", 3092 }, { "eff0.ImplicitTarget_0", 63 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kImpSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == 0)
                {
                    p->CastSpell(camel, kSummonImp, true);
                    m_rec.Note("Bane of Doom's summon cast at the Camel by call");
                    return;
                }
                Pet* imp = p->FindGuardianWithEntry(kEbonImp);
                reads["health"] = imp ? int64(imp->GetMaxHealth()) : -1;
                reads["damage"] = imp ? int64(imp->GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE)) : -1;
                m_rec.Note(imp ? "the Ebon Imp's maximum health " + std::to_string(reads["health"]) : std::string("no Ebon Imp stands"));
                if (imp)
                {
                    imp->Unsummon(PET_SAVE_AS_DELETED, p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kImpSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kImpSteps)) + " wanted)";
                }
                int64 const health = Kept(st, 1, "health");
                std::string const value = "ebonimp=health=" + std::to_string(health) + ",damage=" + std::to_string(Kept(st, 1, "damage"));
                bool const ok = health >= kLeastHealth;
                std::string const detail = "the Ebon Imp (" + U(kEbonImp) + ") has a level 85 guardian's health";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kSummonImp = 18662;
            static constexpr uint32 kEbonImp = 50675;
            static constexpr int64 kLeastHealth = 50000;
            static constexpr uint32 kSummonMs = 1000;
            static constexpr size_t kImpSteps = 2;
        };
    }

    void RegisterWarlockImpendingDoomScenarios(Runner& r)
    {
        r.Register(new WarlockImpendingDoom());
        r.Register(new WarlockEbonImpHealth());
    }
}
