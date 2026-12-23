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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSanctityOfBattle.cpp
 * @brief The scenario of Sanctity of Battle (2087): the cooldown of Crusader Strike and Divine Storm, which share one
 * category, shortened by his melee haste at the cast, and a spell outside the talent's mask left as it is.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2087 casts, puts on him or reaches beyond the base prints (the seals, the
        /// auras and what they trigger): Sanctity of Battle (25956), Crusader Strike (35395), Divine Storm (53385)
        /// with its heal trigger (54171) and its heal (54172), Judgement (20271) and the three it casts (Judgement of
        /// Truth 31804, of Righteousness 20187, of Justice and Insight 54158) and the haste aura (Savagery 5515), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& SanctityOfBattlePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 25956: 26 fields, fnv 66d83f44
{ 25956, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 347 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 703687441776640 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53385: 72 fields, fnv cd0267ed
{ 53385, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 54171: 26 fields, fnv 11bb939b
{ 54171, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54172: 26 fields, fnv 48f02662
{ 54172, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5515: 26 fields, fnv fe1564f7
{ 5515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2087 `paladin-sanctity-of-battle`: a level 85 human paladin with no talents who holds Sanctity of Battle
         * (25956, put on him by call: a tier 3 talent, which the stage cannot learn; aura 347, 100 percent, on the
         * class mask of Crusader Strike and Divine Storm), taught Crusader Strike, Divine Storm and Judgement, a
         * two-hander (3.6 s) in his hands held to one damage, and a Camel three yards ahead. Five steps 2.5 s apart,
         * each acting at its start with his cooldowns of the spell it casts, its category's and the global cooldown
         * taken off first, his mana full and every roll made a plain hit; each cast is made as the cast handler makes
         * it, once, and the whole seconds his cooldown store holds for the spells it names are read at once, against
         * the clock second read before the cast (the store keeps whole seconds from the wall clock, which the stepped
         * harness does not run). The clock second is read again after the reads: when the two match, the cast stored
         * its cooldown in that second and the end less it is exact; when they differ the step reads INVALID, with no
         * second cast (a scenario never casts again until a value lands):
         *  - 1: no haste: Crusader Strike; its entry and Divine Storm's (the category 1264 both hold, 4500 ms: 4 s);
         *  - 2: the melee haste aura Savagery (5515: 20 percent) cast on him by call, the main hand's hasted attack
         *    time over its unhasted one read in hundredths (83); Crusader Strike again; the same two entries (4500 ms
         *    at 0.83 is 3749 ms, the float ratio the engine truncates: 3 s);
         *  - 3: the haste on him still: Divine Storm cast at himself, its entry and Crusader Strike's (3 s);
         *  - 4: Seal of Truth entered and Judgement (8000 ms, outside the talent's mask) cast with the haste on him:
         *    its entry (8 s); the haste taken off him after the read.
         * No packet carries a cast's cooldown (the 4.3.4 client reckons its own: Spell::SendSpellCooldown stores the
         * end and sends nothing), so the store is the read: it never refuses a cast the client allows.
         *
         * `sanctityOfBattle`: `plain=<Crusader Strike>/<Divine Storm>,haste(<hundredths>)=<Crusader Strike>/<Divine
         * Storm>,ds=<Divine Storm>/<Crusader Strike>,judgement=<seconds>`. OK at
         * `plain=4/4,haste(83)=3/3,ds=3/3,judgement=8` (one line): his haste shortens the cooldown of both spells and
         * the category they share, and not a spell outside the mask. At the W3 master (aura 347 has no handler) the
         * haste changes nothing: `plain=4/4,haste(83)=4/4,ds=4/4,judgement=8` (BUG). INVALID when a cast was refused,
         * the clock second turned during a cast (a rare step: the run is read again), the haste did not hold or the
         * plain cooldowns are not the 4 s the data gives.
         */
        class PaladinSanctityOfBattle : public PaladinSealScenario
        {
        public:
            PaladinSanctityOfBattle()
                : PaladinSealScenario("paladin-sanctity-of-battle", 2087, "sanctityOfBattle") {}

        protected:
            /// Crusader Strike, Divine Storm and Judgement: his stage teaches them.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kDivineStorm, kJudgement }; }

            /// Divine Storm's heal reaches his party; he has none, and a plan allows what it does not require.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SanctityOfBattlePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read, 300 ms after it: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                std::vector<Creature*> camels(1, camel);
                camel->SetMaxHealth(kCamelHealth);
                CamelPack(*p, camels, 1, kReachYards);
                HoldWeaponDamage(*p);
                SetHolyPower(*p, 0);
                switch (k)
                {
                    case kSetupStep:
                        SealsOff(*p);
                        p->Auras().RemoveAurasDueToSpell(kHasteAura);
                        PutAura(p, kSanctityOfBattle, p);
                        reads["talent"] = Holds(p, kSanctityOfBattle);
                        m_rec.Note(std::string("Sanctity of Battle put on him: ") +
                                   (reads["talent"] ? "held" : "not held"));
                        return;
                    case kPlainStep:
                        reads["haste"] = MeleeHaste(*p, 0);
                        CastAndStore(*p, *camel, k, kCrusaderStrike, kCrusaderStrike, kDivineStorm, reads);
                        break;
                    case kHasteStep:
                        reads["haste"] = MeleeHaste(*p, kHasteAura);
                        CastAndStore(*p, *camel, k, kCrusaderStrike, kCrusaderStrike, kDivineStorm, reads);
                        break;
                    case kStormStep:
                        reads["haste"] = MeleeHaste(*p, 0);
                        CastAndStore(*p, *p, k, kDivineStorm, kDivineStorm, kCrusaderStrike, reads);
                        break;
                    case kControlStep:
                        reads["haste"] = MeleeHaste(*p, 0);
                        SealsOff(*p);
                        reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                        CastAndStore(*p, *camel, k, kJudgement, kJudgement, kJudgement, reads);
                        p->Auras().RemoveAurasDueToSpell(kHasteAura);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k) + ": his main hand's attack time at " + U(uint32(reads["haste"])) +
                           " hundredths of its base, the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "talent") != 1 || Kept(st, kControlStep, "seal") != 1)
                {
                    return "INVALID(his two-hander, Sanctity of Battle or Seal of Truth did not hold; the notes name "
                           "which)";
                }
                struct Attempt
                {
                    uint32 step;
                    uint32 spell;
                };
                for (Attempt const& attempt : { Attempt{ kPlainStep, kCrusaderStrike },
                                                Attempt{ kHasteStep, kCrusaderStrike },
                                                Attempt{ kStormStep, kDivineStorm },
                                                Attempt{ kControlStep, kJudgement } })
                {
                    if (Kept(st, attempt.step, "cast") == 0 ||
                        CastFailedResult(attempt.step, attempt.spell) != -1)
                    {
                        return "INVALID(the cast of step " + U(attempt.step) + " was refused: the spellbook or " +
                               RefusalName(CastFailedResult(attempt.step, attempt.spell)) + ")";
                    }
                    if (Kept(st, attempt.step, "first") == -2 || Kept(st, attempt.step, "second") == -2)
                    {
                        return "INVALID(the clock second turned during the cast of step " + U(attempt.step) + ")";
                    }
                    if (Kept(st, attempt.step, "first") == -1 || Kept(st, attempt.step, "second") == -1)
                    {
                        return "INVALID(his store held no cooldown after the cast of step " + U(attempt.step) + ")";
                    }
                }
                int64 const ratio = Kept(st, kHasteStep, "haste");
                if (ratio <= 0 || ratio >= 100 || Kept(st, kPlainStep, "haste") != 100)
                {
                    return "INVALID(the haste did not hold: his attack time stood at " +
                           std::to_string(Kept(st, kPlainStep, "haste")) + " and " + std::to_string(ratio) +
                           " hundredths of its base)";
                }
                if (Kept(st, kPlainStep, "first") != kPlainSeconds || Kept(st, kPlainStep, "second") != kPlainSeconds)
                {
                    return "INVALID(the plain cooldowns are " + std::to_string(Kept(st, kPlainStep, "first")) + "/" +
                           std::to_string(Kept(st, kPlainStep, "second")) + " seconds, not the " +
                           U(uint32(kPlainSeconds)) + " the data gives)";
                }

                std::string const value =
                    "plain=" + Pair(st, kPlainStep) + ",haste(" + std::to_string(ratio) + ")=" + Pair(st, kHasteStep) +
                    ",ds=" + Pair(st, kStormStep) + ",judgement=" + std::to_string(Kept(st, kControlStep, "first"));
                bool const ok = Kept(st, kHasteStep, "first") == kHastedSeconds &&
                                Kept(st, kHasteStep, "second") == kHastedSeconds &&
                                Kept(st, kStormStep, "first") == kHastedSeconds &&
                                Kept(st, kStormStep, "second") == kHastedSeconds &&
                                Kept(st, kControlStep, "first") == kJudgementSeconds;
                std::string const detail =
                    "his melee haste (his attack time at " + std::to_string(ratio) + " hundredths) shortens the "
                    "cooldown of Crusader Strike and Divine Storm and the category they share from 4500 ms to 3749 "
                    "(stored as " + U(uint32(kHastedSeconds)) + " s, from " + U(uint32(kPlainSeconds)) + "), and "
                    "leaves Judgement's 8 s as it is";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `<first>/<second>`: the two entries step `k` read.
            static std::string Pair(St const& st, uint32 k)
            {
                return std::to_string(Kept(st, k, "first")) + "/" + std::to_string(Kept(st, k, "second"));
            }

            /// The whole seconds `p`'s store holds for `spell` against the clock second `at`; -1 when it holds none.
            static int64 StoredLeft(Player& p, uint32 spell, time_t at)
            {
                SpellCooldowns const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator held = stored.find(spell);
                return held == stored.end() ? -1 : int64(held->second.end) - int64(at);
            }

            /// `spell` cast once at `at` as the cast handler takes it (its cooldown, its category's and the global
            /// cooldown off first), then the store's entries for `firstSpell` and `secondSpell` read against the clock
            /// second read before the cast, kept as `first` and `second`. The cast stores its cooldown with the
            /// `time(NULL)` it reads inside the cast (UnitCasting::AddSpellAndCategoryCooldowns): when the clock second
            /// read after the reads is the one read before the cast, that is the cast's own second and the end less it
            /// is the whole seconds stored, exactly; when it turned, both stay -2 (INVALID) and nothing is cast again.
            void CastAndStore(Player& p, Unit& at, uint32 k, uint32 spell, uint32 firstSpell, uint32 secondSpell,
                              std::map<std::string, int64>& reads)
            {
                reads["first"] = -2;
                reads["second"] = -2;
                ReadyCast(p, spell);
                ArmSealRolls(p);
                time_t const before = time(NULL);
                reads["cast"] = CastAsHandler(&p, spell, &at, uint8(k + 1)) ? 1 : 0;
                int64 const first = StoredLeft(p, firstSpell, before);
                int64 const second = StoredLeft(p, secondSpell, before);
                time_t const after = time(NULL);
                p.Combat().AttackStop();
                if (before == after)
                {
                    reads["first"] = first;
                    reads["second"] = second;
                }
            }

            /// Sanctity of Battle (25956), the melee haste aura (Savagery 5515: aura 138, 20 percent for 8 s) and the
            /// spells whose cooldowns the scenario reads.
            static constexpr uint32 kSanctityOfBattle = 25956;
            static constexpr uint32 kHasteAura = 5515;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kDivineStorm = 53385;
            /// The whole seconds of Crusader Strike's and Divine Storm's 4500 ms plain and at 0.83 (3749 ms), and
            /// Judgement's 8000 ms.
            static constexpr int64 kPlainSeconds = 4;
            static constexpr int64 kHastedSeconds = 3;
            static constexpr int64 kJudgementSeconds = 8;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kPlainStep = 1;
            static constexpr uint32 kHasteStep = 2;
            static constexpr uint32 kStormStep = 3;
            static constexpr uint32 kControlStep = 4;
            static constexpr size_t kSteps = 5;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSanctityOfBattleScenarios(Runner& r)
    {
        r.Register(new PaladinSanctityOfBattle());
    }
}
