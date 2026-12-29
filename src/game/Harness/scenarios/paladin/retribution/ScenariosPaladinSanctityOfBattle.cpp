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
#include "Utilities/WorldClock.h"

#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSanctityOfBattle.cpp
 * @brief The scenario of Sanctity of Battle (2087): the cooldown of Crusader Strike and Divine Storm, which share one
 * category, shortened by his cast haste at the cast and not by haste of his swings alone, and a spell outside the
 * talent's mask left as it is.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2087 casts, puts on him or reaches beyond the base prints (the seals, the
        /// auras and what they trigger): Sanctity of Battle (25956), Crusader Strike (35395), Divine Storm (53385)
        /// with its heal trigger (54171) and its heal (54172), Judgement (20271) and the three it casts (Judgement of
        /// Truth 31804, of Righteousness 20187, of Justice and Insight 54158), the melee haste aura (Savagery 5515) and
        /// the cast haste aura (Spell Haste 44605), as prints.py writes them from the client data.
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
// 44605: 26 fields, fnv 203c7b77
{ 44605, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2087 `paladin-sanctity-of-battle`: a level 85 human paladin with no talents who holds Sanctity of Battle
         * (25956, put on him by call: a tier 3 talent, which the stage cannot learn; aura 347, 100 percent, on the
         * class mask of Crusader Strike and Divine Storm), taught Crusader Strike, Divine Storm and Judgement, a
         * two-hander (3.6 s) in his hands held to one damage, and a Camel three yards ahead. Six steps 2.5 s apart,
         * each acting at its start with his cooldowns of the spell it casts, its category's and the global cooldown
         * taken off first, his mana full and every roll made a plain hit; each cast is made as the cast handler makes
         * it, once, and the whole seconds his cooldown store holds for the spells it names are read at once, against
         * the clock second read before the cast (the store keeps whole seconds from the wall clock, which the stepped
         * harness does not run). The clock second is read again after the reads: when the two match, the cast stored
         * its cooldown in that second and the end less it is exact; when they differ the step reads INVALID, with no
         * second cast (a scenario never casts again until a value lands):
         *  - 1: no haste: Crusader Strike; its entry and Divine Storm's (the category 1264 both hold, 4500 ms: 4 s);
         *  - 2: the melee haste aura Savagery (5515: 20 percent) cast on him by call, the main hand's hasted attack
         *    time over its unhasted one read in hundredths (83) and his cast haste (100: untouched); Crusader Strike
         *    again; the same two entries (4 s); the melee haste taken off him after the read;
         *  - 3: the cast haste aura Spell Haste (44605, by call at 20 percent) on him, his cast haste
         *    (UNIT_MOD_CAST_HASTE) read in hundredths (83); Crusader Strike; the same two entries (4500 ms at 0.8333 is
         *    3750 ms: 3 s);
         *  - 4: the cast haste on him still: Divine Storm cast at himself, its entry and Crusader Strike's (3 s);
         *  - 5: Seal of Truth entered and Judgement (8000 ms, outside the talent's mask) cast with the haste on him:
         *    its entry (8 s); the haste taken off him after the read.
         * The 15595 client scales the cooldown it shows by the cast-haste field, not by the attack time; haste rating
         * and the raid's haste raise both.
         * No packet carries a cast's cooldown (the 4.3.4 client reckons its own: Spell::SendSpellCooldown stores the
         * end and sends nothing), so the store is the read: it never refuses a cast the client allows.
         *
         * `sanctityOfBattle`: `plain=<Crusader Strike>/<Divine Storm>,melee<hundredths>=<Crusader Strike>/<Divine
         * Storm>,cast<hundredths>=<Crusader Strike>/<Divine Storm>,ds=<Divine Storm>/<Crusader Strike>,
         * judgement=<seconds>`. OK at `plain=4/4,melee83=4/4,cast83=3/3,ds=3/3,judgement=8` (one line): his cast
         * haste shortens the cooldown of both spells and the category they share, haste of his swings alone does not,
         * and a spell outside the mask keeps its own. An engine that reads the attack time gives the two the other way
         * round: `plain=4/4,melee83=3/3,cast83=4/4,ds=4/4,judgement=8` (BUG). INVALID when a cast was refused,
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
                        p->Auras().RemoveAurasDueToSpell(kMeleeHasteAura);
                        p->Auras().RemoveAurasDueToSpell(kCastHasteAura);
                        PutAura(p, kSanctityOfBattle, p);
                        reads["talent"] = Holds(p, kSanctityOfBattle);
                        m_rec.Note(std::string("Sanctity of Battle put on him: ") +
                                   (reads["talent"] ? "held" : "not held"));
                        return;
                    case kPlainStep:
                        ReadHaste(*p, reads);
                        CastAndStore(*p, *camel, k, kCrusaderStrike, kCrusaderStrike, kDivineStorm, reads);
                        break;
                    case kMeleeStep:
                        MeleeHaste(*p, kMeleeHasteAura);
                        ReadHaste(*p, reads);
                        CastAndStore(*p, *camel, k, kCrusaderStrike, kCrusaderStrike, kDivineStorm, reads);
                        p->Auras().RemoveAurasDueToSpell(kMeleeHasteAura);
                        break;
                    case kCastStep:
                    {
                        int32 points = kCastHastePoints;
                        p->CastCustomSpell(p, kCastHasteAura, &points, NULL, NULL, true);
                        ReadHaste(*p, reads);
                        CastAndStore(*p, *camel, k, kCrusaderStrike, kCrusaderStrike, kDivineStorm, reads);
                        break;
                    }
                    case kStormStep:
                        ReadHaste(*p, reads);
                        CastAndStore(*p, *p, k, kDivineStorm, kDivineStorm, kCrusaderStrike, reads);
                        break;
                    case kControlStep:
                        ReadHaste(*p, reads);
                        SealsOff(*p);
                        reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                        CastAndStore(*p, *camel, k, kJudgement, kJudgement, kJudgement, reads);
                        p->Auras().RemoveAurasDueToSpell(kCastHasteAura);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k) + ": his main hand's attack time at " + U(uint32(reads["melee"])) +
                           " hundredths of its base, his cast haste at " + U(uint32(reads["cast haste"])) +
                           ", the cast " +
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
                                                Attempt{ kMeleeStep, kCrusaderStrike },
                                                Attempt{ kCastStep, kCrusaderStrike },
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
                int64 const melee = Kept(st, kMeleeStep, "melee");
                int64 const cast = Kept(st, kCastStep, "cast haste");
                if (melee != kHastedHundredths || cast != kHastedHundredths ||
                    Kept(st, kStormStep, "cast haste") != kHastedHundredths ||
                    Kept(st, kControlStep, "cast haste") != kHastedHundredths ||
                    Kept(st, kMeleeStep, "cast haste") != 100 ||
                    Kept(st, kPlainStep, "melee") != 100 || Kept(st, kPlainStep, "cast haste") != 100)
                {
                    return "INVALID(the haste did not hold: his attack time stood at " +
                           std::to_string(Kept(st, kPlainStep, "melee")) + " and " + std::to_string(melee) +
                           " hundredths of its base, his cast haste at " +
                           std::to_string(Kept(st, kPlainStep, "cast haste")) + ", " +
                           std::to_string(Kept(st, kMeleeStep, "cast haste")) + ", " + std::to_string(cast) + ", " +
                           std::to_string(Kept(st, kStormStep, "cast haste")) + " and " +
                           std::to_string(Kept(st, kControlStep, "cast haste")) + ")";
                }
                if (Kept(st, kPlainStep, "first") != kPlainSeconds || Kept(st, kPlainStep, "second") != kPlainSeconds)
                {
                    return "INVALID(the plain cooldowns are " + std::to_string(Kept(st, kPlainStep, "first")) + "/" +
                           std::to_string(Kept(st, kPlainStep, "second")) + " seconds, not the " +
                           U(uint32(kPlainSeconds)) + " the data gives)";
                }

                std::string const value =
                    "plain=" + Pair(st, kPlainStep) + ",melee" + std::to_string(melee) + "=" +
                    Pair(st, kMeleeStep) + ",cast" + std::to_string(cast) + "=" + Pair(st, kCastStep) +
                    ",ds=" + Pair(st, kStormStep) + ",judgement=" + std::to_string(Kept(st, kControlStep, "first"));
                bool const ok = Kept(st, kMeleeStep, "first") == kPlainSeconds &&
                                Kept(st, kMeleeStep, "second") == kPlainSeconds &&
                                Kept(st, kCastStep, "first") == kHastedSeconds &&
                                Kept(st, kCastStep, "second") == kHastedSeconds &&
                                Kept(st, kStormStep, "first") == kHastedSeconds &&
                                Kept(st, kStormStep, "second") == kHastedSeconds &&
                                Kept(st, kControlStep, "first") == kJudgementSeconds;
                std::string const detail =
                    "his cast haste (at " + std::to_string(cast) + " hundredths) shortens the cooldown of Crusader "
                    "Strike and Divine Storm and the category they share from 4500 ms to 3750 (stored as " +
                    U(uint32(kHastedSeconds)) + " s, from " + U(uint32(kPlainSeconds)) + "), haste of his swings alone "
                    "does not, and Judgement's 8 s stay as they are";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `<first>/<second>`: the two entries step `k` read.
            static std::string Pair(St const& st, uint32 k)
            {
                return std::to_string(Kept(st, k, "first")) + "/" + std::to_string(Kept(st, k, "second"));
            }

            /// His haste of both kinds, in hundredths (100 at none): the main hand's attack time over its unhasted one
            /// kept as `melee`, his cast-haste field as `cast haste`.
            static void ReadHaste(Player& p, std::map<std::string, int64>& reads)
            {
                reads["melee"] = MeleeHaste(p, 0);
                reads["cast haste"] = int64(std::lround(p.GetFloatValue(UNIT_MOD_CAST_HASTE) * 100.0f));
            }

            /// The whole seconds `p`'s store holds for `spell` against the clock second `at`; -1 when it holds none.
            static int64 StoredLeft(Player& p, uint32 spell, int64 atMs)
            {
                SpellCooldowns const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator held = stored.find(spell);
                return held == stored.end() ? -1 : (held->second.endMs - atMs) / 1000;
            }

            /// `spell` cast once at `at` as the cast handler takes it (its cooldown, its category's and the global
            /// cooldown off first), then the store's entries for `firstSpell` and `secondSpell` read against the clock
            /// second read before the cast, kept as `first` and `second`. The cast stores its cooldown with the
            /// `WorldClock::NowUnixMs()` it reads inside the cast (UnitCasting::AddSpellAndCategoryCooldowns): when the clock second
            /// read after the reads is the one read before the cast, that is the cast's own second and the end less it
            /// is the whole seconds stored, exactly; when it turned, both stay -2 (INVALID) and nothing is cast again.
            void CastAndStore(Player& p, Unit& at, uint32 k, uint32 spell, uint32 firstSpell, uint32 secondSpell,
                              std::map<std::string, int64>& reads)
            {
                reads["first"] = -2;
                reads["second"] = -2;
                ReadyCast(p, spell);
                ArmSealRolls(p);
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = CastAsHandler(&p, spell, &at, uint8(k + 1)) ? 1 : 0;
                int64 const first = StoredLeft(p, firstSpell, before);
                int64 const second = StoredLeft(p, secondSpell, before);
                int64 const after = WorldClock::NowUnixMs();
                p.Combat().AttackStop();
                if (before == after)
                {
                    reads["first"] = first;
                    reads["second"] = second;
                }
            }

            /// Sanctity of Battle (25956), the melee haste aura (Savagery 5515: aura 138, 20 percent for 8 s), the cast
            /// haste aura (Spell Haste 44605: aura 65, for 30 s, cast at 20 percent) and the spells whose cooldowns the
            /// scenario reads.
            static constexpr uint32 kSanctityOfBattle = 25956;
            static constexpr uint32 kMeleeHasteAura = 5515;
            static constexpr uint32 kCastHasteAura = 44605;
            static constexpr int32 kCastHastePoints = 20;
            /// What 20 percent of haste leaves of a time, in hundredths.
            static constexpr int64 kHastedHundredths = 83;
            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kDivineStorm = 53385;
            /// The whole seconds of Crusader Strike's and Divine Storm's 4500 ms plain and at 0.8333 (3750 ms), and
            /// Judgement's 8000 ms.
            static constexpr int64 kPlainSeconds = 4;
            static constexpr int64 kHastedSeconds = 3;
            static constexpr int64 kJudgementSeconds = 8;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kPlainStep = 1;
            static constexpr uint32 kMeleeStep = 2;
            static constexpr uint32 kCastStep = 3;
            static constexpr uint32 kStormStep = 4;
            static constexpr uint32 kControlStep = 5;
            static constexpr size_t kSteps = 6;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSanctityOfBattleScenarios(Runner& r)
    {
        r.Register(new PaladinSanctityOfBattle());
    }
}
