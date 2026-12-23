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
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockArmsZero.cpp
 * @brief The warlock's last four engine arms, orders 1369 to 1371: the rules the arms held and the classes' files now hold
 * (the Seed of Corruption's count-down and its detonation, Nightfall, Fel Synergy, the classifier and the stacking rules, Create
 * Healthstone and Demonic Empowerment) are proof lines, the same on the master and on the head: the move keeps what each did.
 * Neither file nor scenario names a warlock header, a leaf or a hook-context method: the scenarios read what the engine holds
 * (the Camels' and his holders, his bags, the demon's health, the damage, tick and heal logs) and judge it against the
 * client's own numbers, typed here as local constants quoting their source.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock whose primary tree is Destruction (Bane, 17788 rank 1, the
         * first talent staged, which teaches Fiery Apocalypse 77220 and Cataclysm 84739, both printed), 3000 spell power,
         * Precision (13843, put on him by call, so that no hit can miss) and his spell crit taken to none by Increased Critical
         * Spell (23434, at -100, by call), the Camels each holding Hit Me (100446) from its spawn, the fixture's reads, and
         * steps that are waits whose acts are in ReadOwn: the act of a step reads what the step before left and then does its
         * own. A talent of a tier above the first cannot be the first talent learned (Player::LearnTalent asks for the points
         * of the tiers below it first), so a scenario that stages one teaches it to him as a spell and puts its passive aura
         * on him by call when learning left him without it, as the fire-talent scenarios do.
         */
        class WarlockArmsZeroScenario : public StagedWarlockScenario
        {
        public:
            WarlockArmsZeroScenario(char const* name, int order) : StagedWarlockScenario(name, order, "moved") {}

        protected:
            static constexpr uint32 kBane = 10938;              ///< the Talent.dbc id of Bane (17788 at its first rank): Destruction's first talent
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss
            static constexpr uint32 kHitMe = 100446;            ///< +20% spell hit against its holder, which each Camel holds from its spawn
            static constexpr uint32 kSeed = 27243;              ///< Seed of Corruption: 18 s, 2 s cast, speed 28, effect 1 the threshold
            static constexpr uint32 kDetonation = 27285;        ///< the Seed's detonation: damage within 15 yards of the seeded unit
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kNightfall = 18095;         ///< rank 2: 4 percent a Corruption or Drain Life tick to enter a Shadow Trance
            static constexpr uint32 kShadowTrance = 17941;
            static constexpr uint32 kFelSynergy = 47231;        ///< rank 2: a chance of 100 to heal the demon for 15 percent of the damage he deals
            static constexpr uint32 kFelSynergyHeal = 54181;
            static constexpr uint32 kAgony = 980;
            static constexpr uint32 kDoom = 603;
            static constexpr uint32 kHavoc = 80240;
            static constexpr uint32 kHavocTracker = 85466;
            static constexpr uint32 kCurseOfTheElements = 1490;
            static constexpr uint32 kCurseOfTongues = 1714;
            static constexpr uint32 kCurseOfWeakness = 702;
            static constexpr uint32 kCurseOfExhaustion = 18223;
            static constexpr uint32 kFelArmor = 28176;
            static constexpr uint32 kDemonArmor = 687;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kCreateHealthstone = 6201;
            static constexpr uint32 kStone = 5512;              ///< the stone Create Healthstone makes
            static constexpr uint32 kDemonicEmpowerment = 47193;
            static constexpr uint32 kImpBuff = 54444;           ///< the Imp's Demonic Empowerment: a heal of 30 percent of its health
            static constexpr int32 kSpellPower = 3000;
            static constexpr float kBesideYards = 8.0f;         ///< B stands this many yards beside A, inside the detonation's 15

            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 0 } };
            }

            int32 SpellPower() const override { return kSpellPower; }
            uint32 TargetAura() const override { return kHitMe; }

            /// The passive spells he is taught whose aura he is given by call when learning left him without it.
            virtual std::vector<uint32> PassiveSpells() const { return std::vector<uint32>(); }

            /// Precision and the crit aura put on him, the talents' passive auras noted.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) + " at -100: " +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 passive : PassiveSpells())
                {
                    bool const taught = p.Auras().HasAura(passive);
                    if (!taught)
                    {
                        PutAura(&p, passive);
                    }
                    m_rec.Note("his " + U(passive) + (taught ? " came with the spells he is taught" : " put on him by call") + ": " + HolderOf(&p, passive));
                }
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

            /// 1 when `unit` holds the aura `spell` cast by `caster`, else 0.
            static int64 HoldsOwn(Unit const* unit, uint32 spell, ObjectGuid caster)
            {
                return unit && unit->Auras().GetSpellAuraHolder(spell, caster) ? 1 : 0;
            }

            /// How many of `spells` `unit` holds of `caster`'s.
            static int64 CountOwn(Unit const* unit, std::vector<uint32> const& spells, ObjectGuid caster)
            {
                int64 count = 0;
                for (uint32 spell : spells)
                {
                    count += HoldsOwn(unit, spell, caster);
                }
                return count;
            }

            /// His cast of `spell` at `target` as the cast handler takes it (CastAsHandler), his mana set to its maximum and
            /// the spell's cooldown taken off first; the spell it answered.
            int64 Cast(Player* p, uint32 spell, Unit* target, uint32 k)
            {
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(spell, true);
                return int64(CastAsHandler(p, spell, target, uint8(k + 1)));
            }

            /// The first heal log of `spell` in step k's windows into `out`; whether there was one.
            bool HealLogOf(uint32 k, uint32 spell, Trace::SpellHealLog& out) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == spell)
                    {
                        out = log;
                        return true;
                    }
                }
                return false;
            }

            /// The amount of the first damage log of `spell` in step k's windows; -1 when there is none.
            int64 FirstHit(uint32 k, uint32 spell) const
            {
                std::vector<std::string> const hits = HitAmounts(k, spell);
                return hits.empty() ? -1 : int64(std::atoll(hits[0].c_str()));
            }

            /// The Seed's threshold on `camel`: the amount of the dummy aura of its second effect; -1 when it holds no Seed of his.
            static int64 ThresholdOn(Unit* camel, ObjectGuid caster)
            {
                SpellAuraHolder* holder = camel ? camel->Auras().GetSpellAuraHolder(kSeed, caster) : NULL;
                Aura* dummy = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                return dummy ? int64(dummy->GetModifier()->m_amount) : -1;
            }

            /// The prints of every spell the three scenarios reach.
            static std::vector<SpellPrint> ArmsZeroPrints()
            {
                return {
                    // 17788: 26 fields, fnv 1f059552
                    { 17788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 77220: 49 fields, fnv 918c3c52
                    { 77220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1068289229 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", 36311096629395716 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 84739: 26 fields, fnv c3c963f6
                    { 84739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 27243: 49 fields, fnv 9711ed91
                    { 27243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050253722 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043314665 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 27285: 26 fields, fnv 05a2c036
                    { 27285, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1047180136 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 172: 49 fields, fnv d737c349
                    { 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18095: 26 fields, fnv 1105c73d
                    { 18095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 17941: 26 fields, fnv c414789c
                    { 17941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47231: 26 fields, fnv 2722ff9b
                    { 47231, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54181: 26 fields, fnv 4d0666bf
                    { 54181, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 80240: 26 fields, fnv 9089ac08
                    { 80240, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1036831949 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85466: 26 fields, fnv 91e2cc0e
                    { 85466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1490: 72 fields, fnv 4bc3085d
                    { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 1714: 49 fields, fnv 8c2ef312
                    { 1714, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 28176: 72 fields, fnv 19479195
                    { 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 687: 72 fields, fnv bbe928b8
                    { 687, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 118 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 6201: 26 fields, fnv 2c4aaf6e
                    { 6201, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47193: 26 fields, fnv 4811224d
                    { 47193, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 54444: 26 fields, fnv 2589c250
                    { 54444, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 100446: 72 fields, fnv d831e1e8
                    { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };

        /**
         * S1369 `warlock-seed-nightfall-synergy-moved`: the Seed's count-down and detonation, Nightfall and Fel Synergy, which
         * the engine's dummy-proc arm held and the class files hold now. A level 85 human warlock taught Nightfall (rank 2,
         * 18095) and Fel Synergy (rank 2, 47231), Camel A ten yards ahead of him and Camel B eight yards beside it. Steps, each
         * a wait whose act is named:
         *  1. at 0.3 s: a Seed of Corruption at A (2 s and the flight of 10 yards at 28 yards a second);   the step lasts 3.2 s;
         *  2. at 3.5 s: the Seed has landed (held, its threshold read), A's and B's health set to their maximum by call, then
         *     a Shadow Bolt at A (3 s and the flight), whose hit takes the Seed over its threshold;           the step lasts 2.7 s;
         *  3. at 6.2 s: the threshold read again, after the Seed's first tick (about 5.7 s) and before the Shadow Bolt lands
         *     (about 6.8 s): the tick counted down off it, the Seed still held;                                the step lasts 1.8 s;
         *  4. at 8.0 s: the Seed gone and the detonation's damage logs (which fell in steps 2 and 3's windows) read, then a
         *     Corruption at A (instant, 18 s, a tick every 3 s), with Nightfall's rolls on its six ticks;     the step lasts 19.5 s;
         *  5. at 27.5 s: the Corruption's ticks and the Shadow Trances counted, then the Felhunter made by its summon, its
         *     health set to half by call, A's to its maximum, and a Shadow Bolt at A;                          the step lasts 4.5 s;
         *  6. at 32.0 s: the Fel Synergy heal read, the Felhunter's health; then the demon is ended;       the step lasts 1 s.
         *
         * `moved=seed=detonated=<1 when A holds no Seed of his and the Shadow Bolt was over its threshold>,hitB=<1 when
         * the detonation's two damage logs (A and B, both his own) came and B lost health>;trance=<the Shadow Trances he
         * entered>/<the Corruption's ticks>;synergy=<the heal of 54181 on the Felhunter>/<15 percent of the Shadow Bolt's
         * hit>`. OK at `seed=detonated=1,hitB=1;trance=<n>/6;synergy=<h>/<h>`, the heal equal to the share within 1: the
         * Seed counts the damage down and detonates at the threshold with its caster as the damage's caster (the detonation
         * strikes each Camel within 15 yards of the seeded one), Nightfall's rolls are printed and not judged (4 percent
         * of a tick, a random roll), and Fel Synergy heals the demon for 15 percent of his hit. The master's arm does the
         * same and the head's rows do: the same line on both.
         */
        class WarlockSeedNightfallSynergyMoved : public WarlockArmsZeroScenario
        {
        public:
            WarlockSeedNightfallSynergyMoved() : WarlockArmsZeroScenario("warlock-seed-nightfall-synergy-moved", 1369) {}

        protected:
            std::vector<uint32> Spells() const override { return { kSeed, kShadowBolt, kCorruption, kNightfall, kFelSynergy }; }
            std::vector<uint32> PassiveSpells() const override { return { kNightfall, kFelSynergy }; }
            bool Heals() const override { return true; }

            /// B: beside A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSeedMs), Wait(kBoltMs), Wait(kTickReadMs), Wait(kCorruptionMs), Wait(kSynergyMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = ArmsZeroPrints();
                AppendDemonPrints(prints, DEMON_FELHUNTER);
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
                ObjectGuid const own = p->GetObjectGuid();
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                if (k == kSeedStep)
                {
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts Seed of Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kBoltStep)
                {
                    reads["landed"] = HoldsOwn(a, kSeed, own);
                    reads["threshold"] = ThresholdOn(a, own);
                    a->SetHealth(a->GetMaxHealth());
                    b->SetHealth(b->GetMaxHealth());
                    reads["bHealthBefore"] = int64(b->GetHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("the Seed on A: " + std::string(reads["landed"] ? "held" : "not held") + ", its threshold " + std::to_string(reads["threshold"]) +
                               " (-1 for no Seed); both Camels' health set to their maximum by call; he casts Shadow Bolt at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kTickReadStep)
                {
                    reads["midLanded"] = HoldsOwn(a, kSeed, own);
                    reads["midThreshold"] = ThresholdOn(a, own);
                    m_rec.Note("after the Seed's first tick, before the Shadow Bolt lands: the Seed on A " +
                               std::string(reads["midLanded"] ? "held" : "not held") + ", its threshold " + std::to_string(reads["midThreshold"]));
                }
                else if (k == kCorruptionStep)
                {
                    reads["seedGone"] = HoldsOwn(a, kSeed, own) ? 0 : 1;
                    reads["hits"] = int64(HitAmounts(kBoltStep, kDetonation).size() + HitAmounts(kTickReadStep, kDetonation).size());
                    int64 const boltEarly = FirstHit(kBoltStep, kShadowBolt);
                    reads["bolt"] = boltEarly >= 0 ? boltEarly : FirstHit(kTickReadStep, kShadowBolt);
                    reads["bHurt"] = int64(b->GetHealth()) < Kept(st, kBoltStep, "bHealthBefore") ? 1 : 0;
                    a->SetHealth(a->GetMaxHealth());
                    reads["cast"] = Cast(p, kCorruption, camel, k);
                    m_rec.Note("the Seed on A: " + std::string(reads["seedGone"] ? "gone" : "held") + "; the detonation's damage logs in steps 2 and 3's windows " +
                               std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) + " (-1 for none); B's health " +
                               (reads["bHurt"] ? "fell" : "did not fall") + "; he casts Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSynergyStep)
                {
                    reads["ticks"] = int64(TickAmounts(kCorruptionStep, kCorruption).size());
                    Pet* demon = SummonDemon(*p, DEMON_FELHUNTER);
                    reads["demon"] = demon && demon->GetEntry() == DemonEntry(DEMON_FELHUNTER) ? 1 : 0;
                    if (demon)
                    {
                        demon->SetHealth(demon->GetMaxHealth() / 2);
                        reads["demonBefore"] = int64(demon->GetHealth());
                        reads["demonMax"] = int64(demon->GetMaxHealth());
                    }
                    a->SetHealth(a->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("Corruption's ticks in step 3's windows: " + std::to_string(reads["ticks"]) + "; the Felhunter made by its summon: " +
                               (reads["demon"] ? "yes" : "no") + ", its health " + std::to_string(reads["demonBefore"]) + " of " + std::to_string(reads["demonMax"]) +
                               " set to half by call; he casts Shadow Bolt at A: cast " + U(uint32(reads["cast"])));
                }
                else
                {
                    Trace::SpellHealLog heal;
                    bool const healed = HealLogOf(kSynergyStep, kFelSynergyHeal, heal);
                    reads["healed"] = healed ? 1 : 0;
                    reads["heal"] = healed ? int64(heal.heal) + int64(heal.absorb) : 0;
                    reads["hit"] = FirstHit(kSynergyStep, kShadowBolt);
                    Pet* demon = p->GetPet();
                    reads["demonAfter"] = demon ? int64(demon->GetHealth()) : -1;
                    m_rec.Note(std::string("Fel Synergy's heal (") + U(kFelSynergyHeal) + ") in step 4's windows: " + (healed ? std::to_string(reads["heal"]) : "none") +
                               "; the Shadow Bolt's hit " + std::to_string(reads["hit"]) + "; the Felhunter's health after: " + std::to_string(reads["demonAfter"]));
                    EndSummonedDemon(p);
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
                ran = ran && Kept(st, kSeedStep, "cast") == int64(kSeed) && Kept(st, kBoltStep, "cast") == int64(kShadowBolt) &&
                      Kept(st, kCorruptionStep, "cast") == int64(kCorruption) && Kept(st, kSynergyStep, "cast") == int64(kShadowBolt) &&
                      Kept(st, kSynergyStep, "demon") == 1;

                // the count-down: the Seed's first tick lowered the threshold without detonating it, and the Shadow Bolt's hit
                // took what was left
                int64 const threshold = Kept(st, kBoltStep, "threshold");
                int64 const left = Kept(st, kTickReadStep, "midThreshold");
                bool const countedDown = Kept(st, kTickReadStep, "midLanded") == 1 && left > 0 && left < threshold;
                int64 const bolt = Kept(st, kCorruptionStep, "bolt");
                bool const detonated = Kept(st, kBoltStep, "landed") == 1 && threshold > 0 && countedDown && bolt >= left &&
                                       Kept(st, kCorruptionStep, "seedGone") == 1;
                bool const hitB = Kept(st, kCorruptionStep, "hits") == 2 && Kept(st, kCorruptionStep, "bHurt") == 1;

                // Shadow Trances: the SPELL_GO packets of 17941 in the Corruption step's windows (a roll of 4 percent a tick).
                int64 trance = 0;
                if (kCorruptionStep < st.seen.size())
                {
                    std::vector<uint32> const& fired = st.seen[kCorruptionStep].triggered;
                    trance = int64(std::count(fired.begin(), fired.end(), kShadowTrance));
                }
                int64 const ticks = Kept(st, kSynergyStep, "ticks");

                int64 const heal = Kept(st, kEndStep, "heal");
                int64 const hit = Kept(st, kEndStep, "hit");
                int64 const share = hit > 0 ? hit * kFelSynergyPercent / 100 : -1;
                bool const synergy = Kept(st, kEndStep, "healed") == 1 && share > 0 && std::llabs(heal - share) <= 1 &&
                                     Kept(st, kEndStep, "demonAfter") > Kept(st, kSynergyStep, "demonBefore");

                bool const ok = ran && detonated && hitB && ticks == 6 && synergy;
                std::string const value = std::string("moved=seed=detonated=") + (detonated ? "1" : "0") + ",left=" + std::to_string(left) + "/" + std::to_string(threshold) + ",hitB=" + (hitB ? "1" : "0") + ";trance=" +
                                          std::to_string(trance) + "/" + std::to_string(ticks) + ";synergy=" + std::to_string(heal) + "/" + std::to_string(share);
                std::string const detail =
                    "a Seed of Corruption (" + U(kSeed) + ") counts the damage its Camel takes off the dummy effect (its own first tick lowers the threshold, read between the tick and the bolt) and detonates (" + U(kDetonation) +
                    ") for its caster at its threshold, the detonation's two damage logs (the seeded Camel and the one beside it) his own; Nightfall (" +
                    U(kNightfall) + ") rolls on each of the Corruption's six ticks (printed, not judged); Fel Synergy (" + U(kFelSynergy) + ") heals the " +
                    "demon (" + U(kFelSynergyHeal) + ") for " + std::to_string(kFelSynergyPercent) + " percent of his Shadow Bolt's hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int64 kFelSynergyPercent = 15;     ///< 47231's first effect
            static constexpr uint32 kSeedMs = 3200;             ///< the Seed at 0.3 s: 2 s and the flight, landed by 3.5 s
            static constexpr uint32 kBoltMs = 2700;             ///< the Shadow Bolt at 3.5 s: 3 s and the flight, so it lands in the next step
            static constexpr uint32 kTickReadMs = 1800;         ///< the read at 6.2 s: after the Seed's first tick (landed about 2.7 s, +3 s), before the bolt lands (about 6.8 s)
            static constexpr uint32 kCorruptionMs = 19500;      ///< Corruption at 8.0 s: six ticks in its 18 s
            static constexpr uint32 kSynergyMs = 4500;          ///< the Shadow Bolt at 27.5 s, landed by 32.0 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kSeedStep = 0;
            static constexpr uint32 kBoltStep = 1;
            static constexpr uint32 kTickReadStep = 2;
            static constexpr uint32 kCorruptionStep = 3;
            static constexpr uint32 kSynergyStep = 4;
            static constexpr uint32 kEndStep = 5;
        };

        /**
         * S1370 `warlock-classifier-stacking-moved`: the classifier and the stacking rules, which the engine's warlock cases
         * held and two tables of ids hold now. A level 85 human warlock taught the banes, curses, armors and DoTs below, one
         * Camel ten yards ahead of him. Each step acts by casting one spell of his (a cast of 3.2 s in all, whatever its
         * time) and reads, at its act, what the step before left; the cast spells in their order:
         *  1. Bane of Agony at the Camel;        2. Bane of Havoc: one bane of his on the Camel (banes);
         *  3. Curse of the Elements;             4. Curse of Tongues: one curse of his on the Camel (curses);
         *  5. Fel Armor on himself;              6. Demon Armor: one armor on him (armors);
         *  7. Immolate at the Camel;             8. Unstable Affliction: Immolate and Unstable Affliction are one rule of one
         *     kind (`SPELL_UA_IMMOLATE`: one of the kind per caster per target), so one of the two stays (uaImmolate);
         *  9. then, his auras taken off the Camel by call: Corruption;    10. Unstable Affliction;    11. Bane of Agony:
         *     the three stand together (corruptionUaAgony);                12. Seed of Corruption: it takes his Corruption off
         *     the Camel (corruptionAfterSeed), the Seed held.
         *
         * `moved=banes=<his banes on the Camel>,curses=<his curses>,armors=<his armors on him>,uaImmolate=<of Immolate and Unstable
         * Affliction>,corruptionUaAgony=<of Corruption, Unstable Affliction and Agony>,corruptionAfterSeed=<his Corruption
         * after the Seed>`. OK at `banes=1,curses=1,armors=1,uaImmolate=1,corruptionUaAgony=3,corruptionAfterSeed=0` (and the Seed
         * held): the same line on both trees.
         */
        class WarlockClassifierStackingMoved : public WarlockArmsZeroScenario
        {
        public:
            WarlockClassifierStackingMoved() : WarlockArmsZeroScenario("warlock-classifier-stacking-moved", 1370) {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kAgony, kHavoc, kCurseOfTheElements, kCurseOfTongues, kFelArmor, kDemonArmor, kImmolate, kUnstableAffliction,
                         kCorruption, kSeed };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kActs; ++k)
                {
                    steps.push_back(Wait(kActMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ArmsZeroPrints(); }

            /// The spells of his that the groups of the line count.
            static std::vector<uint32> Banes() { return { kDoom, kAgony, kHavoc }; }
            static std::vector<uint32> Curses() { return { kCurseOfWeakness, kCurseOfTheElements, kCurseOfTongues, kCurseOfExhaustion }; }
            static std::vector<uint32> Armors() { return { kDemonArmor, kFelArmor }; }
            static std::vector<uint32> UaImmolate() { return { kImmolate, kUnstableAffliction }; }
            static std::vector<uint32> ThreeDots() { return { kCorruption, kUnstableAffliction, kAgony }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k > kActs || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                ObjectGuid const own = p->GetObjectGuid();

                // What the cast of step k-1 left, kept under every group's name: the line takes each from the step it belongs to.
                reads["banes"] = CountOwn(camel, Banes(), own);
                reads["curses"] = CountOwn(camel, Curses(), own);
                reads["armors"] = CountOwn(p, Armors(), own);
                reads["uaImmolate"] = CountOwn(camel, UaImmolate(), own);
                reads["corruptionUaAgony"] = CountOwn(camel, ThreeDots(), own);
                reads["corruption"] = HoldsOwn(camel, kCorruption, own);
                reads["seed"] = HoldsOwn(camel, kSeed, own);
                m_rec.Note("after the cast before: his banes on the Camel " + std::to_string(reads["banes"]) + ", curses " + std::to_string(reads["curses"]) +
                           ", armors on him " + std::to_string(reads["armors"]) + ", Immolate and Unstable Affliction " + std::to_string(reads["uaImmolate"]) +
                           ", Corruption, Unstable Affliction and Agony " + std::to_string(reads["corruptionUaAgony"]) + ", Corruption " +
                           std::to_string(reads["corruption"]) + ", Seed " + std::to_string(reads["seed"]));
                if (k == kActs)
                {
                    return;
                }

                if (k == kCorruptionAct)
                {
                    // The Camel's auras of his taken off by call: the second group begins on a clean Camel.
                    for (uint32 spell : { kAgony, kHavoc, kDoom, kCurseOfTheElements, kCurseOfTongues, kImmolate, kUnstableAffliction })
                    {
                        camel->Auras().RemoveAurasByCasterSpell(spell, own);
                    }
                    m_rec.Note("his auras taken off the Camel by call");
                }
                uint32 const spell = kSpells[k];
                bool const onSelf = spell == kFelArmor || spell == kDemonArmor;
                reads["cast"] = Cast(p, spell, onSelf ? static_cast<Unit*>(p) : static_cast<Unit*>(camel), k);
                m_rec.Note("he casts " + U(spell) + (onSelf ? " at himself" : " at the Camel") + ": cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kActs + 1)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kActs + 1)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k <= kActs; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                for (uint32 k = 0; k < kActs; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kSpells[k]);
                }

                // The step after a cast reads what the cast left: Havoc is the second cast (read at step 3), Tongues the fourth
                // (step 5), Demon Armor the sixth (step 7), Unstable Affliction the eighth (step 9), Agony the eleventh (step 12),
                // the Seed the twelfth (the end).
                int64 const banes = Kept(st, 2, "banes");
                int64 const curses = Kept(st, 4, "curses");
                int64 const armors = Kept(st, 6, "armors");
                int64 const uaImmolate = Kept(st, 8, "uaImmolate");
                int64 const three = Kept(st, 11, "corruptionUaAgony");
                int64 const corruptionAfterSeed = Kept(st, kActs, "corruption");
                int64 const seedHeld = Kept(st, kActs, "seed");
                bool const ok = ran && banes == 1 && curses == 1 && armors == 1 && uaImmolate == 1 && three == 3 && corruptionAfterSeed == 0 && seedHeld == 1;
                std::string const value = "moved=banes=" + std::to_string(banes) + ",curses=" + std::to_string(curses) + ",armors=" + std::to_string(armors) +
                                          ",uaImmolate=" + std::to_string(uaImmolate) + ",corruptionUaAgony=" + std::to_string(three) +
                                          ",corruptionAfterSeed=" + std::to_string(corruptionAfterSeed);
                std::string const detail =
                    "a warlock holds one bane and one curse of his on a target (Agony then Havoc, the Elements then Tongues), one armor (Fel Armor then Demon Armor), " +
                    std::string("one of Immolate and Unstable Affliction (one rule of one kind per caster per target), Corruption, Unstable Affliction and Agony all three, ") +
                    "and a Seed of Corruption takes his Corruption off the target";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 3200;              ///< a step: the longest cast (2 s and its flight) lands inside it
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kActs = 12;                 ///< the casts; step kActs reads the last
            static constexpr uint32 kCorruptionAct = 8;         ///< the act that begins the second group
            static constexpr uint32 kSpells[12] = { kAgony, kHavoc, kCurseOfTheElements, kCurseOfTongues, kFelArmor, kDemonArmor, kImmolate,
                                                    kUnstableAffliction, kCorruption, kUnstableAffliction, kAgony, kSeed };
        };

        /**
         * S1371 `warlock-healthstone-empowerment-moved`: Create Healthstone (6201) makes a Minor Healthstone (5512) and
         * Demonic Empowerment (47193) has the demon cast its own buff, which the engine's script-effect switch held and the
         * class files hold now. A level 85 human warlock taught both spells. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Create Healthstone at himself (a cast of 3 s);                                      the step lasts 3.5 s;
         *  2. at 3.8 s: the stone read in his bags, then the Imp made by its summon, its health set to a fifth
         *     by call and Demonic Empowerment cast, whose cast time is none;                                  the step lasts 2.5 s;
         *  3. at 6.3 s: the Imp's heal (the SMSG_SPELLHEALLOG of 54444) read, its health, the demon ended.   the step lasts 1 s.
         *
         * `moved=stones=<the Healthstones in his bags>,empowerment=heal=<1 when the Imp's heal came>,caster=<imp when its
         * caster was the Imp itself, else other>`. OK at `stones=1,empowerment=heal=1,caster=imp`: the same line on both
         * trees (the master's switch gives the stone and has the Imp cast its buff at itself: the move keeps both).
         */
        class WarlockHealthstoneEmpowermentMoved : public WarlockArmsZeroScenario
        {
        public:
            WarlockHealthstoneEmpowermentMoved() : WarlockArmsZeroScenario("warlock-healthstone-empowerment-moved", 1371) {}

        protected:
            std::vector<uint32> Spells() const override { return { kCreateHealthstone, kDemonicEmpowerment }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStoneMs), Wait(kEmpowerMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = ArmsZeroPrints();
                AppendDemonPrints(prints, DEMON_IMP);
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
                if (k == kStoneStep)
                {
                    reads["cast"] = Cast(p, kCreateHealthstone, p, k);
                    m_rec.Note("he casts Create Healthstone at himself: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kEmpowerStep)
                {
                    reads["stones"] = int64(p->GetInventoryMgr().GetItemCount(kStone));
                    Pet* imp = SummonDemon(*p, DEMON_IMP);
                    reads["demon"] = imp && imp->GetEntry() == DemonEntry(DEMON_IMP) ? 1 : 0;
                    if (imp)
                    {
                        imp->SetHealth(imp->GetMaxHealth() / 5);
                        reads["impBefore"] = int64(imp->GetHealth());
                        reads["impMax"] = int64(imp->GetMaxHealth());
                    }
                    reads["cast"] = Cast(p, kDemonicEmpowerment, p, k);
                    m_rec.Note("the Healthstones in his bags: " + std::to_string(reads["stones"]) + "; the Imp made by its summon: " + (reads["demon"] ? "yes" : "no") +
                               ", its health " + std::to_string(reads["impBefore"]) + " of " + std::to_string(reads["impMax"]) +
                               " set to a fifth by call; he casts Demonic Empowerment: cast " + U(uint32(reads["cast"])));
                }
                else
                {
                    Trace::SpellHealLog heal;
                    bool const healed = HealLogOf(kEmpowerStep, kImpBuff, heal);
                    reads["healed"] = healed ? 1 : 0;
                    reads["heal"] = healed ? int64(heal.heal) + int64(heal.absorb) : 0;
                    reads["byImp"] = healed && heal.caster == heal.target && heal.caster != m_rec.Roles().self ? 1 : 0;
                    Pet* imp = p->GetPet();
                    reads["impAfter"] = imp ? int64(imp->GetHealth()) : -1;
                    m_rec.Note(std::string("the Imp's heal (") + U(kImpBuff) + ") in step 2's windows: " + (healed ? std::to_string(reads["heal"]) : "none") + ", cast by " +
                               (reads["byImp"] ? "the Imp itself" : "another unit") + "; the Imp's health after: " + std::to_string(reads["impAfter"]));
                    EndSummonedDemon(p);
                }
                (void)camel;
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
                ran = ran && Kept(st, kStoneStep, "cast") == int64(kCreateHealthstone) && Kept(st, kEmpowerStep, "cast") == int64(kDemonicEmpowerment) &&
                      Kept(st, kEmpowerStep, "demon") == 1;
                int64 const stones = Kept(st, kEmpowerStep, "stones");
                bool const healed = Kept(st, kEndStep, "healed") == 1 && Kept(st, kEndStep, "heal") > 0 &&
                                    Kept(st, kEndStep, "impAfter") > Kept(st, kEmpowerStep, "impBefore");
                bool const byImp = Kept(st, kEndStep, "byImp") == 1;
                bool const ok = ran && stones == 1 && healed && byImp;
                std::string const value = "moved=stones=" + std::to_string(stones) + ",empowerment=heal=" + (healed ? "1" : "0") + ",caster=" + (byImp ? "imp" : "other");
                std::string const detail =
                    "Create Healthstone (" + U(kCreateHealthstone) + ") puts one Minor Healthstone (" + U(kStone) + ") in his bags, and Demonic Empowerment (" +
                    U(kDemonicEmpowerment) + ") has the Imp cast its own buff (" + U(kImpBuff) + ", a heal of 30 percent of its health) at itself";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStoneMs = 3500;            ///< Create Healthstone at 0.3 s: a cast of 3 s
            static constexpr uint32 kEmpowerMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kStoneStep = 0;
            static constexpr uint32 kEmpowerStep = 1;
            static constexpr uint32 kEndStep = 2;
        };
    }

    void RegisterWarlockArmsZeroScenarios(Runner& r)
    {
        r.Register(new WarlockSeedNightfallSynergyMoved());
        r.Register(new WarlockClassifierStackingMoved());
        r.Register(new WarlockHealthstoneEmpowermentMoved());
    }
}
