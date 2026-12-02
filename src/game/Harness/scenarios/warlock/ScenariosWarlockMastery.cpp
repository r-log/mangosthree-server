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

#include "StagedWarlockScenario.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockMastery.cpp
 * @brief The warlock's mastery scenarios, orders 1340 and 1341: the Felguard's done percent following the mastery of its
 * Demonology warlock while it stands, and the Doomguard's, which keeps the mastery it was summoned with. The file includes
 * no class header and calls no leaf of the class files, so it builds on master too: the mastery's coefficient, its class
 * points and its rating a point are typed below, each with its source.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which names
         * the Demonology tree as his primary one and so teaches Master Demonologist (77219), Demonic Knowledge (84740) and
         * Summon Felguard (30146); no other talent. The warlock's Mastery passive (86478, aura 318 MASTERY, 8 points) comes
         * from the trainer (87498), which the stage does not reach, so the scenarios teach it: the mastery is its 8 points
         * and the rating he is given by call. Master Demonologist's effect 0 adds its coefficient (2.3, an ADD_FLAT_MODIFIER of op 8, all effects) a point
         * of mastery to every spell of the warlock's class mask 0x4000000, which the demons' Tamed Pet Passives hold (30147
         * and the guardians' 96101: one effect for the physical school and one for the magic schools, or for every school,
         * at 0 base points), so the amount of such a passive on a pet is its owner's mastery times 2.3, cut to a whole
         * percent. The reads are the done percent of a unit (the sum of its MOD_DAMAGE_PERCENT_DONE auras that name a
         * school of the mask asked), and the steps are waits whose acts are in ReadOwn. No pet number and no guid is printed.
         */
        class WarlockMasteryScenario : public StagedWarlockScenario
        {
        public:
            WarlockMasteryScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994;  ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kSummonFelguard = 30146;        ///< Summon Felguard: a 6 s cast
            static constexpr uint32 kSummonDoomguard = 18540;       ///< Summon Doomguard: instant, 10 minutes of cooldown
            static constexpr uint32 kBaneOfDoom = 603;
            static constexpr uint32 kGuardianPassive = 96101;       ///< the Tamed Pet Passive of the Doomguard family (19), one effect of misc 127
            static constexpr uint32 kDoomguardEntry = 11859;
            static constexpr uint32 kPrecision = 13843;             ///< +6% spell hit, put on him by call so that no hit can miss
            static constexpr uint32 kMasteryPassive = 86478;        ///< the warlock's Mastery: aura 318 MASTERY, bp 8; learned from the trainer (87498), which the stage does not reach
            static constexpr int64 kClassMasteryPoints = 8;         ///< 86478's base points: his mastery with no rating

            static constexpr float kMasteryCoefficient = 2.3f;      ///< Master Demonologist 77219, effect 0: the coefficient of its modifier a point of mastery (the 4.3.4 client data)
            static constexpr int32 kMasteryRating = 1793;           ///< 10.0 mastery points at level 85: gtCombatRatings holds 179.28 rating a point (src/tests/MasteryAmountTest.cpp)

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kSummonFelguard, kMasteryPassive };
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// The done percent of `unit` in the schools of `schoolMask`: the sum of its MOD_DAMAGE_PERCENT_DONE auras that
            /// name one of them; -1 for no unit.
            static int64 DonePercent(Unit const* unit, uint32 schoolMask)
            {
                return unit ? int64(unit->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, schoolMask)) : -1;
            }

            /// His mastery in hundredths of a point, as PLAYER_MASTERY holds it.
            static int64 MasteryHundredths(Player const& p)
            {
                return int64(p.GetFloatValue(PLAYER_MASTERY) * 100.0f + 0.5f);
            }

            /// The done percent Master Demonologist gives a demon at his mastery now: its coefficient a point, cut to a whole
            /// percent as the aura's amount is.
            static int64 WantedPercent(Player const& p)
            {
                return int64(kMasteryCoefficient * p.GetFloatValue(PLAYER_MASTERY));
            }

            /// `values` joined by `/`.
            static std::string Slashed(std::vector<int64> const& values)
            {
                std::string out;
                for (size_t i = 0; i < values.size(); ++i)
                {
                    out += (i ? "/" : "") + std::to_string(values[i]);
                }
                return out;
            }

            /// The fingerprints of the spells his tree teaches, the one he casts and his Mastery passive: Demonic Embrace,
            /// Master Demonologist, Demonic Knowledge, Summon Felguard and Mastery.
            static std::vector<SpellPrint> TreePrints()
            {
                return {
                    // 18697: 26 fields, fnv 0281c27e
                    { 18697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77219: 72 fields, fnv 92134683
                    { 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 84740: 26 fields, fnv d34ef956
                    { 84740, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 36 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30146: 26 fields, fnv 3fecf82e
                    { 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86478: 26 fields, fnv d7de8265
                    { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1340 `warlock-mastery-follows`: a Demonology warlock's Felguard (Summon Felguard 30146, a 6 s cast) and his
         * mastery, which changes while the Felguard stands. The Felguard's Tamed Pet Passive (30147) holds one aura for the
         * physical school and one for the magic schools, both at 0 base points and the class mask Master Demonologist's
         * modifier reads, so each holds the warlock's mastery times 2.3; no other aura of the fixture's Felguard (its two
         * other family passives, the two passives every demon shares, the aura of 91702 and the six scaling passives) is of
         * MOD_DAMAGE_PERCENT_DONE, so the reads are that passive's alone. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Summon Felguard cast as the cast handler casts it (mana full); the step lasts 7.0 s;
         *  2. at 7.3 s, a second after the Felguard stood: the reads, then 1793 mastery rating added by call
         *     (Player::ApplyRatingMod, which reckons his mastery again); the step lasts 1.2 s, a pet update;
         *  3. at 8.5 s: the reads again, then the rating taken off by call; the step lasts 1.2 s;
         *  4. at 9.7 s: the reads again, then the Felguard ended (EndSummonedDemon); the step lasts 0.5 s.
         * Each read is his mastery in hundredths of a point, the done percent it gives (2.3 a point, whole), and the
         * Felguard's done percent for the physical school (the sum of its MOD_DAMAGE_PERCENT_DONE auras that name it) and
         * for the fire school (those of the magic schools).
         *
         * `mastery-follows`: `mastery-follows=points=<hundredths at the three reads>,want=<the percent at the three
         * reads>,physical=<the Felguard's at the three reads>,fire=<the same for fire>`. OK when the Felguard stood and the
         * three reads hold the wanted percent: 8 points at the first (18), 18 at the second (41, 18.0 times 2.3 cut) and 8
         * again at the third. The master keeps the amount the Felguard was summoned with, 18 at all three (BUG).
         */
        class WarlockMasteryFollows : public WarlockMasteryScenario
        {
        public:
            WarlockMasteryFollows() : WarlockMasteryScenario("warlock-mastery-follows", 1340, "mastery-follows") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kReadMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                AppendDemonPrints(prints, DEMON_FELGUARD);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonFelguard, p, uint8(k + 1)));
                    m_rec.Note("his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point; he casts Summon Felguard: spell " +
                               U(uint32(reads["cast"])));
                    return;
                }

                Pet* felguard = p->GetPet();
                reads["stands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                reads["points"] = MasteryHundredths(*p);
                reads["want"] = WantedPercent(*p);
                reads["physical"] = DonePercent(felguard, SPELL_SCHOOL_MASK_NORMAL);
                reads["fire"] = DonePercent(felguard, SPELL_SCHOOL_MASK_FIRE);
                m_rec.Note(std::string("the Felguard ") + (reads["stands"] ? "stands" : "is not his demon") + "; his mastery " + std::to_string(reads["points"]) +
                           " hundredths of a point wants " + std::to_string(reads["want"]) + "%; its done percent: physical " + std::to_string(reads["physical"]) +
                           ", fire " + std::to_string(reads["fire"]));
                if (k == kFirstReadStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                    m_rec.Note(U(uint32(kMasteryRating)) + " mastery rating added by call: his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point");
                }
                else if (k == kRaisedReadStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                    m_rec.Note(U(uint32(kMasteryRating)) + " mastery rating taken off by call: his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point");
                }
                else
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ok = ok && Kept(st, k, "ran") == 1;
                }
                ok = ok && Kept(st, kSummonStep, "cast") == int64(kSummonFelguard);

                std::vector<int64> points, want, physical, fire;
                for (uint32 k = kFirstReadStep; k <= kLoweredReadStep; ++k)
                {
                    points.push_back(Kept(st, k, "points"));
                    want.push_back(Kept(st, k, "want"));
                    physical.push_back(Kept(st, k, "physical"));
                    fire.push_back(Kept(st, k, "fire"));
                    ok = ok && Kept(st, k, "stands") == 1 && physical.back() == want.back() && fire.back() == want.back();
                }
                // the first read is the Mastery passive's 8 points; the rating changes what the demon should hold, and taking
                // it off gives the first amount back
                ok = ok && points[0] == kClassMasteryPoints * 100 && want[1] > want[0] && want[2] == want[0];

                std::string const value = "mastery-follows=points=" + Slashed(points) + ",want=" + Slashed(want) + ",physical=" + Slashed(physical) +
                                          ",fire=" + Slashed(fire);
                std::string const detail =
                    "the Felguard's Tamed Pet Passive (30147) holds the warlock's mastery times Master Demonologist's 2.3 for the physical school and the "
                    "magic schools and follows it as the rating comes and goes, at the Felguard's next update; the master keeps the amount it was summoned with";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonMs = 7000;
            static constexpr uint32 kReadMs = 1200;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kFirstReadStep = 1;
            static constexpr uint32 kRaisedReadStep = 2;
            static constexpr uint32 kLoweredReadStep = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1341 `warlock-guardian-mastery`: the warlock of 1340 with his Felguard out, a Bane of Doom (603) on the Camel
         * ten yards ahead and Summon Doomguard (18540, the stage of 1323), the Doomguard's Tamed Pet Passive (96101: one
         * effect of MOD_DAMAGE_PERCENT_DONE for every school, 0 base points, the class mask Master Demonologist reads) and
         * his mastery, which changes after the Doomguard stands. A guardian is no demon the pet's own re-read reaches, so
         * the Doomguard keeps the amount it was made with, while the Felguard follows. Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: Summon Felguard cast as the cast handler casts it (mana full); the step lasts 7.0 s;
         *  2. at 7.3 s: his Bane of Doom on the Camel (a triggered cast), then Summon Doomguard (mana full); the step lasts
         *     1.2 s, so that the Doomguard has had its first updates;
         *  3. at 8.5 s: the reads, then 1793 mastery rating added by call; the step lasts 1.2 s, a pet update;
         *  4. at 9.7 s: the reads again, the rating taken off by call, the Doomguard and the Felguard ended; the step lasts
         *     0.5 s.
         * Each read is his mastery in hundredths of a point, the done percent it gives (2.3 a point, whole), whether the
         * Doomguard stands and holds 96101, the Doomguard's done percent for every school and the Felguard's for the
         * physical school.
         *
         * `guardian-mastery`: `guardian-mastery=doomguard=<stands>/<holds 96101>/<its percent> at the first read,
         * <the same at the second>,want=<the wanted percent at the two reads>,felguard=<its physical percent at the two
         * reads>`. OK when the Doomguard stands and holds 96101 at both reads with the percent the first read wants (18)
         * at both, the first being its snapshot, while the Felguard holds 18 and then 41. The master gives the Doomguard no
         * passive (stands/0/0 twice) and keeps the Felguard at 18 (BUG).
         */
        class WarlockGuardianMastery : public WarlockMasteryScenario
        {
        public:
            WarlockGuardianMastery() : WarlockMasteryScenario("warlock-guardian-mastery", 1341, "guardian-mastery") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonFelguard, kSummonDoomguard, kBaneOfDoom, kMasteryPassive }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStandMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const own = {
                    // 18540: 26 fields, fnv 813665b7
                    { 18540, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectTriggerSpell", 60478 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60478: 26 fields, fnv c963618d
                    { 60478, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11859 }, { "eff0.EffectMiscValue_1", 61 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 603: 49 fields, fnv 410f86f8
                    { 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85692: 26 fields, fnv ef715569
                    { 85692, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067748164 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 96101: 26 fields, fnv 77705199
                    { 96101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                AppendDemonPrints(prints, DEMON_FELGUARD);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonFelguard, p, uint8(k + 1)));
                    m_rec.Note("he casts Summon Felguard: spell " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kStandStep)
                {
                    if (!camel)
                    {
                        m_rec.Note("the Camel is not staged");
                        return;
                    }
                    p->CastSpell(camel, kBaneOfDoom, true);
                    reads["doom"] = camel->GetSpellAuraHolder(kBaneOfDoom, p->GetObjectGuid()) ? 1 : 0;
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonDoomguard, p, uint8(k + 1)));
                    m_rec.Note(std::string("his Bane of Doom on the Camel: ") + (reads["doom"] ? "held" : "not held") + "; he casts Summon Doomguard: spell " +
                               U(uint32(reads["cast"])));
                    return;
                }

                Pet* felguard = p->GetPet();
                Pet* doomguard = p->FindGuardianWithEntry(kDoomguardEntry);
                reads["felguardStands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                reads["stands"] = doomguard ? 1 : 0;
                reads["holds"] = Holds(doomguard, kGuardianPassive);
                reads["points"] = MasteryHundredths(*p);
                reads["want"] = WantedPercent(*p);
                reads["doomguard"] = DonePercent(doomguard, SPELL_SCHOOL_MASK_ALL);
                reads["felguard"] = DonePercent(felguard, SPELL_SCHOOL_MASK_NORMAL);
                m_rec.Note(std::string("the Doomguard ") + (reads["stands"] ? "stands" : "is not there") + " and " + (reads["holds"] ? "holds " : "does not hold ") +
                           U(kGuardianPassive) + "; his mastery " + std::to_string(reads["points"]) + " hundredths of a point wants " +
                           std::to_string(reads["want"]) + "%; the Doomguard's done percent " + std::to_string(reads["doomguard"]) +
                           ", the Felguard's physical " + std::to_string(reads["felguard"]));
                if (k == kFirstReadStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                    m_rec.Note(U(uint32(kMasteryRating)) + " mastery rating added by call: his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point");
                }
                else
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                    uint32 ended = 0;
                    while (ended < kMaxEnded)
                    {
                        Pet* guardian = p->FindGuardianWithEntry(kDoomguardEntry);
                        if (!guardian)
                        {
                            break;
                        }
                        guardian->Unsummon(PET_SAVE_AS_DELETED, p);
                        ++ended;
                    }
                    EndSummonedDemon(p);
                    m_rec.Note(U(ended) + " Doomguards and the Felguard ended; the rating taken off by call");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ok = ok && Kept(st, k, "ran") == 1;
                }
                ok = ok && Kept(st, kSummonStep, "cast") == int64(kSummonFelguard) && Kept(st, kStandStep, "doom") == 1 &&
                     Kept(st, kStandStep, "cast") == int64(kSummonDoomguard);

                // the Doomguard's read at each of the two reads: stands/holds/percent
                std::string doomguard;
                std::vector<int64> want, felguard;
                for (uint32 k = kFirstReadStep; k <= kRaisedReadStep; ++k)
                {
                    doomguard += (k == kFirstReadStep ? "" : ",") + std::to_string(Kept(st, k, "stands")) + "/" + std::to_string(Kept(st, k, "holds")) + "/" +
                                 std::to_string(Kept(st, k, "doomguard"));
                    want.push_back(Kept(st, k, "want"));
                    felguard.push_back(Kept(st, k, "felguard"));
                    ok = ok && Kept(st, k, "felguardStands") == 1 && Kept(st, k, "stands") == 1 && Kept(st, k, "holds") == 1;
                }
                // the first read is the Mastery passive's 8 points; the Doomguard keeps the amount it was made with, the first
                // read's wanted percent; the Felguard follows
                ok = ok && Kept(st, kFirstReadStep, "points") == kClassMasteryPoints * 100 && want[1] > want[0] && Kept(st, kFirstReadStep, "doomguard") == want[0] && Kept(st, kRaisedReadStep, "doomguard") == want[0] &&
                     felguard[0] == want[0] && felguard[1] == want[1];

                std::string const value = "guardian-mastery=doomguard=" + doomguard + ",want=" + Slashed(want) + ",felguard=" + Slashed(felguard);
                std::string const detail =
                    "the Doomguard (11859) carries the Tamed Pet Passive of its family (" + U(kGuardianPassive) + ") with the warlock's mastery of the moment "
                    "it was summoned, times Master Demonologist's 2.3, and keeps it while his mastery changes, which the Felguard's follows; the master gives "
                    "the Doomguard no passive";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonMs = 7000;
            static constexpr uint32 kStandMs = 1200;
            static constexpr uint32 kReadMs = 1200;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kStandStep = 1;
            static constexpr uint32 kFirstReadStep = 2;
            static constexpr uint32 kRaisedReadStep = 3;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kMaxEnded = 10;             ///< the most Doomguards the end looks for
        };
    }

    void RegisterWarlockMasteryScenarios(Runner& r)
    {
        r.Register(new WarlockMasteryFollows());
        r.Register(new WarlockGuardianMastery());
    }
}
