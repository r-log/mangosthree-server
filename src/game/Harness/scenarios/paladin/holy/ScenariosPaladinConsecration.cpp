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
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinConsecration.cpp
 * @brief The scenario of Consecration (2052): the damage its ground deals every second to the enemies on it, for 10 s,
 * and for 12 s with Glyph of Consecration.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2052 casts, puts on him or reaches beyond the base prints: Consecration
        /// (26573), the spell that summons its ground (82366), the tick (81297) and Glyph of Consecration (54928, put
        /// on him by call), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ConsecrationPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 26573: 49 fields, fnv cf87320c
{ 26573, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.EffectTriggerSpell", 82366 }, { "eff2.ImplicitTarget_0", 18 }, { "eff2.EffectIndex", 2 } } },
// 82366: 26 fields, fnv d61bc01c
{ 82366, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 43499 }, { "eff2.EffectMiscValue_1", 3002 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.ImplicitTarget_0", 18 }, { "eff2.EffectIndex", 2 } } },
// 81297: 26 fields, fnv 7c561fe3
{ 81297, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1021128475 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54928: 49 fields, fnv 0c86c1fa
{ 54928, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2052 `paladin-consecration`: a level 85 human paladin with no talents, taught Consecration (26573), his
         * attack power written to 10040 and 6000 spell power as an item adds it, and three Camels: A three yards ahead,
         * B four yards beside it (both on the consecrated ground, which is 8 yards around his feet) and C ten yards
         * beyond A (13 from him, off it). Two steps, each acting at its start: his mana full and Consecration ready,
         * every roll of the ticks made a plain hit (magic hit, no resist, no partial resist, no crit: thirty sets, a
         * tick of each of the two Camels asking each for ten and for twelve seconds), and the cast made as the cast
         * handler makes it (CastAsHandler, at himself):
         *  - step 0 (12 s): no glyph; the aura lasts 10 s and ticks every second, so ten ticks fall in the step's
         *    windows;
         *  - step 1 (14 s): Glyph of Consecration (54928) put on him by call, the first ground gone by now: the aura
         *    lasts 12 s, twelve ticks.
         * The tick (81297) is a triggered cast of his own, with no visual, so each tick is counted from its damage
         * logs, by the Camel it hurt.
         *
         * `consecration`: `ticks=<A>/<B>/<C>,glyph=<A>/<B>/<C>,strays=<holders on the Camels at the first cast>/<at the
         * second>,dmg=<exact or the amount and the band>`. OK at `ticks=10/10/0,glyph=12/12/0,strays=0/0,dmg=exact`
         * (one line): the Camels on the ground take a tick every second for the aura's whole time, the one off it none,
         * and each tick that did not crit is the base the client's scaling gives (the table's value times 0.079, no
         * variance) plus 0.027 of his attack power (81297's coefficient field) and 0.027 of his spell power (its effect
         * coefficient), whole, three points either way (his spell power is staged so that its share, about 160, sits
         * outside the band). No holder of the aura lands on an enemy: the aura's second effect names the caster and the
         * enemies around the cast, which the target row takes out of its list (retail's cast lists the caster alone),
         * so `strays=0/0`; a holder on each Camel on the ground would read strays=2/2 (and, with a tick from each,
         * ticks=30/30/0: the tick row also ends the tick of a holder on another unit, as a second line of defence). At
         * the master (the W1 top, world 22.16.046) the aura has no target row and no tick row: the two Camels on the
         * ground hold the aura and it casts nothing, `ticks=0/0/0,glyph=0/0/0,strays=2/2` (BUG, no damage log of the
         * tick). INVALID when the spellbook refuses a cast or a Camel did not spawn.
         */
        class PaladinConsecration : public PaladinSealScenario
        {
        public:
            PaladinConsecration() : PaladinSealScenario("paladin-consecration", 2052, "consecration") {}

        protected:
            /// Consecration: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kConsecration }; }

            /// The spell power an item of that much adds, on top of what his intellect gives: its share of the tick
            /// (0.027 of it) is well outside the band a tick must fall in, so a tick without it reads BUG.
            int32 SpellPower() const override { return kStagedSpellPower; }

            /// B beside A, and C ten yards beyond A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 10.0f, 0.0f } };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ConsecrationPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the holders of Consecration on the Camels, 0.3 s after the cast: the aura's target row leaves the
                    // caster alone in the list, so none lands on an enemy around the cast
                    int64 strays = 0;
                    for (size_t c = 0; c < kCamels; ++c)
                    {
                        strays += Holds(Get(st.targets[c]), kConsecration);
                    }
                    reads["strays"] = strays;
                    return;
                }
                for (size_t c = 0; c < kCamels; ++c)
                {
                    if (Creature* each = Get(st.targets[c]))
                    {
                        each->SetHealth(each->GetMaxHealth());
                    }
                }
                p->Auras().RemoveAurasDueToSpell(kConsecration);
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                if (k == kGlyphStep)
                {
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p->SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                reads["sp"] = int64(std::max(p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                ReadyCast(*p, kConsecration);
                ArmMagicRolls(*p);
                reads["cast"] = CastAsHandler(p, kConsecration, p, uint8(k + 1)) ? 1 : 0;
                m_rec.Note("step " + U(k + 1) + ": attack power " + U(uint32(reads["ap"])) + ", Holy spell power " +
                           U(uint32(reads["sp"])) + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook") +
                           (k == kGlyphStep ? ", Glyph of Consecration on him" : ""));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (st.targets.size() < kCamels)
                {
                    return "INVALID(the three Camels were not all spawned)";
                }
                if (Kept(st, 0, "cast") != 1 || Kept(st, kGlyphStep, "cast") != 1)
                {
                    return "INVALID(the spellbook refused Consecration)";
                }
                if (Kept(st, kGlyphStep, "glyph") != 1)
                {
                    return "INVALID(Glyph of Consecration did not stand on him after it was put on)";
                }

                SpellEntry const* info = sSpellStore.LookupEntry(kTick);
                int32 points = 0;
                if (!info || !ScaledPoints(*info, points))
                {
                    return "INVALID(no scaling row or gtSpellScaling value for the tick at level 85)";
                }

                std::string ticks[kSteps];
                uint32 counts[kSteps][kCamels];
                bool amountsOk = true;
                std::string worst = "exact";
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    int64 const attack = Kept(st, k, "ap");
                    int64 const spell = Kept(st, k, "sp");
                    int64 const low = int64(points) + int64(kShare * float(attack)) + int64(kShare * float(spell));
                    int64 const high = low;
                    for (size_t c = 0; c < kCamels; ++c)
                    {
                        counts[k][c] = 0;
                    }
                    for (Hurt const& hurt : Ticks(st, k))
                    {
                        ++counts[k][hurt.camel];
                        if (!hurt.crit && (hurt.total + kSlack < low || hurt.total > high + kSlack))
                        {
                            amountsOk = false;
                            worst = std::to_string(hurt.total) + "against" + std::to_string(low);
                        }
                    }
                    for (size_t c = 0; c < kCamels; ++c)
                    {
                        ticks[k] += (c ? "/" : "") + U(counts[k][c]);
                    }
                }
                int64 const strays = Kept(st, 0, "strays");
                int64 const glyphStrays = Kept(st, kGlyphStep, "strays");
                std::string const value = "ticks=" + ticks[0] + ",glyph=" + ticks[kGlyphStep] + ",strays=" +
                                          std::to_string(strays) + "/" + std::to_string(glyphStrays) + ",dmg=" + worst;
                bool const ok = counts[0][0] == kPlainTicks && counts[0][1] == kPlainTicks && counts[0][2] == 0 &&
                                counts[kGlyphStep][0] == kGlyphTicks && counts[kGlyphStep][1] == kGlyphTicks &&
                                counts[kGlyphStep][2] == 0 && strays == 0 && glyphStrays == 0 && amountsOk;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Consecration's ground (82366's summon) is cast on by his own aura every second, and the "
                       "tick (81297) hurts the Camels within 8 yards of it: " + U(uint32(kPlainTicks)) +
                       " ticks for each of A and B in 10 s, " + U(uint32(kGlyphTicks)) + " in 12 s with the glyph, "
                       "none for C, 13 yards away, and no holder of the aura lands on a Camel (the aura's "
                       "target row leaves the caster alone in the list: " + std::to_string(strays) + " and " +
                       std::to_string(glyphStrays) + " of the three held one 0.3 s after the casts); each tick that "
                       "did not crit is the base (" + std::to_string(points) +
                       ") plus 0.027 of his attack power and 0.027 of his spell power, whole, 3 points either way)";
            }

        private:
            /// One tick's damage log: the Camel it hurt, its total (damage, absorbed and resisted) and whether it crit.
            struct Hurt
            {
                size_t camel = 0;
                int64 total = 0;
                bool crit = false;
            };

            /// The damage logs of the tick in step k's windows, in order, those at the three Camels.
            std::vector<Hurt> Ticks(St const& st, uint32 k) const
            {
                std::vector<Hurt> logs;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellDamageLog log;
                    if (packet.opcode != SMSG_SPELLNONMELEEDAMAGELOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kTick)
                    {
                        continue;
                    }
                    for (size_t c = 0; c < kCamels && c < st.targets.size(); ++c)
                    {
                        if (st.targets[c].GetRawValue() == log.target)
                        {
                            Hurt hurt;
                            hurt.camel = c;
                            hurt.total = int64(log.damage) + int64(log.absorb) + int64(log.resist);
                            hurt.crit = (log.hitInfo & 0x2) != 0;
                            logs.push_back(hurt);
                        }
                    }
                }
                return logs;
            }

            /// The tick's base points at level 85 by the client's rule (Spell_C.cpp: the scaling coefficient times the
            /// gtSpellScaling value, its integer; the row has no variance): false when the data holds no such row.
            static bool ScaledPoints(SpellEntry const& info, int32& points)
            {
                SpellScalingEntry const* scaling = info.GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    return false;
                }
                uint32 const level = 85;
                uint32 const row = scaling->Class == uint32(-1) ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return false;
                }
                points = int32(scaling->Coefficient[0] * gt->value);
                return true;
            }

            /// A plain hit armed for each roll the next casts of his make: the magic hit, resist and partial-resist
            /// rolls and the crit roll of each tick at each Camel (kMagicSets sets), whatever was armed before dropped.
            static void ArmMagicRolls(Player& p)
            {
                DropForced();
                for (uint32 set = 0; set < kMagicSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            static constexpr uint32 kConsecration = 26573;
            static constexpr uint32 kTick = 81297;
            static constexpr uint32 kGlyph = 54928;
            static constexpr size_t kCamels = 3;
            static constexpr int32 kAttackPower = 10040;
            static constexpr int32 kStagedSpellPower = 6000;
            /// 81297's coefficient (0.027, the attack power share: the spell's own field), and the same of spell power.
            static constexpr float kShare = 0.027f;
            static constexpr int64 kSlack = 3;
            /// Two Camels for the twelve ticks of the longer cast, each tick asking its four rolls of each.
            static constexpr uint32 kMagicSets = 30;
            static constexpr uint32 kPlainTicks = 10;
            static constexpr uint32 kGlyphTicks = 12;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kGlyphStep = 1;
            static constexpr uint32 kStepMs[kSteps] = { 12000, 14000 };
        };
    }

    void RegisterPaladinConsecrationScenarios(Runner& r)
    {
        r.Register(new PaladinConsecration());
    }
}
