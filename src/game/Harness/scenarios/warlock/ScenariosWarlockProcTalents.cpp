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
#include "Creature.h"
#include "Pet.h"
#include "Player.h"
#include "spells/auras/SpellAuras.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockProcTalents.cpp
 * @brief The warlock's proc talents, orders 1346 to 1348: Molten Core's buff and its three charges (one Incinerate each),
 * Impending Doom's chance for Bane of Doom's Ebon Imp and its cut of Metamorphosis' cooldown, and Mana Feed's mana for the
 * warlock when his Felguard's Legion Strike crits. The file includes no class header and calls no leaf of the class files, so
 * it builds on master too: the four-fold of the Felguard and the Felhunter (the patch notes of 4.1.0) and Impending Doom's
 * +30 are typed below, each with its source. The rolls (Molten Core's proc on Immolate, Impending Doom's cut and the Ebon
 * Imp's summon) are counted and never judged: WarlockProcTalentsTest.cpp pins the gates.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which names
         * the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and Summon
         * Felguard, as in 1340), with Precision (13843, put on him by call, so that no hit can miss). The talents beyond the
         * first tier the staging reaches are put on him by call as the passive auras of their rank spells. Each scenario's
         * steps are waits whose acts are in ReadOwn.
         */
        class WarlockProcScenario : public StagedWarlockScenario
        {
        public:
            WarlockProcScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss
            static constexpr int32 kTenMinutesMs = 600000;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call: " + (p.HasAura(kPrecision) ? "held" : "not held"));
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

            /// The charges of `unit`'s holder of `spell`; 0 when it holds none.
            static int64 ChargesOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraCharges()) : 0;
            }

            /// The time `unit`'s holder of `spell` has left, in milliseconds, to the nearest 100; -1 when it holds none.
            static int64 LeftOf(Unit const* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->GetSpellAuraHolder(spell) : NULL;
                return holder ? (int64(holder->GetAuraDuration()) + 50) / 100 * 100 : -1;
            }

            /// The aura of `spell` put on `unit` as PutAura puts it, but with `points` for its first effect in place of the
            /// spell's own, for `durationMs`, ready as a cast leaves it so that its effects run: a call with the points a
            /// cast would hand the engine. `caster` is the holder's caster; `unit` itself when NULL.
            static void PutAuraAt(Unit* unit, uint32 spell, int32 points, int32 durationMs, Unit* caster = NULL)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return;
                }
                SpellAuraHolder* holder = CreateSpellAuraHolder(info, unit, caster ? caster : unit);
                for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    SpellEffectEntry const* effect = info->GetSpellEffect(SpellEffectIndex(i));
                    if (effect && effect->Effect == SPELL_EFFECT_APPLY_AURA)
                    {
                        int32 amount = points;
                        holder->AddAura(CreateAura(info, SpellEffectIndex(i), &amount, holder, unit, caster), SpellEffectIndex(i));
                    }
                }
                if (unit->AddSpellAuraHolder(holder))
                {
                    holder->SetAuraMaxDuration(durationMs);
                    holder->SetAuraDuration(durationMs);
                    holder->SetState(SPELLAURAHOLDER_STATE_READY);
                }
            }

            /// The fingerprints of the staging set: Demonic Embrace, Master Demonologist, the Demonology passive and Summon
            /// Felguard, which his tree teaches, and Precision.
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
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1346 `warlock-molten-core-charges`: Molten Core's third rank (47247, put on him by call as a passive aura: its
         * proc row is the world's of 22.16.027, the Immolate's mask) and its buff (71165, put on him by call with the
         * three charges the data gives it); Incinerate (29722) and Immolate (348) known. Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: the buff's charges read (3), Incinerate cast at the Camel; the step lasts 3.0 s;
         *  2. at 3.3 s: the charges read (2), Incinerate; 3.0 s;
         *  3. at 6.3 s: the charges read (1), Incinerate; 3.0 s;
         *  4. at 9.3 s: the buff read (gone after the third Incinerate's cast end), Immolate cast at the Camel (2 s) and
         *     0.6 s; the step lasts 2.6 s;
         *  5. to 9. at 11.9 s and every 3.0 s: the buff read 0.6 s after the Immolate's hit and each of its first four
         *     ticks (every 3 s);
         *  10. at 26.9 s: the buff read 0.6 s after its fifth tick, the second Immolate cast (it has ended); 2.6 s;
         *  11. to 15. at 29.5 s and every 3.0 s: the buff read as in 5. to 9.;
         *  16. at 44.5 s: the buff read after the second Immolate's fifth tick; the step lasts 0.6 s.
         *
         * `molten-core`: `molten-core=charges=<read before each Incinerate>/<after the third's cast end>,cast=<the cast
         * time SMSG_SPELL_START told for each, joined by />,procs=<the buff's appearances>/<the 12 events that rolled>`. OK
         * at `charges=3/2/1/0` (one charge goes at the cast end of each Incinerate, the three casts and no more, and the
         * buff is gone after the third) and each cast time 1750 (Incinerate's 2500 at the buff's -30%, rank 3, effect 2:
         * the buff's modifiers apply to a cast before its charge goes), the world's rows making the master and the head
         * agree: a proof line of the world's rows and of the engine's charge drop for a modifier aura (the proc loop's
         * cast-end event, the Backlash and Brain Freeze rows' shape). The proc itself, 6% at each hit and tick of the
         * two Immolates (2 hits and 10 ticks), is a roll: its appearances are recorded, not judged.
         */
        class WarlockMoltenCoreCharges : public WarlockProcScenario
        {
        public:
            WarlockMoltenCoreCharges() : WarlockProcScenario("warlock-molten-core-charges", 1346, "molten-core") {}

        protected:
            std::vector<uint32> Spells() const override { return { kIncinerate, kImmolate }; }

            void AfterStage(Player& p) override
            {
                WarlockProcScenario::AfterStage(p);
                PutAura(&p, kMoltenCoreRank3);
                PutAura(&p, kBuffRank3);
                m_rec.Note("his Molten Core rank 3 (" + U(kMoltenCoreRank3) + ") put on him by call: " + (p.HasAura(kMoltenCoreRank3) ? "held" : "not held") +
                           "; its buff (" + U(kBuffRank3) + ") with " + std::to_string(ChargesOf(&p, kBuffRank3)) + " charges");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kIncinerates; ++k)
                {
                    steps.push_back(Wait(kIncinerateMs));
                }
                steps.push_back(Wait(kCastMs));                 // the first Immolate's step
                for (uint32 k = 0; k < kReads; ++k)
                {
                    steps.push_back(Wait(kTickMs));
                }
                steps.push_back(Wait(kCastMs));                 // the second Immolate's step
                for (uint32 k = 0; k < kReads; ++k)
                {
                    steps.push_back(Wait(kTickMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const more = {
                    // 47247: 26 fields, fnv 4ec78c84
                    { 47247, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71165 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71165: 49 fields, fnv efd5153b
                    { 71165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 274877906944 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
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
                reads["held"] = Holds(p, kBuffRank3);
                reads["charges"] = ChargesOf(p, kBuffRank3);
                reads["left"] = LeftOf(p, kBuffRank3);
                reads["talent"] = Holds(p, kMoltenCoreRank3);
                if (k < kIncinerates)
                {
                    reads["cast"] = int64(CastAsHandler(p, kIncinerate, camel, uint8(k + 1)));
                    m_rec.Note("before Incinerate " + U(k + 1) + ": the buff " + (reads["held"] ? "held" : "not held") + " with " + std::to_string(reads["charges"]) +
                               " charges; cast " + U(uint32(reads["cast"])));
                    return;
                }
                bool const immolate = k == kFirstImmolate || k == kSecondImmolate;
                m_rec.Note(std::string("the buff ") + (reads["held"] ? "held" : "not held") + " with " + std::to_string(reads["charges"]) + " charges");
                if (immolate)
                {
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, camel, uint8(k + 1)));
                    m_rec.Note("he casts Immolate at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, 0, "talent") == 1 && Kept(st, kFirstImmolate, "cast") == int64(kImmolate) &&
                      Kept(st, kSecondImmolate, "cast") == int64(kImmolate);

                std::string charges;
                bool chargesWanted = true;
                for (uint32 k = 0; k < kIncinerates; ++k)
                {
                    int64 const have = Kept(st, k, "charges");
                    chargesWanted = chargesWanted && have == int64(kBuffCharges - k) && Kept(st, k, "held") == 1 && Kept(st, k, "cast") == int64(kIncinerate);
                    charges += std::to_string(have) + "/";
                }
                int64 const gone = Kept(st, kFirstImmolate, "charges");
                chargesWanted = chargesWanted && gone == 0 && Kept(st, kFirstImmolate, "held") == 0;
                charges += std::to_string(gone);

                std::string casts;
                bool castsWanted = true;
                for (uint32 k = 0; k < kIncinerates; ++k)
                {
                    CastPath const path = CastPathOf(k);
                    castsWanted = castsWanted && path.start == kIncinerate && path.castTime + kCastSlack >= kBuffedCastMs && path.castTime <= kBuffedCastMs + kCastSlack;
                    casts += (k ? "/" : "") + std::to_string(path.castTime);
                }

                // The buff's appearances over the two Immolates' reads: held now and not before, or its time left risen
                // (a proc while it stood puts it back to its whole time).
                uint32 appearances = 0;
                for (uint32 k = kFirstImmolate + 1; k < kSteps; ++k)
                {
                    bool const held = Kept(st, k, "held") == 1;
                    bool const before = Kept(st, k - 1, "held") == 1;
                    if (held && (!before || Kept(st, k, "left") > Kept(st, k - 1, "left") - kRisenMs))
                    {
                        ++appearances;
                    }
                }

                std::string const value = "molten-core=charges=" + charges + ",cast=" + casts + ",procs=" + U(appearances) + "/" + U(kEvents);
                bool const ok = ran && chargesWanted && castsWanted;
                std::string const detail =
                    "Molten Core's buff (" + U(kBuffRank3) + ") with its three charges loses one at the cast end of each Incinerate (" + U(kIncinerate) +
                    "), so that it stands with 3, 2 and 1 before the three casts and is gone after the third, and each of the three casts takes the buff's -30% "
                    "of the cast time (2,500 ms to 1,750) whatever charge it is, the charge going after the modifier has applied; the proc of the talent (" +
                    U(kMoltenCoreRank3) + ") on the two Immolates' hits and ticks is a roll, counted and not judged";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kMoltenCoreRank3 = 47247;    ///< 6% to proc the buff on Immolate's hit and tick (the world's row)
            static constexpr uint32 kBuffRank3 = 71165;          ///< +18% damage and -30% cast time of Incinerate, 3 charges, 15 s
            static constexpr uint32 kBuffCharges = 3;
            static constexpr uint32 kBaseCastMs = 2500;          ///< Incinerate's cast time at every level (the client's scaling row holds 2500 for it)
            static constexpr uint32 kBuffedCastMs = kBaseCastMs * 70 / 100;   ///< the buff's -30%
            static constexpr uint32 kCastSlack = 1;              ///< the percent of a float is read within a millisecond
            static constexpr int64 kRisenMs = 1000;              ///< a read whose time left is not 1 s or more below the one before saw the buff put back
            static constexpr uint32 kEvents = 12;                ///< two Immolates: 2 hits and 5 ticks each (15 s at 3 s)
            static constexpr uint32 kIncinerates = 3;
            static constexpr uint32 kReads = 5;
            static constexpr uint32 kIncinerateMs = 3000;
            static constexpr uint32 kCastMs = 2600;              ///< Immolate's 2 s cast and 0.6 s
            static constexpr uint32 kTickMs = 3000;
            static constexpr uint32 kEndMs = 600;
            static constexpr uint32 kFirstImmolate = kIncinerates;
            static constexpr uint32 kSecondImmolate = kIncinerates + 1 + kReads;
            static constexpr size_t kSteps = kIncinerates + 1 + kReads + 1 + kReads + 1;
        };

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
                return int64(p->CalculateSpellDamage(camel, info, EFFECT_INDEX_1, &own));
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
                    reads["bare"] = info ? int64(p->CalculateSpellDamage(camel, info, EFFECT_INDEX_1)) : -1;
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
         * S1348 `warlock-mana-feed`: Mana Feed's second rank (85175, put on him by call as a passive aura: 4% of his mana
         * for a crit of his demon's Basic Attack), his Felguard (Summon Felguard 30146, the Mastery passive 86478 taught as
         * in 1340), a Camel stunned for the strike (Self Stun, 76216, cast by the Camel at itself: a stunned unit has no
         * dodge, parry or block) and the Felguard given Precision (13843) and a sure crit (Denounce, 85509, aura 290
         * MOD_ALL_CRIT_CHANCE, put on it by call at +100: a creature's crit is its auras' sum,
         * Unit::GetUnitCriticalChance, which the melee-class branch of Unit::IsSpellCrit reads for Legion Strike). Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned (Summon Felguard's own effect); the step lasts 2.5 s, which settles its
         *     attack power at his spell power;
         *  2. at 2.8 s: the Felguard made ready as above and set down two yards west of the Camel, his mana set to half of
         *     his maximum by call and read in thousandths of it, Legion Strike cast at the Camel through the pet cast
         *     handler; the step lasts 0.6 s;
         *  3. at 3.4 s: his mana read again in thousandths of his maximum, the Felguard ended (EndSummonedDemon).
         *
         * `mana-feed`: `mana-feed=crit=<1 when the one damage log of 30213 is a crit>,before=<his mana before the strike, in
         * thousandths of his maximum>,after=<0.6 s after it>,gain=<the difference>`. OK when the Felguard stood and knew the
         * strike, the pet cast handler answered 255, exactly one damage log of 30213 came, about the Camel, and was a crit,
         * and the warlock gained 160 thousandths of his maximum (4%, his rank's effect 2, four times for a Felguard: the
         * patch notes of 4.1.0), within a thousandth below for the reads' rounding and 5 above as slack (no regeneration
         * lands between the reads: a player regenerates once every 2 s, two seconds' worth at once, about 18 thousandths,
         * and on the stepped clock his pulses fall near 0.1 s + 2k s). The master (at the wave's world,
         * whose proc row makes the demon's crit proc the generic trigger of the gift at its 1 point) gains 10: BUG. The
         * Imp's one-fold is unit-tested.
         */
        class WarlockManaFeed : public WarlockProcScenario
        {
        public:
            WarlockManaFeed() : WarlockProcScenario("warlock-mana-feed", 1348, "mana-feed") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonFelguard, kMasteryPassive }; }

            void AfterStage(Player& p) override
            {
                WarlockProcScenario::AfterStage(p);
                PutAura(&p, kManaFeedRank2);
                m_rec.Note("his Mana Feed rank 2 (" + U(kManaFeedRank2) + ") put on him by call: " + (p.HasAura(kManaFeedRank2) ? "held" : "not held"));
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStrikeMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const first = {
                    // 86478: 26 fields, fnv d7de8265
                    { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), first.begin(), first.end());
                AppendDemonPrints(prints, DEMON_FELGUARD);
                std::vector<SpellPrint> const more = {
                    // 85175: 72 fields, fnv 458204fc
                    { 85175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 18 }, { "eff1.EffectSpellClassMask.Flags2", 268435456 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 3 }, { "eff2.EffectSpellClassMask.Flags2", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 30213: 49 fields, fnv 1161f578
                    { 30213, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 29 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85509: 26 fields, fnv bc976202
                    { 85509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 76216: 26 fields, fnv f74ac1fc
                    { 76216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            /// The damage logs of `spell` in step k's windows, in order, each as the damage log carries it.
            struct DamageLine
            {
                uint64 target;
                bool crit;
            };

            std::vector<DamageLine> DamageLogs(uint32 k, uint32 spell) const
            {
                std::vector<DamageLine> lines;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        lines.push_back({ log.target, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// The warlock's mana in thousandths of his maximum.
            static int64 Permille(Player* p)
            {
                uint32 const maximum = p->GetMaxPower(POWER_MANA);
                return maximum ? int64(uint64(p->GetPower(POWER_MANA)) * 1000 / maximum) : -1;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    Pet* felguard = SummonDemon(*p, DEMON_FELGUARD);
                    reads["stands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                    reads["talent"] = Holds(p, kManaFeedRank2);
                    m_rec.Note(OwnerText(ReadOwner(*p)));
                    m_rec.Note(std::string("he summons the Felguard: ") + (reads["stands"] ? "it stands" : "it is not his demon"));
                    return;
                }
                if (k == kEndStep)
                {
                    reads["after"] = Permille(p);
                    m_rec.Note("0.6 s after the strike his mana is " + std::to_string(reads["after"]) + " thousandths of his maximum");
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }

                // The strike: the Felguard ready, his mana at half, Legion Strike through the pet cast handler.
                Pet* pet = p->GetPet();
                reads["stands"] = pet && pet->GetEntry() == kFelguardEntry ? 1 : 0;
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Felguard, or no Camel to strike; nothing is cast");
                    return;
                }
                reads["knows"] = pet->HasSpell(kLegionStrike) ? 1 : 0;
                PutAura(pet, kPrecision);
                PutAuraAt(pet, kDenounce, kSureCrit, kTenMinutesMs, pet);
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                SelfCast(camel, kSelfStun);
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
                reads["precision"] = Holds(pet, kPrecision);
                reads["crit"] = int64(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE));
                reads["stunned"] = Holds(camel, kSelfStun);
                reads["camel"] = int64(camel->GetObjectGuid().GetRawValue());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                reads["before"] = Permille(p);
                m_rec.Note(DemonText(ReadDemon(pet)));
                m_rec.Note("the Felguard holds Precision " + std::string(reads["precision"] ? "yes" : "no") + ", its all-crit auras sum " + std::to_string(reads["crit"]) +
                           "; the Camel is " + (reads["stunned"] ? "stunned" : "not stunned") + "; his mana is set to half: " + std::to_string(reads["before"]) +
                           " thousandths of his maximum");
                reads["cast"] = int64(PetCastAsHandler(p, pet, kLegionStrike, camel, uint8(k + 1)));
                m_rec.Note("the Felguard strikes: the pet cast handler answers " + std::to_string(reads["cast"]));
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
                ran = ran && Kept(st, kSummonStep, "stands") == 1 && Kept(st, kSummonStep, "talent") == 1 && Kept(st, kStrikeStep, "stands") == 1 &&
                      Kept(st, kStrikeStep, "knows") == 1 && Kept(st, kStrikeStep, "stunned") == 1 && Kept(st, kStrikeStep, "precision") == 1 &&
                      Kept(st, kStrikeStep, "crit") >= kSureCrit && Kept(st, kStrikeStep, "cast") == int64(SPELL_CAST_OK);

                std::vector<DamageLine> const lines = DamageLogs(kStrikeStep, kLegionStrike);
                bool const one = lines.size() == 1 && Kept(st, kStrikeStep, "camel") != -2 && lines[0].target == uint64(Kept(st, kStrikeStep, "camel"));
                bool const crit = one && lines[0].crit;
                int64 const before = Kept(st, kStrikeStep, "before");
                int64 const after = Kept(st, kEndStep, "after");
                int64 const gain = after - before;
                bool const gained = before > 0 && after > 0 && gain >= kWantedGain - kRounding && gain <= kWantedGain + kRegenSlack;

                std::string const value = std::string("mana-feed=crit=") + (crit ? "1" : "0") + ",before=" + std::to_string(before) + ",after=" +
                                          std::to_string(after) + ",gain=" + std::to_string(gain);
                bool const ok = ran && one && crit && gained;
                std::string const detail =
                    "a crit of the Felguard's Legion Strike (" + U(kLegionStrike) + ") gives the warlock who holds Mana Feed rank 2 (" + U(kManaFeedRank2) +
                    ") 4% of his maximum mana (the rank's third effect) four times over for a Felguard (the patch notes of 4.1.0), " + U(uint32(kWantedGain)) +
                    " thousandths; the master's proc casts the gift (" + U(kGift) + ") at its 1 point: 10";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonFelguard = 30146;
            static constexpr uint32 kMasteryPassive = 86478;      ///< the warlock's Mastery: aura 318 MASTERY, bp 8; learned from the trainer (87498), which the stage does not reach
            static constexpr uint32 kManaFeedRank2 = 85175;       ///< 4% (the third effect) of his maximum mana for a crit of his demon's Basic Attack
            static constexpr uint32 kGift = 91706;                ///< the energize the demon's passive (91702) casts: 1% by the data
            static constexpr uint32 kLegionStrike = 30213;
            static constexpr uint32 kDenounce = 85509;            ///< aura 290 at -100 by the data: put on the Felguard at +100 for a sure crit
            static constexpr uint32 kSelfStun = 76216;            ///< Self Stun - 6 seconds: MOD_STUN at the caster, physical, no mechanic
            static constexpr int32 kSureCrit = 100;
            static constexpr float kBiteYards = 2.0f;             ///< the Felguard stands this many yards west of the Camel it strikes
            static constexpr int64 kWantedGain = 4 * 4 * 10;      ///< 4% x the four-fold of 4.1.0, in thousandths of his maximum mana
            static constexpr int64 kRegenSlack = 5;               ///< slack above the wanted gain, in thousandths; no regeneration pulse (every 2 s) falls between the reads
            static constexpr int64 kRounding = 1;                 ///< each read of his mana in thousandths drops a fraction
            static constexpr uint32 kSummonMs = 2500;             ///< the summon, and the pet updates that settle its attack power
            static constexpr uint32 kStrikeMs = 600;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kStrikeStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockProcTalentsScenarios(Runner& r)
    {
        r.Register(new WarlockMoltenCoreCharges());
        r.Register(new WarlockImpendingDoom());
        r.Register(new WarlockManaFeed());
    }
}
