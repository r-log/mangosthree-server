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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockFelguard.cpp
 * @brief The Felguard's scenarios, orders 1342, 1343, 1430 (Glyph of Felguard), 1431 (Axe Toss and Pursuit), 1461 (Dark Arts on Legion Strike), 1464 (Felstorm lets no other ability through) and 1502 (Summon Felguard with and without Soulburn, its spellbook); 1342 and 1343 are one Legion Strike at one Camel, with the attack power share it
 * adds to the Felguard's weapon damage, and one at three Camels within its six yards, whose added part is divided among
 * them while its weapon damage lands whole on each. The file includes no class header and calls no leaf of the class
 * files, so it builds on master too: the attack power shares (0.264 and 0.231) and the six yards are typed below, each
 * with its source.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock whose first talent is Demonic Embrace (18697), which names
         * the Demonology tree as his primary one (so the tree teaches Master Demonologist, Demonic Knowledge and Summon
         * Felguard, as in 1340), with 3000 spell power staged, Precision (13843, put on him by call) and his spell crit
         * taken to none by Increased Critical Spell (23434, at -100); his Felguard made by the summon spell's own effect
         * (SummonDemon) and, when it strikes, given Precision and Denounce (85509, aura 290 at -100, for ten minutes) by
         * call, so that its strike can neither miss nor crit, and set down two yards from the Camel it strikes. Each
         * Camel the strike can reach is stunned for the strike (Self Stun, 76216, cast by the Camel at itself): a
         * stunned unit has no dodge, parry or block (UnitCombat::GetUnitDodgeChance, GetUnitParryChance,
         * GetUnitBlockChance), so the only rolls left in the hit are the weapon damage's own and the armor takes the
         * same share of the whole, which the bounds below reckon through the engine's own
         * UnitCombat::CalcArmorReducedDamage.
         *
         * What one strike's amount is, as Spell::EffectWeaponDmg builds it and the damage log reads: the spell's second
         * effect (weapon damage, 6 yd around the Felguard) adds up its added part, the attack power share (0.264 of the
         * Felguard's attack power, the world's spell_bonus_data row of 30213, read through UnitCombat::SpellBonusWithCoeffs as
         * the engine reads it) and the effect's flat value (UnitCombat::CalculateSpellDamage), multiplies it by the Felguard's
         * weapon total percent (UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT: the 18% of Master Demonologist's Tamed Pet Passive,
         * 30147), and adds the weapon damage, a roll between the Felguard's UNIT_FIELD_MINDAMAGE and MAXDAMAGE, which
         * Pet::UpdateDamagePhysical has already multiplied by the same total percent. So the multiplier is in each part
         * once, and the hit before the target's armor is `weapon roll + (added part x multiplier)`: the plan's
         * `(weapon + added) x multiplier` would apply it twice to the weapon, which the fields hold already. The
         * weapon damage and the added part then pass UnitCombat::MeleeDamageBonusDone, which for a weapon damage spell
         * adds nothing the Felguard holds (its done percent and flat are inside the weapon damage already), and
         * UnitCombat::CalculateSpellDamage, which cuts the armor's share of a physical hit (the Camel's 11,225 armor).
         * The bounds are reckoned at the act of the strike, from the fields it reads.
         */
        class WarlockFelguardScenario : public StagedWarlockScenario
        {
        public:
            WarlockFelguardScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kSummonFelguard = 30146;       ///< Summon Felguard
            static constexpr uint32 kLegionStrike = 30213;
            static constexpr uint32 kFelstorm = 89751;
            static constexpr uint32 kFelstormTick = 89753;
            static constexpr uint32 kPrecision = 13843;            ///< +6% hit, put on a unit by call so that no hit can miss
            static constexpr uint32 kDenounce = 85509;             ///< aura 290 at -100: a unit that holds it crits nothing
            static constexpr uint32 kMasteryPassive = 86478;       ///< the warlock's Mastery: aura 318 MASTERY, bp 8; learned from the trainer (87498), which the stage does not reach
            static constexpr uint32 kSelfStun = 76216;             ///< Self Stun - 6 seconds: MOD_STUN at the caster, physical, no mechanic
            static constexpr int32 kStagedSpellPower = 3000;
            static constexpr int32 kTenMinutesMs = 600000;
            static constexpr float kLegionStrikeShare = 0.264f;    ///< 30213's text "(($SP*0.50)*2)*0.264+$m2", the world's spell_bonus_data ap_bonus (DB-W5)
            static constexpr float kFelstormShare = 0.231f;        ///< 89753's text "(($SP*.50)*2)*0.231+$89753m1", the world's spell_bonus_data ap_bonus (DB-W5)
            static constexpr float kAreaYards = 6.0f;              ///< 30213's second effect: UNIT_SRC_AREA_ENEMY, radius index 29 (6 yd) around the Felguard
            static constexpr float kBiteYards = 2.0f;              ///< the Felguard stands this many yards west of the Camel it strikes
            static constexpr int64 kSlack = 1;                     ///< each bound is read within a point

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kSummonFelguard, kMasteryPassive };
            }

            int32 SpellPower() const override { return kStagedSpellPower; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) + " at -100: " +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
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
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The raw guid of `unit`, 0 for none; read for a comparison, never printed.
            static uint64 RawOf(Unit const* unit)
            {
                return unit ? unit->GetObjectGuid().GetRawValue() : 0;
            }

            /// The fingerprints of the spells his tree teaches, the one he summons with and his Mastery passive (its 8
            /// points give the Felguard's Tamed Pet Passive its 18%): Demonic Embrace, Master Demonologist, Demonic
            /// Knowledge, Summon Felguard and Mastery.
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

            /// The fingerprints of what the strike reaches: the tree's, the Felguard's, Legion Strike and Felstorm with its
            /// tick, and the three auras put on by call or cast by a Camel at itself.
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                AppendDemonPrints(prints, DEMON_FELGUARD);
                std::vector<SpellPrint> const more = {
                    // 30213: 49 fields, fnv 1161f578
                    { 30213, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 29 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89751: 49 fields, fnv 279da07d
                    { 89751, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 89753 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 263 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17179869184 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89753: 49 fields, fnv 3aa385b6
                    { 89753, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                uint32 damage;
                uint32 absorb;
                uint32 resist;
                bool crit;

                /// What the hit came to before the target's absorb and resist took their parts.
                uint32 Whole() const { return damage + absorb + resist; }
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
                        lines.push_back({ log.target, log.damage, log.absorb, log.resist, (log.hitInfo & 0x2) != 0 });
                    }
                }
                return lines;
            }

            /// What the Felguard's strike is made of, read at its act: the weapon damage's two ends (the fields
            /// UnitCombat::CalculateDamage rolls between, the Felguard's done percent inside them already), the added part's two
            /// pieces (the attack power share and the effect's flat value, summed before the multiplier) and the weapon
            /// total percent that multiplies the sum.
            struct StrikeReads
            {
                uint32 weaponLow = 0;
                uint32 weaponHigh = 0;
                int32 share = 0;        ///< UnitCombat::SpellBonusWithCoeffs: the attack power share, as the engine has it
                int32 flat = 0;         ///< UnitCombat::CalculateSpellDamage of the second effect
                float multiplier = 1.0f;///< UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT
                float attackPower = 0.0f;
            };

            /// The Felguard's strike read: what `pet` holds that Spell::EffectWeaponDmg reads for Legion Strike at `aimed`.
            static StrikeReads ReadStrike(Pet* pet, Creature* aimed)
            {
                StrikeReads r;
                r.weaponLow = uint32(pet->GetFloatValue(UNIT_FIELD_MINDAMAGE));
                r.weaponHigh = uint32(pet->GetFloatValue(UNIT_FIELD_MAXDAMAGE));
                r.multiplier = pet->GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT);
                float const melee = pet->GetTotalAttackPowerValue(BASE_ATTACK);
                float const ranged = pet->GetTotalAttackPowerValue(RANGED_ATTACK);
                r.attackPower = melee > ranged ? melee : ranged;
                SpellEntry const* info = sSpellStore.LookupEntry(kLegionStrike);
                if (info)
                {
                    r.share = pet->Combat().SpellBonusWithCoeffs(info, 0, 0, 0, SPELL_DIRECT_DAMAGE, true, SPELL_BONUS_KIND_DAMAGE);
                    int32 const points = info->CalculateSimpleValue(EFFECT_INDEX_1);
                    r.flat = pet->Combat().CalculateSpellDamage(aimed, info, EFFECT_INDEX_1, &points);
                }
                return r;
            }

            /// The bounds of one hit of the strike at `camel` when `targets` enemies share its added part: the weapon roll
            /// plus the added part (the share and the flat value, times the multiplier, each cut as the engine cuts it,
            /// and divided by the targets when there are more than one), and the armor's cut of each end, by the engine's
            /// own UnitCombat::CalcArmorReducedDamage of the Felguard against the Camel.
            static void HitBounds(Pet* pet, Creature* camel, StrikeReads const& r, uint32 targets, int64& low, int64& high)
            {
                int32 added = int32(float(r.share + r.flat) * r.multiplier);
                if (targets > 1)
                {
                    added = int32(float(added) / float(targets));
                }
                low = int64(pet->Combat().CalcArmorReducedDamage(camel, uint32(int64(r.weaponLow) + added)));
                high = int64(pet->Combat().CalcArmorReducedDamage(camel, uint32(int64(r.weaponHigh) + added)));
            }

            /// The Felguard of step 1's act: made by its summon spell, as 1340 makes it, with its mana full.
            void SummonStep(Player* p, std::map<std::string, int64>& reads)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                Pet* felguard = SummonDemon(*p, DEMON_FELGUARD);
                reads["stands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                OwnerRead const owner = ReadOwner(*p);
                m_rec.Note(OwnerText(owner));
                m_rec.Note(std::string("he summons the Felguard: ") + (reads["stands"] ? "it stands" : "it is not his demon"));
            }

            /// The Felguard made ready to strike `aimed`, with `camels` stunned (Self Stun, cast by each at itself): it
            /// gets Precision and Denounce by call, its mana is full, it is set down kBiteYards west of `aimed` facing it,
            /// and what the strike is made of is read into `reads`. Answers the Felguard, NULL when he has none.
            Pet* ReadyStrike(Player* p, Creature* aimed, std::vector<Creature*> const& camels, StrikeReads& strike,
                             std::map<std::string, int64>& reads)
            {
                Pet* pet = p->GetPet();
                reads["stands"] = pet && pet->GetEntry() == kFelguardEntry ? 1 : 0;
                if (!pet || !aimed)
                {
                    m_rec.Note("he has no Felguard, or no Camel to strike; nothing is cast");
                    return NULL;
                }
                reads["knows"] = pet->HasSpell(kLegionStrike) ? 1 : 0;
                PutAura(pet, kPrecision);
                PutReadyAura(pet, kDenounce, kTenMinutesMs, pet);
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                for (Creature* camel : camels)
                {
                    SelfCast(camel, kSelfStun);
                }
                float const x = aimed->Where().X() - kBiteYards;
                float const y = aimed->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, aimed->Where().Z()), 0.0f);

                strike = ReadStrike(pet, aimed);
                reads["weaponLow"] = int64(strike.weaponLow);
                reads["weaponHigh"] = int64(strike.weaponHigh);
                reads["share"] = int64(strike.share);
                reads["flat"] = int64(strike.flat);
                reads["done"] = int64(strike.multiplier * 1000.0f + 0.5f);
                reads["ap"] = int64(strike.attackPower);
                reads["wantShare"] = int64(int32(kLegionStrikeShare * strike.attackPower));
                reads["armor"] = int64(aimed->GetArmor());
                uint32 inside = 0;
                for (Creature* camel : camels)
                {
                    inside += pet->Where().DistanceTo(camel->Where()) <= kAreaYards - 0.5f ? 1 : 0;
                }
                reads["inside"] = int64(inside);
                reads["precision"] = Holds(pet, kPrecision);
                reads["denounce"] = Holds(pet, kDenounce);
                reads["stunned"] = 0;
                for (Creature* camel : camels)
                {
                    reads["stunned"] += Holds(camel, kSelfStun);
                }
                m_rec.Note(DemonText(ReadDemon(pet)));
                m_rec.Note("the Felguard's attack power " + std::to_string(reads["ap"]) + ", its weapon damage " + std::to_string(reads["weaponLow"]) + ".." +
                           std::to_string(reads["weaponHigh"]) + " (its done percent inside), the multiplier " + std::to_string(reads["done"]) +
                           " thousandths; Legion Strike's attack power share " + std::to_string(reads["share"]) + " (0.264 of the attack power, whole: " +
                           std::to_string(reads["wantShare"]) + ") and flat value " + std::to_string(reads["flat"]) + "; the Camel's armor " +
                           std::to_string(reads["armor"]) + "; " + std::to_string(reads["inside"]) + " of " + std::to_string(camels.size()) +
                           " Camels within the strike's six yards; " + std::to_string(reads["stunned"]) + " stunned; the Felguard holds Precision " +
                           (reads["precision"] ? "yes" : "no") + ", Denounce " + (reads["denounce"] ? "yes" : "no"));
                return pet;
            }

            /// The Felguard's strike at `aimed` as the pet cast handler makes it; what it answers (SPELL_CAST_OK, 255, is a
            /// cast made, lesson 13) is kept under `cast`.
            void StrikeAt(Player* p, Pet* pet, Creature* aimed, uint32 step, std::map<std::string, int64>& reads)
            {
                // Legion Strike's own cooldown (6 s from the first cast) still runs at the second strike of 1430 and 1461
                // (SPELL_FAILED_NOT_READY, 69, in the box run): taken off by call, as the Improved Freeze scenario does for
                // Freeze, so that the cast reaches the claim. A strike never made before holds none: no note, no change.
                if (pet->HasSpellCooldown(kLegionStrike))
                {
                    pet->m_CreatureSpellCooldowns.erase(kLegionStrike);
                    if (SpellEntry const* strikeInfo = sSpellStore.LookupEntry(kLegionStrike))
                    {
                        pet->m_CreatureCategoryCooldowns.erase(strikeInfo->GetCategory());
                    }
                    m_rec.Note("the Felguard's cooldown of " + U(kLegionStrike) + " taken off by call");
                }
                reads["cast"] = int64(PetCastAsHandler(p, pet, kLegionStrike, aimed, uint8(step + 1)));
                m_rec.Note("the Felguard strikes: the pet cast handler answers " + std::to_string(reads["cast"]));
            }

            static constexpr uint32 kSummonMs = 2500;           ///< the summon, and the pet updates that settle its attack power
            static constexpr uint32 kStrikeMs = 3000;           ///< the strike and its read
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kStrikeStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;
        };

        /**
         * S1342 `warlock-legion-strike-one`: the Felguard's Legion Strike (30213) at one Camel ten yards ahead of the
         * warlock of the base above. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned (Summon Felguard's own effect); the step lasts 2.5 s, which settles its
         *     attack power at the warlock's spell power (Pet::UpdateOwnerScaling, 34947's second effect);
         *  2. at 2.8 s: the Camel stunned, the Felguard given Precision and Denounce and set down two yards from the
         *     Camel, what the strike is made of read, and Legion Strike cast at the Camel through the pet cast handler;
         *     the step lasts 3.0 s;
         *  3. at 5.8 s: the Felguard ended (EndSummonedDemon).
         * The hit is the damage log of 30213 in the second step's windows, read as 1320 reads Shadow Bite's: what it came to
         * before the target's absorb and resist.
         *
         * `legion-strike-one`: `legion-strike-one=hit=<the hit>,band=<low>..<high>,weapon=<the Felguard's damage fields
         * at the act>,added=<the attack power share>+<the flat value>,share=<the share the engine read>/<the share the
         * text wants>,done=<the multiplier in thousandths>,felstorm=<89753's share the engine read>/<what its text
         * wants>,cut=<1 when the Camel holds 30213's healing cut>`. OK when the Felguard stood and knew the strike, the
         * pet cast handler answered 255, exactly one damage log of 30213 came, about the Camel and no crit, its amount
         * is in the band (the weapon's two ends plus the added part, each times the multiplier once, cut by the armor,
         * within a point), the attack power share the engine read is 0.264 of the Felguard's attack power within a
         * point, Felstorm's tick's is 0.231 of it within a point (the two rows are the world's, DB-W5), and the Camel
         * holds the healing cut. A lone target shares the added part with nobody, so master and head agree: a proof
         * line of the world's rows and of the row, which divides nothing for one target.
         */
        class WarlockLegionStrikeOne : public WarlockFelguardScenario
        {
        public:
            WarlockLegionStrikeOne() : WarlockFelguardScenario("warlock-legion-strike-one", 1342, "legion-strike-one") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStrikeMs), Wait(kEndMs) };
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
                    if (k == kStrikeStep)
                    {
                        reads["cut"] = Holds(camel, kLegionStrike);
                        m_rec.Note(std::string("the Camel holds Legion Strike's healing cut: ") + (reads["cut"] ? "yes" : "no"));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    SummonStep(p, reads);
                    return;
                }
                if (k == kEndStep)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }

                StrikeReads strike;
                Pet* pet = ReadyStrike(p, camel, std::vector<Creature*>(1, camel), strike, reads);
                if (!pet)
                {
                    return;
                }
                int64 low = 0, high = 0;
                HitBounds(pet, camel, strike, 1, low, high);
                reads["low"] = low;
                reads["high"] = high;
                reads["camel"] = int64(RawOf(camel));

                // Felstorm's tick: the attack power share its row gives, read as the engine reads it; the tick is not cast.
                SpellEntry const* tick = sSpellStore.LookupEntry(kFelstormTick);
                reads["felstorm"] = tick ? int64(pet->Combat().SpellBonusWithCoeffs(tick, 0, 0, 0, SPELL_DIRECT_DAMAGE, true, SPELL_BONUS_KIND_DAMAGE)) : -1;
                reads["wantFelstorm"] = int64(int32(kFelstormShare * strike.attackPower));
                m_rec.Note("the hit is wanted in " + std::to_string(low) + ".." + std::to_string(high) + " after the Camel's armor; Felstorm's tick's share " +
                           std::to_string(reads["felstorm"]) + " of " + std::to_string(reads["wantFelstorm"]) + " wanted");

                StrikeAt(p, pet, camel, k, reads);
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
                ran = ran && Kept(st, kSummonStep, "stands") == 1 && Kept(st, kStrikeStep, "stands") == 1 && Kept(st, kStrikeStep, "knows") == 1 &&
                      Kept(st, kStrikeStep, "stunned") == 1 && Kept(st, kStrikeStep, "precision") == 1 && Kept(st, kStrikeStep, "denounce") == 1 &&
                      Kept(st, kStrikeStep, "cast") == int64(SPELL_CAST_OK);

                std::vector<DamageLine> const lines = DamageLogs(kStrikeStep, kLegionStrike);
                bool const one = lines.size() == 1 && Kept(st, kStrikeStep, "camel") != -2 &&
                                 lines[0].target == uint64(Kept(st, kStrikeStep, "camel")) && !lines[0].crit;
                int64 const hit = one ? int64(lines[0].Whole()) : -1;
                int64 const low = Kept(st, kStrikeStep, "low");
                int64 const high = Kept(st, kStrikeStep, "high");
                bool const inBand = one && low > 0 && high >= low && hit >= low - kSlack && hit <= high + kSlack;

                int64 const share = Kept(st, kStrikeStep, "share");
                int64 const wantShare = Kept(st, kStrikeStep, "wantShare");
                int64 const felstorm = Kept(st, kStrikeStep, "felstorm");
                int64 const wantFelstorm = Kept(st, kStrikeStep, "wantFelstorm");
                bool const shares = wantShare > 0 && share >= wantShare - kSlack && share <= wantShare + kSlack &&
                                    wantFelstorm > 0 && felstorm >= wantFelstorm - kSlack && felstorm <= wantFelstorm + kSlack;
                int64 const cut = Kept(st, kStrikeStep, "cut");

                std::string const value = "legion-strike-one=hit=" + (one ? std::to_string(hit) : std::string("none")) + ",band=" + std::to_string(low) + ".." +
                                          std::to_string(high) + ",weapon=" + std::to_string(Kept(st, kStrikeStep, "weaponLow")) + ".." +
                                          std::to_string(Kept(st, kStrikeStep, "weaponHigh")) + ",added=" + std::to_string(share) + "+" +
                                          std::to_string(Kept(st, kStrikeStep, "flat")) + ",share=" + std::to_string(share) + "/" + std::to_string(wantShare) +
                                          ",done=" + std::to_string(Kept(st, kStrikeStep, "done")) + ",felstorm=" + std::to_string(felstorm) + "/" +
                                          std::to_string(wantFelstorm) + ",cut=" + std::to_string(cut);
                bool const ok = ran && inBand && shares && cut == 1;
                std::string const detail =
                    "Legion Strike (" + U(kLegionStrike) + ") at one Camel deals the Felguard's weapon damage plus its added part, 0.264 of the Felguard's attack "
                    "power and the second effect's flat value, each times the Felguard's done percent once, less the Camel's armor, nothing divided for a lone "
                    "target; Felstorm's tick (" + U(kFelstormTick) + ") carries 0.231 of the attack power; the target holds the healing cut. Master and head "
                    "agree: the world's rows and the row, which divides one target by one";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }
        };

        /**
         * S1343 `warlock-legion-strike-pack`: the Felguard's Legion Strike (30213) at three Camels, A the one it strikes
         * and B and C three yards either side of it, all three within the six yards of the Felguard, who stands two yards
         * west of A. The three are stunned for the strike. Steps, each a wait whose act is named, as 1342's:
         *  1. at 0.3 s: the Felguard summoned; the step lasts 2.5 s;
         *  2. at 2.8 s: the Camels stunned, the Felguard made ready and set down two yards from A, what the strike is made
         *     of read, and Legion Strike cast at A through the pet cast handler; the step lasts 3.0 s;
         *  3. at 5.8 s: the Felguard ended.
         * The three hits are the damage logs of 30213 in the second step's windows, one for each Camel by its guid.
         * The spacing: B and C stand at (0, +3) and (0, -3) yards from A, and the Felguard at (-2, 0), so each is
         * sqrt(2^2 + 3^2) = 3.6 yd from the Felguard, inside the six; the read counts the Camels inside 5.5 yd.
         *
         * `legion-strike-pack`: `legion-strike-pack=hits=<A>/<B>/<C>,third=<low>..<high>,whole=<low>..<high>,inThird=<how
         * many hits are in the first band>,inWhole=<how many in the second>,apart=<1 when the bands do not touch>,
         * inside=<Camels within the strike's six yards>,cut=<1 when the Camel holds 30213's healing cut>/<B's>/<C's>`.
         * The bands are the weapon's two ends plus the added part (the attack power share and the flat value, times the
         * multiplier once), the added part divided by three for `third` and whole for `whole`, each cut by the armor.
         * OK when the Felguard stood, the cast answered 255, three damage logs came, one for each Camel and none a crit,
         * all three Camels were inside, the two bands do not touch (the added part's two thirds, about 730 at 3,000 spell
         * power, against a weapon range some 200 wide), and each hit is in `third`: the added part divided among the three
         * and the weapon damage whole on each. The master puts the added part whole on each Camel: each hit is in `whole`
         * and none in `third` (BUG).
         */
        class WarlockLegionStrikePack : public WarlockFelguardScenario
        {
        public:
            WarlockLegionStrikePack() : WarlockFelguardScenario("warlock-legion-strike-pack", 1343, "legion-strike-pack") {}

        protected:
            /// B and C: each three yards across the line from A, on A's side of the Felguard.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, kAcross), std::make_pair(0.0f, -kAcross) };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStrikeMs), Wait(kEndMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const b = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                Creature* const c = st.targets.size() > 2 ? Get(st.targets[2]) : NULL;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kStrikeStep)
                    {
                        reads["cutA"] = Holds(camel, kLegionStrike);
                        reads["cutB"] = Holds(b, kLegionStrike);
                        reads["cutC"] = Holds(c, kLegionStrike);
                        m_rec.Note("the healing cut of Legion Strike on the Camels A, B and C: " + std::to_string(reads["cutA"]) + "/" +
                                   std::to_string(reads["cutB"]) + "/" + std::to_string(reads["cutC"]));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSummonStep)
                {
                    SummonStep(p, reads);
                    return;
                }
                if (k == kEndStep)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }
                if (!b || !c)
                {
                    m_rec.Note("the second or the third Camel did not spawn; nothing is cast");
                    return;
                }

                std::vector<Creature*> camels;
                camels.push_back(camel);
                camels.push_back(b);
                camels.push_back(c);
                StrikeReads strike;
                Pet* pet = ReadyStrike(p, camel, camels, strike, reads);
                if (!pet)
                {
                    return;
                }
                int64 low = 0, high = 0;
                HitBounds(pet, camel, strike, uint32(camels.size()), low, high);
                reads["lowThird"] = low;
                reads["highThird"] = high;
                HitBounds(pet, camel, strike, 1, low, high);
                reads["lowWhole"] = low;
                reads["highWhole"] = high;
                reads["camelA"] = int64(RawOf(camel));
                reads["camelB"] = int64(RawOf(b));
                reads["camelC"] = int64(RawOf(c));
                m_rec.Note("a hit is wanted in " + std::to_string(reads["lowThird"]) + ".." + std::to_string(reads["highThird"]) +
                           " with the added part divided among the three, in " + std::to_string(reads["lowWhole"]) + ".." + std::to_string(reads["highWhole"]) +
                           " with it whole, after the Camel's armor");

                StrikeAt(p, pet, camel, k, reads);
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
                ran = ran && Kept(st, kSummonStep, "stands") == 1 && Kept(st, kStrikeStep, "stands") == 1 && Kept(st, kStrikeStep, "knows") == 1 &&
                      Kept(st, kStrikeStep, "stunned") == 3 && Kept(st, kStrikeStep, "precision") == 1 && Kept(st, kStrikeStep, "denounce") == 1 &&
                      Kept(st, kStrikeStep, "cast") == int64(SPELL_CAST_OK);
                bool const inside = Kept(st, kStrikeStep, "inside") == 3;

                // One log for each Camel, found by its guid; none a crit.
                std::vector<DamageLine> const lines = DamageLogs(kStrikeStep, kLegionStrike);
                uint64 const camels[3] = { uint64(Kept(st, kStrikeStep, "camelA")), uint64(Kept(st, kStrikeStep, "camelB")), uint64(Kept(st, kStrikeStep, "camelC")) };
                int64 hits[3] = { -1, -1, -1 };
                bool crit = false;
                uint32 matched = 0;
                for (DamageLine const& line : lines)
                {
                    for (uint32 i = 0; i < 3; ++i)
                    {
                        if (line.target == camels[i] && hits[i] < 0)
                        {
                            hits[i] = int64(line.Whole());
                            crit = crit || line.crit;
                            ++matched;
                        }
                    }
                }
                bool const logged = lines.size() == 3 && matched == 3 && !crit;

                int64 const lowThird = Kept(st, kStrikeStep, "lowThird");
                int64 const highThird = Kept(st, kStrikeStep, "highThird");
                int64 const lowWhole = Kept(st, kStrikeStep, "lowWhole");
                int64 const highWhole = Kept(st, kStrikeStep, "highWhole");
                bool const banded = lowThird > 0 && highThird >= lowThird && lowWhole > 0 && highWhole >= lowWhole;
                bool const apart = banded && highThird + kSlack < lowWhole - kSlack;
                uint32 inThird = 0, inWhole = 0;
                for (uint32 i = 0; i < 3; ++i)
                {
                    inThird += banded && hits[i] >= lowThird - kSlack && hits[i] <= highThird + kSlack ? 1 : 0;
                    inWhole += banded && hits[i] >= lowWhole - kSlack && hits[i] <= highWhole + kSlack ? 1 : 0;
                }

                auto text = [](int64 hit) { return hit < 0 ? std::string("none") : std::to_string(hit); };
                std::string const value = "legion-strike-pack=hits=" + text(hits[0]) + "/" + text(hits[1]) + "/" + text(hits[2]) + ",third=" +
                                          std::to_string(lowThird) + ".." + std::to_string(highThird) + ",whole=" + std::to_string(lowWhole) + ".." +
                                          std::to_string(highWhole) + ",inThird=" + std::to_string(inThird) + ",inWhole=" + std::to_string(inWhole) +
                                          ",apart=" + (apart ? "1" : "0") + ",inside=" + std::to_string(Kept(st, kStrikeStep, "inside")) + ",cut=" +
                                          std::to_string(Kept(st, kStrikeStep, "cutA")) + "/" + std::to_string(Kept(st, kStrikeStep, "cutB")) + "/" +
                                          std::to_string(Kept(st, kStrikeStep, "cutC"));
                bool const ok = ran && inside && logged && apart && inThird == 3;
                std::string const detail =
                    "Legion Strike (" + U(kLegionStrike) + ") at three Camels within the Felguard's six yards deals the Felguard's weapon damage whole to each and "
                    "its added part, 0.264 of the Felguard's attack power and the second effect's flat value, divided among the three, the Felguard's target "
                    "counted, each times the Felguard's done percent once and less the Camel's armor; the master puts the added part whole on each Camel";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr float kAcross = 3.0f;             ///< B and C stand this many yards either side of A, across the line from the warlock
        };
        /**
         * S1430 `warlock-glyph-of-felguard`: Glyph of Felguard (56246: ADD_PCT_MODIFIER of 5 on the damage, misc 0, class mask
         * [0, 0, 67108864], which names Legion Strike's second effect; `spell_info.py 56246 30213`) put by call on the warlock of
         * the base above (the glyph's aura 56246 on him, him as its caster; lesson 22) whose Felguard (SummonDemon) strikes the
         * Camel twice with Legion Strike (30213) through the pet cast handler, with no glyph and then with it. The weapon damage
         * the roll is made of is pinned: the Felguard's UNIT_FIELD_MINDAMAGE and MAXDAMAGE are both set to the maximum by call
         * right before each strike (after the glyph is put on, which updates the pet), so that the two hits differ by the glyph
         * alone; the Camel is stunned for each strike as 1342 does and the Felguard holds Precision and Denounce. Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned; the step lasts 2.5 s;
         *  2. at 2.8 s: the strike made ready, the weapon pinned, Legion Strike; 3.0 s;
         *  3. at 5.8 s: the glyph put on him, the strike made ready, the weapon pinned, Legion Strike; 3.0 s;
         *  4. at 8.8 s: the Felguard ended.
         *
         * `felguardglyph`: `felguardglyph=hit=<the first hit>/<the second>,ratio=<the second over the first, in thousandths>`.
         * OK when each step has one damage log of 30213 about the Camel and no crit, both casts answered 255 and the ratio is
         * from 1045 to 1055: the glyph makes Legion Strike deal 5 percent more (issue #913's claim: "Glyph of Felguard"; the
         * client's text: "Increases the damage done by your Felguard's Legion Strike by 5%"), the rest of the hit equal. Units:
         * points of damage, thousandths. If the engine ignores the glyph the ratio is 1000: BUG.
         */
        class WarlockGlyphOfFelguard : public WarlockFelguardScenario
        {
        public:
            WarlockGlyphOfFelguard() : WarlockFelguardScenario("warlock-glyph-of-felguard", 1430, "felguardglyph") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStrikeMs), Wait(kStrikeMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = WarlockFelguardScenario::Prints();
                std::vector<SpellPrint> const more = {
                    // 56246: 26 fields, fnv 44408279
                    { 56246, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kGlyphSteps)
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
                if (k == kSummon)
                {
                    SummonStep(p, reads);
                    return;
                }
                if (k == kEnd)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }
                if (k == kSecond)
                {
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                    m_rec.Note("Glyph of Felguard (" + U(kGlyph) + ") put on him by call: " + HolderOf(p, kGlyph));
                }
                StrikeReads strike;
                Pet* pet = ReadyStrike(p, camel, std::vector<Creature*>(1, camel), strike, reads);
                if (!pet)
                {
                    return;
                }
                float const pinned = pet->GetFloatValue(UNIT_FIELD_MAXDAMAGE);
                pet->SetFloatValue(UNIT_FIELD_MINDAMAGE, pinned);
                pet->SetFloatValue(UNIT_FIELD_MAXDAMAGE, pinned);
                reads["camel"] = int64(RawOf(camel));
                m_rec.Note("the Felguard's weapon damage pinned to " + std::to_string(int64(pinned)) + " by call");
                StrikeAt(p, pet, camel, k, reads);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kGlyphSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kGlyphSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kGlyphSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kFirst, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSecond, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSecond, "glyph") == 1;
                std::vector<DamageLine> const first = DamageLogs(kFirst, kLegionStrike);
                std::vector<DamageLine> const second = DamageLogs(kSecond, kLegionStrike);
                bool const one = first.size() == 1 && second.size() == 1 && !first[0].crit && !second[0].crit &&
                                 first[0].target == uint64(Kept(st, kFirst, "camel")) && second[0].target == uint64(Kept(st, kSecond, "camel"));
                int64 const a = one ? int64(first[0].Whole()) : -1;
                int64 const b = one ? int64(second[0].Whole()) : -1;
                int64 const ratio = a > 0 ? (b * 1000 + a / 2) / a : 0;
                bool const ok = ran && one && a > 0 && ratio >= 1045 && ratio <= 1055;
                std::string const value = "felguardglyph=hit=" + (one ? std::to_string(a) : std::string("none")) + "/" + (one ? std::to_string(b) : std::string("none")) +
                                          ",ratio=" + std::to_string(ratio);
                std::string const detail =
                    "Glyph of Felguard (" + U(kGlyph) + ") makes Legion Strike's (" + U(kLegionStrike) + ") hit 5 percent larger with the weapon damage pinned equal";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyph = 56246;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kGlyphSteps = 4;
        };

        /**
         * S1431 `warlock-felguard-axe-toss-pursuit`: the Felguard's Axe Toss (89766: MOD_STUN for 4,000 ms; `spell_info.py
         * 89766`) and Pursuit (30151: a charge, a weapon-damage trigger 30153 and MOD_INCREASE_SPEED of 30 on the Felguard for
         * 6,000 ms) cast at the Camel through the pet cast handler by the Felguard of the base above (SummonDemon; it holds
         * Precision by call), the Camel not otherwise stunned. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned; the step lasts 2.5 s;
         *  2. at 2.8 s: the Felguard set down two yards from the Camel and made to cast Axe Toss; the step lasts 1.0 s;
         *  3. at 3.8 s: the Camel's stun read; the Felguard set down eighteen yards from the Camel and made to cast Pursuit;
         *     the step lasts 1.5 s;
         *  4. at 5.3 s: the Felguard's speed holder read; the step marks the end.
         *  5. at 5.8 s: the Felguard ended.
         *
         * `felguardspecials`: `felguardspecials=axe=<cast>/<the stun's whole duration in ms>/<held>,pursuit=<cast>/<its speed
         * amount>/<its whole duration in ms>`. OK at `axe=255/4000/1,pursuit=255/30/6000` (255 is SPELL_CAST_OK, lesson 13):
         * the stun lasts 4 s (issue #932 "Axe Toss 4 s stun") and Pursuit's speed aura holds 30 percent for 6 s (the
         * client's data; the issue lists Pursuit). The charge's displacement is not read. The master reads the same pet spells:
         * the line is the same on both trees.
         */
        class WarlockFelguardAxeTossPursuit : public WarlockFelguardScenario
        {
        public:
            WarlockFelguardAxeTossPursuit() : WarlockFelguardScenario("warlock-felguard-axe-toss-pursuit", 1431, "felguardspecials") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kTossMs), Wait(kPursuitMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = WarlockFelguardScenario::Prints();
                std::vector<SpellPrint> const more = {
                    // 89766: 26 fields, fnv 8e0a4500
                    { 89766, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30151: 72 fields, fnv f3765307
                    { 30151, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 30153 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 31 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 30153: 26 fields, fnv 394c6047
                    { 30153, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSpecialSteps)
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
                if (k == kSummon)
                {
                    SummonStep(p, reads);
                    return;
                }
                if (k == kEnd)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }
                Pet* pet = p->GetPet();
                if (k == kRead)
                {
                    SpellAuraHolder* holder = pet ? pet->Auras().GetSpellAuraHolder(kPursuit) : NULL;
                    Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_2) : NULL;
                    reads["speed"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                    reads["whole"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    m_rec.Note("the Felguard's Pursuit aura: amount " + std::to_string(reads["speed"]) + ", whole duration " + std::to_string(reads["whole"]) + " ms");
                    return;
                }
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Felguard, or no Camel; nothing is cast");
                    return;
                }
                if (k == kPursuitStep)
                {
                    SpellAuraHolder* stun = camel->Auras().GetSpellAuraHolder(kAxeToss);
                    reads["stun"] = stun ? int64(stun->GetAuraMaxDuration()) : -1;
                    reads["held"] = stun ? 1 : 0;
                    m_rec.Note("the Camel's Axe Toss stun: whole duration " + std::to_string(reads["stun"]) + " ms");
                }
                PutAura(pet, kPrecision);
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                float const away = k == kTossStep ? kBiteYards : kChargeYards;
                float const x = camel->Where().X() - away;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
                uint32 const spell = k == kTossStep ? kAxeToss : kPursuit;
                reads["knows"] = pet->HasSpell(spell) ? 1 : 0;
                reads["cast"] = int64(PetCastAsHandler(p, pet, spell, camel, uint8(k + 1)));
                m_rec.Note("the Felguard knows " + U(spell) + ": " + std::to_string(reads["knows"]) + "; it casts it at the Camel: the pet cast handler answers " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSpecialSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSpecialSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSpecialSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                std::string const value = "felguardspecials=axe=" + std::to_string(Kept(st, kTossStep, "cast")) + "/" + std::to_string(Kept(st, kPursuitStep, "stun")) + "/" +
                                          std::to_string(Kept(st, kPursuitStep, "held")) + ",pursuit=" + std::to_string(Kept(st, kPursuitStep, "cast")) + "/" +
                                          std::to_string(Kept(st, kRead, "speed")) + "/" + std::to_string(Kept(st, kRead, "whole"));
                bool const ok = ran && Kept(st, kTossStep, "knows") == 1 && Kept(st, kPursuitStep, "knows") == 1 && Kept(st, kTossStep, "cast") == int64(SPELL_CAST_OK) &&
                                Kept(st, kPursuitStep, "stun") == 4000 && Kept(st, kPursuitStep, "held") == 1 && Kept(st, kPursuitStep, "cast") == int64(SPELL_CAST_OK) &&
                                Kept(st, kRead, "speed") == 30 && Kept(st, kRead, "whole") == 6000;
                std::string const detail =
                    "the Felguard's Axe Toss (" + U(kAxeToss) + ") stuns the Camel for 4000 ms and its Pursuit (" + U(kPursuit) + ") puts 30 percent speed on it for 6000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAxeToss = 89766;
            static constexpr uint32 kPursuit = 30151;
            static constexpr float kChargeYards = 18.0f;   ///< Pursuit's range is 8 to 25 yards (range index 95) between the bodies' edges (CombatDistanceBetween): 12 read 130, TOO_CLOSE
            static constexpr uint32 kTossMs = 1000;
            static constexpr uint32 kPursuitMs = 1500;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kTossStep = 1;
            static constexpr uint32 kPursuitStep = 2;
            static constexpr uint32 kRead = 3;
            static constexpr uint32 kEnd = 4;
            static constexpr size_t kSpecialSteps = 5;
        };

        /**
         * S1461 `warlock-dark-arts-legion-strike`: Dark Arts rank 3 (85284: its second effect is ADD_PCT_MODIFIER of 15 on the
         * damage, misc 0, class mask [0, 0, 67108864], the mask of Glyph of Felguard's modifier, which names Legion Strike's
         * second effect; `spell_info.py 85284 30213`; issue #932: "Legion Strike ... +15% at rank 3") put by call on the warlock
         * of the base above (the aura 85284 on him, him as its caster; lesson 22) whose Felguard (SummonDemon) strikes the Camel
         * twice with Legion Strike (30213) through the pet cast handler, with no Dark Arts and then with it, as 1430 does with the
         * glyph: the Felguard's weapon damage pinned to its maximum by call before each strike, the Camel stunned, Precision and
         * Denounce on the Felguard. Lesson 5: the bonus is the pet's own, so before each strike the Felguard's own damage bonus of
         * a base of 1000 for Legion Strike (UnitCombat::SpellDamageBonusDone of the Felguard at the Camel, which takes the owner's
         * modifiers through the spell-modifier owner) is read as well as the hit. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned; the step lasts 2.5 s;
         *  2. at 2.8 s: the strike made ready, the weapon pinned, the bonus read, Legion Strike; 3.0 s;
         *  3. at 5.8 s: Dark Arts put on him, the strike made ready, the weapon pinned, the bonus read, Legion Strike; 3.0 s;
         *  4. at 8.8 s: the Felguard ended.
         *
         * `darkartsstrike`: `darkartsstrike=hit=<the first hit>/<the second>,ratio=<the second over the first, in thousandths>,
         * done=<the bonus of 1000 without>/<with>`. OK when each step has one damage log of 30213 about the Camel and no crit,
         * both casts answered 255, the hit ratio lies in 1140 to 1160 thousandths and the pet's own bonus rises by the same ratio
         * (the second over the first of the two bonuses within 1140 to 1160): Dark Arts makes Legion Strike deal 15 percent
         * more. Units: points of damage, thousandths. A ratio of 1000 is the BUG (the modifier does not reach the Felguard).
         */
        class WarlockDarkArtsLegionStrike : public WarlockFelguardScenario
        {
        public:
            WarlockDarkArtsLegionStrike() : WarlockFelguardScenario("warlock-dark-arts-legion-strike", 1461, "darkartsstrike") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kStrikeMs), Wait(kStrikeMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = WarlockFelguardScenario::Prints();
                std::vector<SpellPrint> const more = {
// 85284: 72 fields, fnv 6855e4da
{ 85284, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -750 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 67108864 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 18014398509481984 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kDarkSteps)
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
                if (k == kSummon)
                {
                    SummonStep(p, reads);
                    return;
                }
                if (k == kEnd)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }
                if (k == kSecond)
                {
                    PutAura(p, kDarkArts, p);
                    reads["aura"] = Holds(p, kDarkArts);
                    m_rec.Note("Dark Arts rank 3 (" + U(kDarkArts) + ") put on him by call: " + HolderOf(p, kDarkArts));
                }
                StrikeReads strike;
                Pet* pet = ReadyStrike(p, camel, std::vector<Creature*>(1, camel), strike, reads);
                if (!pet)
                {
                    return;
                }
                float const pinned = pet->GetFloatValue(UNIT_FIELD_MAXDAMAGE);
                pet->SetFloatValue(UNIT_FIELD_MINDAMAGE, pinned);
                pet->SetFloatValue(UNIT_FIELD_MAXDAMAGE, pinned);
                SpellEntry const* info = sSpellStore.LookupEntry(kLegionStrike);
                reads["done"] = info ? int64(pet->Combat().SpellDamageBonusDone(camel, info, 1000, SPELL_DIRECT_DAMAGE)) : -1;
                reads["camel"] = int64(RawOf(camel));
                m_rec.Note("the Felguard's weapon damage pinned to " + std::to_string(int64(pinned)) + " by call; its own damage bonus of 1000 for Legion Strike: " +
                           std::to_string(reads["done"]));
                StrikeAt(p, pet, camel, k, reads);
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kDarkSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kDarkSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kDarkSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kFirst, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSecond, "cast") == int64(SPELL_CAST_OK) && Kept(st, kSecond, "aura") == 1;
                std::vector<DamageLine> const first = DamageLogs(kFirst, kLegionStrike);
                std::vector<DamageLine> const second = DamageLogs(kSecond, kLegionStrike);
                bool const one = first.size() == 1 && second.size() == 1 && !first[0].crit && !second[0].crit &&
                                 first[0].target == uint64(Kept(st, kFirst, "camel")) && second[0].target == uint64(Kept(st, kSecond, "camel"));
                int64 const a = one ? int64(first[0].Whole()) : -1;
                int64 const b = one ? int64(second[0].Whole()) : -1;
                int64 const ratio = a > 0 ? (b * 1000 + a / 2) / a : 0;
                int64 const doneA = Kept(st, kFirst, "done"), doneB = Kept(st, kSecond, "done");
                int64 const doneRatio = doneA > 0 ? (doneB * 1000 + doneA / 2) / doneA : 0;
                bool const ok = ran && one && a > 0 && ratio >= 1140 && ratio <= 1160 && doneRatio >= 1140 && doneRatio <= 1160;
                std::string const value = "darkartsstrike=hit=" + (one ? std::to_string(a) : std::string("none")) + "/" + (one ? std::to_string(b) : std::string("none")) +
                                          ",ratio=" + std::to_string(ratio) + ",done=" + std::to_string(doneA) + "/" + std::to_string(doneB);
                std::string const detail =
                    "Dark Arts rank 3 (" + U(kDarkArts) + ") makes Legion Strike's (" + U(kLegionStrike) + ") hit and the Felguard's own damage bonus 15 percent larger (1140 to 1160 thousandths)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDarkArts = 85284;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kDarkSteps = 4;
        };

        /**
         * S1464 `warlock-felstorm-only`: Felstorm's "no other abilities" aura (89751: its second effect is ALLOW_ONLY_ABILITY, aura
         * 263, with a class mask of its own, `spell_info.py 89751`; issue #932, L16: the Felguard may use no other ability while it
         * whirls; Spell::CheckCasterAuras, SpellChecks.cpp:2094-2105, refuses a spell the aura's mask does not name with
         * SPELL_FAILED_CASTER_AURASTATE) put by call on the Felguard of the base above (SummonDemon; Precision by call), the Camel
         * not otherwise stunned. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Felguard summoned; the step lasts 2.5 s;
         *  2. at 2.8 s: the control: the Felguard set down two yards from the Camel and made to cast Axe Toss (89766; no global
         *     cooldown, so a second spell may follow at once); the step lasts 1.0 s;
         *  3. at 3.8 s: Felstorm put on the Felguard by call (its holder read), then the Felguard made to cast Legion Strike (30213,
         *     never cast before, so no cooldown comes before the aura's check); the step lasts 1.0 s;
         *  4. at 4.8 s: the Felguard ended.
         *
         * `felstormonly`: `felstormonly=control=<the pet cast handler's answer to Axe Toss>,held=<1 when the Felguard holds 89751>/
         * <the aura type of its second effect>,locked=<the answer to Legion Strike under Felstorm>`. OK at `control=255,held=1/263,
         * locked=23` (255 is SPELL_CAST_OK, 23 SPELL_FAILED_CASTER_AURASTATE): the ability outside Felstorm's mask is refused
         * while it runs. An answer of 255 under Felstorm is the BUG (the aura does not limit the pet's casts). The master reads the
         * same engine: the line is the same on both trees.
         */
        class WarlockFelstormOnly : public WarlockFelguardScenario
        {
        public:
            WarlockFelstormOnly() : WarlockFelguardScenario("warlock-felstorm-only", 1464, "felstormonly") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kCastMs), Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = WarlockFelguardScenario::Prints();
                std::vector<SpellPrint> const more = {
                    // 89766: 26 fields, fnv 8e0a4500
                    { 89766, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kOnlySteps)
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
                if (k == kSummon)
                {
                    SummonStep(p, reads);
                    return;
                }
                if (k == kEnd)
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                    return;
                }
                Pet* pet = p->GetPet();
                if (!pet || !camel)
                {
                    m_rec.Note("he has no Felguard, or no Camel; nothing is cast");
                    return;
                }
                PutAura(pet, kPrecision);
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                float const x = camel->Where().X() - kBiteYards;
                float const y = camel->Where().Y();
                pet->NearTeleportTo(x, y, Ground(x, y, camel->Where().Z()), 0.0f);
                if (k == kLocked)
                {
                    PutAura(pet, kFelstorm, pet);
                    SpellAuraHolder* holder = pet->Auras().GetSpellAuraHolder(kFelstorm);
                    Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                    reads["held"] = holder ? 1 : 0;
                    reads["type"] = aura ? int64(aura->GetModifier()->m_auraname) : -1;
                    m_rec.Note("Felstorm (" + U(kFelstorm) + ") put on the Felguard by call: " + (holder ? "held" : "not held") + ", its second effect's aura type " +
                               std::to_string(reads["type"]));
                }
                uint32 const spell = k == kControl ? kAxeToss : kLegionStrike;
                reads["knows"] = pet->HasSpell(spell) ? 1 : 0;
                reads["cast"] = int64(PetCastAsHandler(p, pet, spell, camel, uint8(k + 1)));
                m_rec.Note("the Felguard knows " + U(spell) + ": " + std::to_string(reads["knows"]) + "; it casts it at the Camel: the pet cast handler answers " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kOnlySteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kOnlySteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kOnlySteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                std::string const value = "felstormonly=control=" + std::to_string(Kept(st, kControl, "cast")) + ",held=" + std::to_string(Kept(st, kLocked, "held")) + "/" +
                                          std::to_string(Kept(st, kLocked, "type")) + ",locked=" + std::to_string(Kept(st, kLocked, "cast"));
                bool const ok = ran && Kept(st, kControl, "knows") == 1 && Kept(st, kLocked, "knows") == 1 && Kept(st, kControl, "cast") == int64(SPELL_CAST_OK) &&
                                Kept(st, kLocked, "held") == 1 && Kept(st, kLocked, "type") == int64(SPELL_AURA_ALLOW_ONLY_ABILITY) &&
                                Kept(st, kLocked, "cast") == int64(SPELL_FAILED_CASTER_AURASTATE);
                std::string const detail =
                    "while Felstorm (" + U(kFelstorm) + ") runs the Felguard may cast no ability its aura's mask does not name: Legion Strike (" + U(kLegionStrike) +
                    ") is refused with SPELL_FAILED_CASTER_AURASTATE, where Axe Toss (" + U(kAxeToss) + ") was cast before it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAxeToss = 89766;
            static constexpr uint32 kCastMs = 1000;
            static constexpr uint32 kSummon = 0;
            static constexpr uint32 kControl = 1;
            static constexpr uint32 kLocked = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kOnlySteps = 4;
        };

        /**
         * S1502 `warlock-felguard-summon`: Summon Felguard and its Soulburn instant cast, and the Felguard's spellbook (issue #932,
         * To prove 1, "Summon Felguard and its Soulburn instant cast", "the Felguard's spellbook (Legion Strike 1, Pursuit 15, Axe
         * Toss 20, Felstorm 45)"). Soulburn (74434: 15 s, a Soul Shard, effect 0 ADD_PCT_MODIFIER of -100 on the casting time, misc
         * 10, a class mask whose first word 0x20000000 names Summon Felguard; `spell_info.py 74434 30146`) and Summon Felguard
         * (30146: a cast of 6,000 ms) are cast by a level 85 human warlock with Demonic Embrace's first rank (the Demonology tree the
         * Felguard base stages) and 3 Soul Shards (`StageShards`), by the cast handler as 1306 casts them (`CastAsHandler`), his mana
         * set to its maximum first. The cast time is read right after the call as 1306 reads it (`UnitCasting::GetCurrentSpell(
         * CURRENT_GENERIC_SPELL)->GetCastTime()`; an instant cast has finished and is counted as made when the Felguard stands,
         * -1 for a cast not under way and no demon). Steps, each a wait whose act is named:
         *  1. at 0.3 s: 3 shards, Soulburn; the step lasts 0.7 s;
         *  2. at 1.0 s: Summon Felguard with Soulburn up (its cast time, whether the Felguard stands, whether Soulburn is held after);
         *     the step lasts 2.5 s;
         *  3. at 3.5 s: the Felguard's spellbook read (it knows 30213, 30151, 89766, 89751), the level each spell is learned at in
         *     the pet level-up list of the Felguard family (`sSpellMgr.GetPetLevelupSpellList(CREATURE_FAMILY_FELGUARD)`, a
         *     multimap of level to spell, which `SpellMgrPet.cpp:118-160` fills from the client's SpellLevel); the Felguard ended
         *     (`EndSummonedDemon`), Summon Felguard again with no Soulburn (its cast time); the step lasts 6.5 s, past the cast;
         *  4. at 10.0 s: the Felguard of the plain cast read and ended; the step marks the end.
         *
         * `felguardsummon`: `felguardsummon=soulburn=<cast time ms>/<1 when Soulburn is held after>,next=<the plain cast's cast time,
         * ms>,knows=<four digits, the Felguard's HasSpell of Legion Strike 30213, Pursuit 30151, Axe Toss 89766, Felstorm 89751>,
         * levels=<the four spells' levels in the list, in that order>`. OK at `soulburn=0/0,next=6000,knows=1111,levels=1/15/20/45`:
         * with Soulburn up the summon is instant (the cast time 0 and the Felguard stands) and Soulburn is used up, the next summon
         * takes its whole 6,000 ms and the Felguard stands after it, its spellbook holds the four spells at the client's levels
         * (SpellLevel 1, 15, 20 and 45). Units: milliseconds, counts, levels. The master reads the same client data: the line is the
         * same on both trees.
         */
        class WarlockFelguardSummon : public WarlockFelguardScenario
        {
        public:
            WarlockFelguardSummon() : WarlockFelguardScenario("warlock-felguard-summon", 1502, "felguardsummon") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSummonFelguard, kMasteryPassive, kSoulburn }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulburnMs), Wait(kSummonMs), Wait(kPlainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = WarlockFelguardScenario::Prints();
                std::vector<SpellPrint> const more = {
// 74434: 49 fields, fnv c32df9e6
{ 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93312: 26 fields, fnv 4d8bc7ed
{ 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 30146: 26 fields, fnv 3fecf82e
{ 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                for (SpellPrint const& print : more)
                {
                    bool held = false;
                    for (SpellPrint const& have : prints)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        prints.push_back(print);
                    }
                }
                return prints;
            }

            /// The cast time in ms of the spell in his generic slot (0 right after an instant cast), -1 for none under way.
            static int64 CastingMs(Player const* p)
            {
                Spell const* cast = p->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast ? int64(cast->GetCastTime()) : -1;
            }

            /// The level `spell` is learned at in the Felguard family's pet level-up list; -1 for none.
            static int64 LevelOf(uint32 spell)
            {
                PetLevelupSpellSet const* list = sSpellMgr.GetPetLevelupSpellList(CREATURE_FAMILY_FELGUARD);
                if (!list)
                {
                    return -1;
                }
                for (PetLevelupSpellSet::const_iterator i = list->begin(); i != list->end(); ++i)
                {
                    if (i->second == spell)
                    {
                        return int64(i->first);
                    }
                }
                return -1;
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
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kSoulburnStep)
                {
                    StageShards(*p, 3);
                    reads["cast"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    m_rec.Note("he casts Soulburn: spell " + U(uint32(reads["cast"])) + ", his shards " + U(Shards(*p)) + "; 74434 " + HolderOf(p, kSoulburn));
                }
                else if (k == kSummonStep)
                {
                    reads["held"] = Holds(p, kSoulburn);
                    reads["cast"] = int64(CastAsHandler(p, kSummonFelguard, p, uint8(k + 1)));
                    reads["castMs"] = CastingMs(p);
                    Pet* demon = p->GetPet();
                    reads["stands"] = demon && demon->GetEntry() == kFelguardEntry ? 1 : 0;
                    reads["heldAfter"] = Holds(p, kSoulburn);
                    m_rec.Note("he casts Summon Felguard with 74434 " + std::string(reads["held"] ? "held" : "not held") + ": cast " + U(uint32(reads["cast"])) + ", cast time " +
                               std::to_string(reads["castMs"]) + " ms (-1: none under way), the Felguard " + (reads["stands"] ? "stands" : "does not stand") +
                               ", 74434 after " + (reads["heldAfter"] ? "held" : "gone"));
                }
                else if (k == kPlainStep)
                {
                    Pet* demon = p->GetPet();
                    reads["knowsBits"] = 0;
                    uint32 const spells[4] = { kLegionStrike, kPursuit, kAxeToss, kFelstorm };
                    for (uint32 i = 0; i < 4; ++i)
                    {
                        reads["knowsBits"] = reads["knowsBits"] * 10 + (demon && demon->HasSpell(spells[i]) ? 1 : 0);
                        reads["level" + std::to_string(i)] = LevelOf(spells[i]);
                    }
                    m_rec.Note(std::string("the Felguard ") + (demon ? "stands" : "is not there") + ": it knows [" + std::to_string(reads["knowsBits"]) + "] of Legion Strike, Pursuit, Axe Toss, Felstorm, at levels " +
                               std::to_string(reads["level0"]) + "/" + std::to_string(reads["level1"]) + "/" + std::to_string(reads["level2"]) + "/" + std::to_string(reads["level3"]));
                    EndSummonedDemon(p);
                    reads["cast"] = int64(CastAsHandler(p, kSummonFelguard, p, uint8(k + 1)));
                    reads["castMs"] = CastingMs(p);
                    m_rec.Note("he casts Summon Felguard with no Soulburn: cast " + U(uint32(reads["cast"])) + ", cast time " + std::to_string(reads["castMs"]) + " ms");
                }
                else
                {
                    Pet* demon = p->GetPet();
                    reads["stands"] = demon && demon->GetEntry() == kFelguardEntry ? 1 : 0;
                    EndSummonedDemon(p);
                    m_rec.Note(std::string("the plain summon's Felguard ") + (reads["stands"] ? "stands" : "is not there") + "; ended");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "ran") != 1 || Kept(st, k, "read") != 1)
                    {
                        return "BUG(step " + U(k + 1) + " did not run or was not read)";
                    }
                }
                int64 const soulMs = Kept(st, kSummonStep, "castMs") > 0 ? Kept(st, kSummonStep, "castMs") : (Kept(st, kSummonStep, "stands") == 1 ? 0 : -1);
                int64 const heldAfter = Kept(st, kSummonStep, "heldAfter");
                int64 const nextMs = Kept(st, kPlainStep, "castMs");
                int64 const knows = Kept(st, kPlainStep, "knowsBits");
                std::string const levels = std::to_string(Kept(st, kPlainStep, "level0")) + "/" + std::to_string(Kept(st, kPlainStep, "level1")) + "/" +
                                           std::to_string(Kept(st, kPlainStep, "level2")) + "/" + std::to_string(Kept(st, kPlainStep, "level3"));
                bool const ok = Kept(st, kSoulburnStep, "cast") == int64(kSoulburn) && Kept(st, kSummonStep, "held") == 1 && Kept(st, kSummonStep, "cast") == int64(kSummonFelguard) &&
                                soulMs == 0 && heldAfter == 0 && Kept(st, kPlainStep, "cast") == int64(kSummonFelguard) && nextMs == 6000 && Kept(st, kEnd, "stands") == 1 &&
                                knows == 1111 && levels == "1/15/20/45";
                std::string const value = "felguardsummon=soulburn=" + std::to_string(soulMs) + "/" + std::to_string(heldAfter) + ",next=" + std::to_string(nextMs) +
                                          ",knows=" + std::to_string(knows) + ",levels=" + levels;
                std::string const detail =
                    "with Soulburn (" + U(kSoulburn) + ") up Summon Felguard (" + U(kSummonFelguard) + ") is instant and uses it up, the next takes its whole 6 s, and the Felguard's "
                    "spellbook holds Legion Strike, Pursuit, Axe Toss and Felstorm learned at levels 1, 15, 20 and 45";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburn = 74434;         ///< Soulburn: 15 s, 1 Soul Shard, its first effect takes the casting time of the summons
            static constexpr uint32 kPursuit = 30151;
            static constexpr uint32 kAxeToss = 89766;
            static constexpr uint32 kSoulburnMs = 700;
            static constexpr uint32 kSummonMs = 2500;
            static constexpr uint32 kPlainMs = 6500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kSummonStep = 1;
            static constexpr uint32 kPlainStep = 2;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockFelguardScenarios(Runner& r)
    {
        r.Register(new WarlockLegionStrikeOne());
        r.Register(new WarlockLegionStrikePack());
        r.Register(new WarlockGlyphOfFelguard());
        r.Register(new WarlockFelguardAxeTossPursuit());
        r.Register(new WarlockDarkArtsLegionStrike());
        r.Register(new WarlockFelstormOnly());
        r.Register(new WarlockFelguardSummon());
    }
}
