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

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterPiercingShots.cpp
 * @brief Piercing Shots: which shots start the bleed (2725), what a tick takes from its target (2726), how a second
 * critical rolls into it (2727) and two criticals in one update (3054).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kPiercingShots = 53238;            ///< the third rank, 30%
        constexpr uint32 kBleed = 63468;
        constexpr uint32 kChimeraShot = 53209;
        constexpr uint32 kAimedShotFire = 82928;
        constexpr uint32 kSteadyShot = 56641;
        constexpr uint32 kArcaneShot = 3044;
        constexpr uint32 kMultiShot = 2643;
        constexpr uint32 kKillShot = 53351;
        constexpr uint32 kWildQuiver = 76659;
        constexpr uint32 kShield = 17;                      ///< Power Word: Shield, an absorb
        constexpr uint32 kDamageTaken = 58683;              ///< physical damage taken, its amount set to 50
        constexpr uint32 kBleedTaken = 46857;               ///< bleed damage taken +30%
        constexpr uint32 kWeaponDamage = 10000;
        constexpr uint32 kCamelHealth = 10000000;
        constexpr uint32 kTicks = 8;

        /**
         * What the three Piercing Shots scenarios share: a Marksmanship hunter with the third rank of Piercing Shots and
         * Chimera Shot, his weapon damage and ranged attack power held, a Camel without armor and with much health, Wild
         * Quiver kept quiet, and a shot made as the client's cast with its hit and its critical forced.
         */
        class HunterPiercingScenario : public HunterProofScenario
        {
        public:
            HunterPiercingScenario(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kPiercingShots, kChimeraShot });
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kSteadyShot, kArcaneShot, kMultiShot, kKillShot };
            }

            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints(
                {
// 34948: 26 fields, fnv 34fadcc8
{ 34948, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 35098 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35098: 26 fields, fnv 1c0e8ee6
{ 35098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87326: 26 fields, fnv dd16271c
{ 87326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76659: 49 fields, fnv 571b9cb8
{ 76659, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76663: 72 fields, fnv e0230b8a
{ 76663, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 19506: 49 fields, fnv e160f255
{ 19506, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 167 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53238: 26 fields, fnv 168cfeae
{ 53238, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 13 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63468: 26 fields, fnv bff18737
{ 63468, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53209: 49 fields, fnv 318fb421
{ 53209, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53353: 26 fields, fnv acb9e264
{ 53353, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82928: 49 fields, fnv 04a54076
{ 82928, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82926: 49 fields, fnv 8f97386e
{ 82926, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82928 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2643: 49 fields, fnv 6962c213
{ 2643, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1059061760 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53351: 49 fields, fnv cbac661b
{ 53351, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 116 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1061259575 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58683: 26 fields, fnv 0e05014a
{ 58683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46857: 26 fields, fnv 356a9ab8
{ 46857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// The Camel as a shot needs it, Wild Quiver quiet and the shot ready.
            static void Ready(Player& p, Creature& camel, uint32 spell, bool low)
            {
                if (SpellAuraHolder* quiver = p.Auras().GetSpellAuraHolder(kWildQuiver))
                {
                    if (Aura* chance = quiver->GetAuraByEffectIndex(EFFECT_INDEX_0))
                    {
                        chance->GetModifier()->m_amount = 0;
                    }
                }
                HoldRangedWeapon(p, kWeaponDamage);
                HoldRangedPower(p, 10000);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(low ? kCamelHealth * 15 / 100 : kCamelHealth);
                camel.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, low);
                NoArmor(camel);
                StopAutoShot(p);
                HoldInCombat(p, camel);
                ReadyCast(p, spell);
            }

            /// A critical `spell` at the Camel in step k; the packet count before it is kept.
            void Crit(St& st, uint32 k, Player& p, Creature& camel, uint32 spell)
            {
                st.seen[k].reads["from"] = int64(m_rec.Packets().size());
                ArmShotCrit(p, Combat::ForcedOutcome::Hit);
                if (spell == kChimeraShot)
                {
                    // Chimera Shot's heal rolls a critical of its own before the hit's
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                }
                p.CastSpell(&camel, spell, false);
            }

            /// The damage and absorbed part of the one hit of `spell` since step k's cast, and whether it was critical;
            /// false for none or more than one.
            bool Hit(St const& st, uint32 k, Player const& p, uint32 spell, int64& total, bool& critical) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 hits = 0;
                for (size_t i = size_t(Kept(st, k, "from")); i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == p.GetObjectGuid().GetRawValue() && hit.spell == spell)
                    {
                        ++hits;
                        total = int64(hit.damage) + int64(hit.absorb);
                        critical = (hit.hitInfo & 0x2) != 0;
                    }
                }
                return hits == 1;
            }

            /// The amount of his bleed on the Camel; 0 without one.
            static int64 Bleed(Player const& p, Creature const& camel)
            {
                int32 const amount = AmountOf(camel, kBleed, EFFECT_INDEX_0, p.GetObjectGuid());
                return amount < 0 ? 0 : amount;
            }
        };

        /**
         * S2725 `hunter-piercing-shots-start`: a critical of each of Steady, Chimera, Aimed Shot!, Arcane, Multi-Shot
         * and Kill Shot, then a Steady critical into a shield of half the last one's size and one into a shield larger
         * than the hit; the bleed is taken off after each. Each value is the bleed's tick times 8 as a percent of the
         * hit's damage and absorbed part.
         *
         * `hunterPiercingShotsStart`: BUG `steady=30,chimera=30,aimed=30,arcane=30,multi=30,kill=30,half=15,whole=0`;
         * OK `steady=30,chimera=30,aimed=30,arcane=0,multi=0,kill=0,half=30,whole=30`.
         */
        class HunterPiercingShotsStart : public HunterPiercingScenario
        {
        public:
            HunterPiercingShotsStart()
                : HunterPiercingScenario("hunter-piercing-shots-start", 2725, "hunterPiercingShotsStart") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(5000, 4000));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                uint32 const spell = Spell(k);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    int64 total = 0;
                    bool critical = false;
                    bool const hit = Hit(st, k, *p, spell, total, critical);
                    int64 const tick = Bleed(*p, *camel);
                    reads["total"] = total;
                    reads["hit"] = hit && critical && total > 0 ? 1 : 0;
                    reads["pct"] = total > 0 ? (tick * kTicks * 100 + total / 2) / total : 0;
                    m_rec.Note("spell " + std::to_string(spell) + ": damage and absorbed part " + std::to_string(total) +
                               ", bleed tick " + std::to_string(tick) + (critical ? ", critical" : ", not critical"));
                    camel->Auras().RemoveAurasDueToSpell(kBleed);
                    camel->Auras().RemoveAurasDueToSpell(kShield);
                    return;
                }
                Ready(*p, *camel, spell, spell == kKillShot);
                camel->Auras().RemoveAurasDueToSpell(kBleed);
                if (spell == kAimedShotFire)
                {
                    p->CastSpell(p, kFire, true);               // Aimed Shot! is cast under it alone
                }
                if (k >= kHalf)
                {
                    camel->Auras().RemoveAurasDueToSpell(kShield);
                    camel->Auras().RemoveAurasDueToSpell(kWeakenedSoul);    // the first shield's would refuse the next
                    camel->CastSpell(camel, kShield, true);
                    SpellAuraHolder* shield = camel->Auras().GetSpellAuraHolder(kShield);
                    Aura* absorb = shield ? shield->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    if (absorb)
                    {
                        absorb->GetModifier()->m_amount =
                            k == kHalf ? int32(Kept(st, 0, "total") / 2) : int32(kCamelHealth);
                    }
                    reads["shield"] = absorb ? 1 : 0;
                }
                Crit(st, k, *p, *camel, spell);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                char const* const names[kSteps] = { "steady", "chimera", "aimed", "arcane", "multi", "kill", "half",
                                                    "whole" };
                std::string value;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "hit") != 1 || (k >= kHalf && Kept(st, k, "shield") != 1))
                    {
                        return "INVALID(a shot did not hit once with a critical, or its shield did not stage; the notes "
                               "name each shot)";
                    }
                    int64 pct = Kept(st, k, "pct");
                    if (std::llabs(pct - 30) <= 1)
                    {
                        pct = 30;
                    }
                    else if (std::llabs(pct - 15) <= 1)
                    {
                        pct = 15;
                    }
                    value += (k ? "," : "") + std::string(names[k]) + "=" + std::to_string(pct);
                }
                bool const ok = value == "steady=30,chimera=30,aimed=30,arcane=0,multi=0,kill=0,half=30,whole=30";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "only Aimed, Steady and Chimera criticals bleed, by the whole hit with its absorbed part)";
            }

        private:
            static constexpr uint32 kSteps = 8;
            static constexpr uint32 kHalf = 6;
            static constexpr uint32 kFire = 82926;
            static constexpr uint32 kWeakenedSoul = 6788;

            static uint32 Spell(uint32 k)
            {
                uint32 const spells[kSteps] = { kSteadyShot, kChimeraShot, kAimedShotFire, kArcaneShot, kMultiShot,
                                                kKillShot, kSteadyShot, kSteadyShot };
                return spells[k];
            }
        };

        /**
         * S2726 `hunter-piercing-shots-tick`: one Steady critical at a Camel that takes 50% more physical damage (58683)
         * and 30% more bleed damage (46857). A tick as a percent of the bleed's own amount.
         *
         * `hunterPiercingShotsTick`: BUG `tick=195` (both percents again); OK `tick=130` (the bleed bonus alone).
         */
        class HunterPiercingShotsTick : public HunterPiercingScenario
        {
        public:
            HunterPiercingShotsTick()
                : HunterPiercingScenario("hunter-piercing-shots-tick", 2726, "hunterPiercingShotsTick") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(6000, 5000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    std::vector<int64> const ticks = TicksSince(m_rec, size_t(Kept(st, k, "from")), *p, kBleed);
                    reads["amount"] = Bleed(*p, *camel);
                    reads["tick"] = ticks.empty() ? -1 : ticks.front();
                    m_rec.Note("bleed amount " + std::to_string(reads["amount"]) + ", first tick " +
                               std::to_string(reads["tick"]));
                    return;
                }
                Ready(*p, *camel, kSteadyShot, false);
                p->CastSpell(camel, kDamageTaken, true);
                p->CastSpell(camel, kBleedTaken, true);
                SpellAuraHolder* more = camel->Auras().GetSpellAuraHolder(kDamageTaken);
                if (Aura* physical = more ? more->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL)
                {
                    physical->GetModifier()->m_amount = 50;
                }
                reads["debuffs"] = Holds(camel, kDamageTaken) && Holds(camel, kBleedTaken) ? 1 : 0;
                Crit(st, k, *p, *camel, kSteadyShot);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                int64 const amount = Kept(st, 0, "amount");
                int64 const tick = Kept(st, 0, "tick");
                if (Kept(st, 0, "debuffs") != 1 || amount <= 0 || tick < 0)
                {
                    return "INVALID(the debuffs, the bleed or its tick did not stage; the note names them)";
                }
                int64 percent = (tick * 100 + amount / 2) / amount;
                if (std::llabs(percent - 130) <= 1)
                {
                    percent = 130;
                }
                else if (std::llabs(percent - 195) <= 1)
                {
                    percent = 195;
                }
                return "tick=" + std::to_string(percent) + (percent == 130 ? "(OK: " : "(BUG: ") +
                       "a tick takes the bleed bonus and nothing else a second time)";
            }
        };

        /**
         * S2727 `hunter-piercing-shots-roll`: a Chimera critical, after three ticks a second one. The new tick is eight
         * ticks of the new share and the five left of the old over nine, and nine ticks follow.
         *
         * `hunterPiercingShotsRoll`: `roll=<yes|no>,ticks=<ticks after the second critical>`. OK at `roll=yes,ticks=9`
         * before and after.
         */
        class HunterPiercingShotsRoll : public HunterPiercingScenario
        {
        public:
            HunterPiercingShotsRoll()
                : HunterPiercingScenario("hunter-piercing-shots-roll", 2727, "hunterPiercingShotsRoll") {}

        protected:
            std::vector<Step> Steps() const override
            {
                // the second shot goes off 3.6 s after the first and lands before the fourth tick
                return { WaitRead(3600, 3500), WaitRead(1000, 900), WaitRead(12000, 11000) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    if (!atRead)
                    {
                        Ready(*p, *camel, kChimeraShot, false);
                        Crit(st, k, *p, *camel, kChimeraShot);
                    }
                    return;
                }
                if (k == 1)
                {
                    if (!atRead)
                    {
                        Ready(*p, *camel, kChimeraShot, false);
                        reads["old"] = Bleed(*p, *camel);
                        Crit(st, k, *p, *camel, kChimeraShot);
                        return;
                    }
                    int64 total = 0;
                    bool critical = false;
                    bool const hit = Hit(st, k, *p, kChimeraShot, total, critical);
                    reads["new"] = Bleed(*p, *camel);
                    reads["total"] = total;
                    reads["hit"] = hit && critical && total > 0 ? 1 : 0;
                    // the third tick comes between the second cast and its hit, the new bleed's first after this read
                    reads["before"] = int64(TicksSince(m_rec, size_t(Kept(st, 0, "from")), *p, kBleed).size());
                    m_rec.Note("old tick " + std::to_string(Kept(st, 1, "old")) + ", second hit " +
                               std::to_string(total) + ", new tick " + std::to_string(reads["new"]));
                    return;
                }
                if (atRead)
                {
                    reads["ticks"] = int64(TicksSince(m_rec, size_t(Kept(st, 0, "from")), *p, kBleed).size()) -
                                     Kept(st, 1, "before");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 1, "before") != 3 || Kept(st, 1, "old") <= 0 || Kept(st, 1, "hit") != 1)
                {
                    return "INVALID(the first bleed did not tick three times or the second shot did not crit once; the "
                           "note names the numbers)";
                }
                int64 const share = Kept(st, 1, "total") * 30 / 100 / kTicks;
                int64 const wanted = (share * kTicks + Kept(st, 1, "old") * 5) / 9;
                bool const roll = std::llabs(Kept(st, 1, "new") - wanted) <= 1;
                std::string const value = std::string("roll=") + Word(roll) + ",ticks=" +
                                          std::to_string(Kept(st, 2, "ticks"));
                return value + (value == "roll=yes,ticks=9" ? "(OK: " : "(BUG: ") +
                       "a second critical rolls what is left into the new bleed)";
            }

        private:
            static constexpr uint32 kSteps = 3;
        };

        /**
         * S3054 `hunter-piercing-shots-pair`: two Chimera Shots cast one after the other in one act, the second made
         * ready, so that both criticals land in one update. The bleed's ticks are summed until it ends.
         *
         * `both=<yes|no>,bleed=<sum of the ticks>,shares=<30% of both hits>`. OK when `both=yes`: the sum is within a
         * tick's rounding of both shares. A guard: a second critical rolls into the first one's bleed.
         */
        class HunterPiercingShotsPair : public HunterPiercingScenario
        {
        public:
            HunterPiercingShotsPair()
                : HunterPiercingScenario("hunter-piercing-shots-pair", 3054, "hunterPiercingShotsPair") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(14000, 13000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    Ready(*p, *camel, kChimeraShot, false);
                    reads["from"] = int64(m_rec.Packets().size());
                    DropForced();
                    for (int shot = 0; shot < 2; ++shot)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                        Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    }
                    // a critical chance of 100, since the shots' crits roll as their missiles land
                    p->SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 100.0f);
                    p->CastSpell(camel, kChimeraShot, false);
                    ReadyCast(*p, kChimeraShot);
                    p->CastSpell(camel, kChimeraShot, false);
                    return;
                }
                p->SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                int64 hits = 0;
                int64 total = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = size_t(Kept(st, k, "from")); i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == p->GetObjectGuid().GetRawValue() && hit.spell == kChimeraShot &&
                        (hit.hitInfo & 0x2) != 0)
                    {
                        ++hits;
                        total += int64(hit.damage) + int64(hit.absorb);
                    }
                }
                int64 bleed = 0;
                for (int64 tick : TicksSince(m_rec, size_t(Kept(st, k, "from")), *p, kBleed))
                {
                    bleed += tick;
                }
                reads["hits"] = hits;
                reads["bleed"] = bleed;
                reads["shares"] = total * 30 / 100;
                m_rec.Note("critical Chimera Shots " + std::to_string(hits) + ", their sum " + std::to_string(total) +
                           ", the bleed's ticks " + std::to_string(bleed));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || Kept(st, 0, "hits") != 2)
                {
                    return "INVALID(two critical Chimera Shots did not land)";
                }
                int64 const bleed = Kept(st, 0, "bleed");
                int64 const shares = Kept(st, 0, "shares");
                // each cast's tick and the roll over are cut to whole numbers: one point a tick, twice over
                bool const both = bleed <= shares && bleed >= shares - 3 * kTicks;
                std::string const value = std::string("both=") + Word(both) + ",bleed=" + std::to_string(bleed) +
                                          ",shares=" + std::to_string(shares);
                return value + (both ? "(OK: " : "(BUG: ") + "both criticals bleed in full)";
            }
        };
    }

    void RegisterHunterPiercingShotsScenarios(Runner& r)
    {
        r.Register(new HunterPiercingShotsStart());
        r.Register(new HunterPiercingShotsTick());
        r.Register(new HunterPiercingShotsRoll());
        r.Register(new HunterPiercingShotsPair());
    }
}
