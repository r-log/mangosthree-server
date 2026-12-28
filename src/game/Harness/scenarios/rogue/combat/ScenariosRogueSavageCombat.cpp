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
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueSavageCombat.cpp
 * @brief The scenarios of Savage Combat (3003, 3004, 3066): the debuff while a lasting poison is on the target, beside
 * other debuffs, and with two rogues of one rank.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kTalent = 58413;           ///< rank 2
        constexpr uint32 kSavage = 58683;           ///< 4%, of 58413
        constexpr uint32 kSavageWeak = 58684;       ///< 2%, of 51682
        constexpr uint32 kDeadlyAura = 2818;
        constexpr uint32 kCripplingAura = 3409;
        constexpr uint32 kWoundAura = 13218;
        constexpr uint32 kInstantStrike = 8680;
        constexpr uint32 kMindNumbingAura = 5760;
        constexpr uint32 kDaggerSkill = 1180;

        /**
         * What the two Savage Combat scenarios share: a level 85 orc Combat rogue with 58413, his poisons cast from a
         * poisoned main hand (the event of the item), their rolls forced, and the debuff read on the Camel.
         */
        class RogueSavageScenario : public RogueProofScenario
        {
        public:
            RogueSavageScenario(char const* name, int order) : RogueProofScenario(name, order, "rogueSavageCombat") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kTalent });
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kCombat, {
// 58413: 49 fields, fnv 18aabb24
{ 58413, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.EffectTriggerSpell", 58683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51682: 49 fields, fnv 3fcb29cd
{ 51682, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.EffectTriggerSpell", 58684 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58683: 26 fields, fnv 0e05014a
{ 58683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58684: 26 fields, fnv 71e8e8ec
{ 58684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3409: 26 fields, fnv 19564556
{ 3409, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5760: 26 fields, fnv 0299830b
{ 5760, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13218: 49 fields, fnv ba656855
{ 13218, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 17 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81130: 26 fields, fnv 8231c667
{ 81130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            /// `spell` of `caster` cast at `target` from his main hand bearing `enchant`, landing and no critical
            /// strike; the hand is left without poison.
            void PoisonFrom(Player& caster, Unit& target, uint32 enchant, uint32 spell)
            {
                m_staged = m_staged && PoisonWeapon(caster, EQUIPMENT_SLOT_MAINHAND, enchant);
                Item* weapon = caster.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (weapon && info)
                {
                    DropForced();
                    ArmPoison(caster, Combat::ForcedOutcome::Hit);
                    caster.CastSpell(&target, info, true, weapon);
                    DropForced();
                }
                NoPoison(caster);
            }

            /// The amount of `spell` on `unit`, of any caster; 0 without it.
            static int64 Amount(Unit const& unit, uint32 spell)
            {
                return std::max(AmountOf(unit, spell, EFFECT_INDEX_0), 0);
            }

            /// Every lasting poison off the Camel, and its health full.
            static void Clean(Creature& camel)
            {
                for (uint32 spell : { kDeadlyAura, kCripplingAura, kMindNumbingAura, kWoundAura })
                {
                    camel.Auras().RemoveAurasDueToSpell(spell);
                }
                camel.SetHealth(camel.GetMaxHealth());
            }

            /// A rogue friend with a dagger in his main hand; NULL when he could not be staged.
            Player* RogueFriend()
            {
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (mate)
                {
                    mate->learnSpell(kDaggerSkill, false);
                    if (!GiveWeapon(*mate, kDagger))
                    {
                        return NULL;
                    }
                }
                return mate;
            }

            bool m_staged = true;               ///< false when a friend, a weapon or a cast did not come about
        };

        /**
         * S3003 `rogue-savage-combat`: the amount of 58683 on the Camel. `deadly`: Deadly Poison. `left`: Crippling
         * beside it and Deadly taken off. `none`: Crippling off too. `wound`: with Wound Poison, and after its time was
         * set to 500 ms. `envenom`: with five Deadly doses, and after an Envenom with 5 points. `instant`: Instant
         * alone. `phys`: another rogue's white swing at the poisoned Camel, in thousandths of the same swing without a
         * poison. `renew`: Crippling put on again with the talent off him, so that nothing gives the debuff anew: the
         * times 58683 goes off, and its amount after.
         *
         * OK `deadly=4,left=4,none=0,wound=4/0,envenom=4/0,instant=0,phys=1040,renew=0/4`.
         */
        class RogueSavageCombat : public RogueSavageScenario
        {
        public:
            RogueSavageCombat() : RogueSavageScenario("rogue-savage-combat", 3003) {}

        protected:
            static constexpr uint32 kEnvenom = 32645;

            std::vector<uint32> KitSpells() const override { return { kEnvenom }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(1500)); }

            void AfterStage(Player& p) override
            {
                RogueSavageScenario::AfterStage(p);
                Player* mate = RogueFriend();
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k + 1 == kSteps)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                DropForced();
                switch (k)
                {
                    case kDeadlyStep:
                        Clean(*camel);
                        PoisonFrom(*p, *camel, kDeadly, kDeadlyAura);
                        Add("deadly", std::to_string(Amount(*camel, kSavage)));
                        break;
                    case kLeft:
                        PoisonFrom(*p, *camel, kCrippling, kCripplingAura);
                        camel->Auras().RemoveAurasDueToSpell(kDeadlyAura);
                        m_staged = m_staged && Holds(camel, kCripplingAura) == 1;
                        Add("left", std::to_string(Amount(*camel, kSavage)));
                        break;
                    case kNone:
                        camel->Auras().RemoveAurasDueToSpell(kCripplingAura);
                        Add("none", std::to_string(Amount(*camel, kSavage)));
                        break;
                    case kWoundOn:
                    {
                        Clean(*camel);
                        PoisonFrom(*p, *camel, kWound, kWoundAura);
                        m_wound = Amount(*camel, kSavage);
                        SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kWoundAura);
                        m_staged = m_staged && holder != NULL;
                        if (holder)
                        {
                            holder->SetAuraDuration(500);
                        }
                        break;
                    }
                    case kWoundGone:
                        m_staged = m_staged && Holds(camel, kWoundAura) == 0;
                        Add("wound", Slashed({ m_wound, Amount(*camel, kSavage) }));
                        break;
                    case kEnvenomStep:
                        Envenom(*p, *camel);
                        break;
                    case kInstantStep:
                        Clean(*camel);
                        PoisonFrom(*p, *camel, kInstant, kInstantStrike);
                        Add("instant", std::to_string(Amount(*camel, kSavage)));
                        break;
                    case kPhys:
                        Phys(*p, *camel);
                        break;
                    case kRenew:
                        Renew(*p, *camel);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a poison, the friend or Envenom did not do what the step needs)";
                }
                bool const ok = m_value == "deadly=4,left=4,none=0,wound=4/0,envenom=4/0,instant=0,phys=1040,renew=0/4";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a target takes 4% more physical damage from everybody while a lasting poison of the rogue is "
                       "on it)";
            }

        private:
            void Add(char const* name, std::string const& value)
            {
                std::string const part = std::string(name) + "=" + value;
                m_value += (m_value.empty() ? "" : ",") + part;
                m_rec.Note(part);
            }

            /// Five doses, then an Envenom with 5 points that takes them.
            void Envenom(Player& p, Creature& camel)
            {
                Clean(camel);
                for (uint32 n = 0; n < 5; ++n)
                {
                    PoisonFrom(p, camel, kDeadly, kDeadlyAura);
                }
                m_staged = m_staged && Doses(camel, kDeadlyAura, p.GetObjectGuid()) == 5;
                int64 const before = Amount(camel, kSavage);
                m_staged = m_staged && SetCombo(p, camel, 5) == 5;
                ReadyAgain(p, kEnvenom);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                m_staged = m_staged && Strike(p, camel, kEnvenom) == SPELL_CAST_OK;
                p.Combat().AttackStop();
                DropForced();
                m_staged = m_staged && Holds(&camel, kDeadlyAura) == 0;
                Add("envenom", Slashed({ before, Amount(camel, kSavage) }));
            }

            /// The other rogue's swing without and with the debuff, the share in thousandths (2 allowed for the cuts
            /// to whole numbers).
            void Phys(Player& p, Creature& camel)
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                m_staged = m_staged && mate != NULL;
                if (!mate)
                {
                    return;
                }
                Clean(camel);
                m_staged = m_staged && NoArmor(camel);
                HoldWeaponDamage(*mate);
                SetAttackPower(*mate, 10000);
                int64 const plain = White(*mate, camel);
                PoisonFrom(p, camel, kDeadly, kDeadlyAura);
                camel.SetHealth(camel.GetMaxHealth());
                int64 const poisoned = White(*mate, camel);
                m_staged = m_staged && plain > 0 && poisoned > 0;
                int64 share = plain > 0 ? poisoned * 1000 / plain : -1;
                m_rec.Note("swing " + std::to_string(plain) + ", at the poisoned Camel " + std::to_string(poisoned) +
                           ": " + std::to_string(share));
                for (int64 whole : { int64(1000), int64(1040) })
                {
                    share = std::llabs(share - whole) <= 2 ? whole : share;
                }
                Add("phys", std::to_string(share));
            }

            /// The damage of one landed white swing of `attacker`'s main hand.
            static int64 White(Player& attacker, Creature& camel)
            {
                DropForced();
                Force(attacker, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                int64 const damage = StrikeRead(attacker, &camel).damage;
                DropForced();
                return damage;
            }

            /// Crippling put on again over itself: the removals of the debuff's aura slot.
            void Renew(Player& p, Creature& camel)
            {
                Clean(camel);
                PoisonFrom(p, camel, kCrippling, kCripplingAura);
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kSavage);
                int32 const slot = holder ? int32(holder->GetAuraSlot()) : -1;
                size_t const from = m_rec.Packets().size();
                p.Auras().RemoveAurasDueToSpell(kTalent);
                PoisonFrom(p, camel, kCrippling, kCripplingAura);
                Add("renew", Slashed({ int64(SlotRemovals(from, camel, slot)), Amount(camel, kSavage) }));
            }

            /// SMSG_AURA_UPDATE removals of `slot` of `unit` since packet `from`: the packed guid, the slot and a zero
            /// spell, and nothing after them.
            uint32 SlotRemovals(size_t from, Unit const& unit, int32 slot) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint32 found = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::vector<uint8> const& data = packets[i].payload;
                    if (packets[i].opcode != SMSG_AURA_UPDATE || data.empty())
                    {
                        continue;
                    }
                    size_t pos = 1;
                    uint64 guid = 0;
                    for (uint32 bit = 0; bit < 8; ++bit)
                    {
                        if (((data[0] >> bit) & 1u) && pos < data.size())
                        {
                            guid |= uint64(data[pos++]) << (bit * 8);
                        }
                    }
                    bool const removal = data.size() == pos + 5 && !data[pos + 1] && !data[pos + 2] &&
                                         !data[pos + 3] && !data[pos + 4];
                    if (removal && int32(data[pos]) == slot && guid == unit.GetObjectGuid().GetRawValue())
                    {
                        ++found;
                    }
                }
                return found;
            }

            enum : uint32
            {
                kDeadlyStep, kLeft, kNone, kWoundOn, kWoundGone, kEnvenomStep, kInstantStep, kPhys, kRenew, kSteps
            };

            ObjectGuid m_mate;
            std::string m_value;
            int64 m_wound = -1;
        };

        /**
         * S3004 `rogue-savage-mates`: a death knight's Scarlet Fever (81130) on the Camel, then Deadly Poison by the
         * rogue: `fever` still there and `savage` the amount of 58683. `weak`: the amount of 58684 after a second rogue
         * with rank 1 (51682) poisons it too. `after`: the amount of 58683 once the first rogue's poison is off.
         * `over`: the amounts of 58683 / 58684 after the first rogue's Wound Poison gave way to the second's.
         *
         * OK `fever=yes,savage=4,weak=0,after=0,over=0/2`.
         */
        class RogueSavageMates : public RogueSavageScenario
        {
        public:
            RogueSavageMates() : RogueSavageScenario("rogue-savage-mates", 3004) {}

        protected:
            static constexpr uint32 kFever = 81130;

            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            void AfterStage(Player& p) override
            {
                RogueSavageScenario::AfterStage(p);
                Player* mate = RogueFriend();
                if (mate)
                {
                    mate->learnSpell(51682, false);
                }
                Player* knight = FriendCaster(CLASS_DEATH_KNIGHT);
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
                m_knight = knight ? knight->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    GroupBreak(*p);
                    return;
                }
                Player* mate = sPlayerRegistry.Find(m_mate);
                Player* knight = sPlayerRegistry.Find(m_knight);
                if (!mate || !knight)
                {
                    m_staged = false;
                    return;
                }
                Clean(*camel);
                knight->CastSpell(camel, kFever, true);
                m_staged = m_staged && Holds(camel, kFever) == 1 && Holds(mate, 51682) == 1;
                PoisonFrom(*p, *camel, kDeadly, kDeadlyAura);
                int64 const savage = Amount(*camel, kSavage);
                PoisonFrom(*mate, *camel, kDeadly, kDeadlyAura);
                int64 const weak = Amount(*camel, kSavageWeak);
                m_staged = m_staged && Doses(*camel, kDeadlyAura, p->GetObjectGuid()) == 1 &&
                           Doses(*camel, kDeadlyAura, mate->GetObjectGuid()) == 1;
                camel->Auras().RemoveAurasByCasterSpell(kDeadlyAura, p->GetObjectGuid());
                int64 const after = Amount(*camel, kSavage);
                Clean(*camel);
                PoisonFrom(*p, *camel, kWound, kWoundAura);
                m_staged = m_staged && Doses(*camel, kWoundAura, p->GetObjectGuid()) == 1;
                PoisonFrom(*mate, *camel, kWound, kWoundAura);
                m_staged = m_staged && Doses(*camel, kWoundAura, mate->GetObjectGuid()) == 1 &&
                           Doses(*camel, kWoundAura, p->GetObjectGuid()) == 0;
                std::string const over = Slashed({ Amount(*camel, kSavage), Amount(*camel, kSavageWeak) });
                m_value = std::string("fever=") + Word(Holds(camel, kFever) == 1) + ",savage=" +
                          std::to_string(savage) + ",weak=" + std::to_string(weak) + ",after=" + std::to_string(after) +
                          ",over=" + over;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a friend, Scarlet Fever or a poison did not do what the step needs)";
                }
                bool const ok = m_value == "fever=yes,savage=4,weak=0,after=0,over=0/2";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "the debuff stands beside Scarlet Fever, the weaker rank adds none, and it goes with the "
                       "rogue's poison)";
            }

        private:
            ObjectGuid m_mate;
            ObjectGuid m_knight;
            std::string m_value;
        };
    }

    namespace
    {
        /**
         * S3066 `rogue-savage-two`: a second rogue with rank 2, Deadly Poison of both on the Camel. `holders`: the
         * holders of 58683 on it. `taken`: the physical damage it takes, in thousandths. `mate`: the amount of 58683
         * after the second rogue's poison is off. `none`: after the first one's is off too.
         *
         * BUG on the base: `holders=1,taken=1040,mate=0,none=0`. OK `holders=2,taken=1040,mate=4,none=0`.
         */
        class RogueSavageTwo : public RogueSavageScenario
        {
        public:
            RogueSavageTwo() : RogueSavageScenario("rogue-savage-two", 3066) {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            void AfterStage(Player& p) override
            {
                RogueSavageScenario::AfterStage(p);
                Player* mate = RogueFriend();
                if (mate)
                {
                    mate->learnSpell(kTalent, false);
                }
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    GroupBreak(*p);
                    return;
                }
                Player* mate = sPlayerRegistry.Find(m_mate);
                m_staged = m_staged && mate != NULL;
                if (!mate)
                {
                    return;
                }
                Clean(*camel);
                PoisonFrom(*p, *camel, kDeadly, kDeadlyAura);
                PoisonFrom(*mate, *camel, kDeadly, kDeadlyAura);
                m_staged = m_staged && Doses(*camel, kDeadlyAura, p->GetObjectGuid()) == 1 &&
                           Doses(*camel, kDeadlyAura, mate->GetObjectGuid()) == 1;
                UnitAuras::SpellAuraHolderBounds const bounds = camel->Auras().GetSpellAuraHolderBounds(kSavage);
                int64 const holders = int64(std::distance(bounds.first, bounds.second));
                int64 const taken = int64(Spells::DamagePercentTaken(*camel, SPELL_SCHOOL_MASK_NORMAL) * 1000 + 0.5f);
                camel->Auras().RemoveAurasByCasterSpell(kDeadlyAura, mate->GetObjectGuid());
                int64 const without = Amount(*camel, kSavage);
                camel->Auras().RemoveAurasByCasterSpell(kDeadlyAura, p->GetObjectGuid());
                m_value = "holders=" + std::to_string(holders) + ",taken=" + std::to_string(taken) +
                          ",mate=" + std::to_string(without) + ",none=" + std::to_string(Amount(*camel, kSavage));
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(a poison or the second rogue did not come about)";
                }
                bool const ok = m_value == "holders=2,taken=1040,mate=4,none=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "the debuff stands while either rogue has a poison there, and its 4% counts once)";
            }

        private:
            ObjectGuid m_mate;
            std::string m_value;
        };
    }

    void RegisterRogueSavageCombatScenarios(Runner& r)
    {
        r.Register(new RogueSavageTwo());
        r.Register(new RogueSavageCombat());
        r.Register(new RogueSavageMates());
    }
}
