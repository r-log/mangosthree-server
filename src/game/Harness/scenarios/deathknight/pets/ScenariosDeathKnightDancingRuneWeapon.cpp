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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "Time/GameTime.h"
#include "combat/ThreatManager.h"
#include "entities/creature/Pet.h"
#include "entities/unit/CharmInfo.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightDancingRuneWeapon.cpp
 * @brief Dancing Rune Weapon's scenarios: what the cast gives the knight and the weapon (2319), the spells the weapon
 * repeats (2320) and what is the weapon's own (2321).
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: a level 85 death knight with a two-hander, no presence, and the rune weapon
        /// of the talent cast triggered at the Camel.
        class DeathKnightRuneWeaponProof : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneWeaponProof(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kRuneWeapon = 49028;
            static constexpr uint32 kRuneWeaponBuff = 81256;
            static constexpr uint32 kRuneWeaponEntry = 27893;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kDeathCoil = 47541;
            static constexpr uint32 kDeathCoilDamage = 47632;
            static constexpr uint32 kDeathStrike = 49998;
            static constexpr uint32 kHeartStrike = 55050;
            static constexpr uint32 kOutbreak = 77575;
            static constexpr uint32 kCamelHealth = 50000000;

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            bool TakesDamage() const override { return true; }      // the Camel strikes back

            /// His rune weapon; NULL for none.
            static Pet* Weapon(Player& p)
            {
                std::vector<Pet*> const found = GuardiansOf(p, kRuneWeaponEntry);
                return found.empty() ? NULL : found.front();
            }

            static void Sturdy(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// The talent cast at the Camel; whether he holds it and the weapon stands.
            bool Summon(Player& p, Creature& camel)
            {
                Sturdy(camel);
                p.CastSpell(&camel, kRuneWeapon, true);
                return p.Auras().HasAura(kRuneWeapon) && Weapon(p);
            }

            bool m_hands = false;
        };

        // --- 2319 --------------------------------------------------------------------------------------------------

        /**
         * S2319 `deathknight-dancing-rune-weapon`: the talent cast with Glyph of Dancing Rune Weapon 63330 held.
         * `parry` is what his parry chance gained, `glyph` the amount of 81256's threat effect, `both` whether he holds
         * 49028 and 81256. Read 1.5 s later on the weapon: `swing` its swing time, `power` whether its attack power is
         * his at the summon after his has risen by 1000, `half` whether its damage fields are half of his weapon's
         * damage and the attack power's share of its own swing (within 1), `shows` whether it holds his weapon,
         * `stance`; `gone` whether weapon and 81256 are gone 12 s later.
         *
         * OK at `parry=20,glyph=50,both=yes,swing=3500,power=yes,half=yes,shows=yes,stance=assist,gone=yes`.
         */
        class DeathKnightDancingRuneWeapon : public DeathKnightRuneWeaponProof
        {
        public:
            DeathKnightDancingRuneWeapon()
                : DeathKnightRuneWeaponProof("deathknight-dancing-rune-weapon", 2319, "deathknightRuneWeapon") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500), WaitRead(13000, 12000) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49028: 72 fields, fnv ff3d2417
{ 49028, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27893 }, { "eff0.EffectMiscValue_1", 208 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50707 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 1206 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1206: not in Spell.dbc (the trigger 49028 names)
{ 1206, { { "absent", 1 } } },
// 81256: 49 fields, fnv 2ead2985
{ 81256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63330: 26 fields, fnv d11bf18e
{ 63330, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags2", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51906: 72 fields, fnv 81f5e12b
{ 51906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 110474: 49 fields, fnv fa8c4885
{ 110474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k == 0 && !atRead && camel)
                {
                    Cast(*p, *camel);
                }
                else if (k == 0 && atRead)
                {
                    ReadWeapon(*p);
                }
                else if (k == 1 && atRead)
                {
                    m_gone = !Weapon(*p) && !p->Auras().HasAura(kRuneWeaponBuff);
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hands || !m_summoned)
                {
                    return "INVALID(his two-hander did not hold or no rune weapon stands)";
                }
                std::string const value = "parry=" + std::to_string(m_parry) + ",glyph=" +
                                          (m_glyph < 0 ? std::string("none") : std::to_string(m_glyph)) + ",both=" +
                                          Word(m_both) + ",swing=" + std::to_string(m_swing) + ",power=" +
                                          Word(m_power) + ",half=" + Word(m_half) + ",shows=" + Word(m_shows) +
                                          ",stance=" + m_stance + ",gone=" + Word(m_gone);
                bool const ok = m_parry == 20 && m_glyph == 50 && m_both && m_swing == 3500 && m_power && m_half &&
                                m_shows && m_stance == "assist" && m_gone;
                std::string const detail = "the cast gives parry and threat, and the weapon takes his weapon, attack "
                                           "power and look, halved";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyph = 63330;
            static constexpr size_t kSteps = 2;

            void Cast(Player& p, Creature& camel)
            {
                float const parry = p.GetFloatValue(PLAYER_PARRY_PERCENTAGE);
                p.CastSpell(&p, kGlyph, true);
                m_attackPower = int32(p.GetTotalAttackPowerValue(BASE_ATTACK));
                m_weaponMin = p.GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE);
                m_weaponMax = p.GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE);
                m_summoned = Summon(p, camel);
                m_parry = int64(std::floor(p.GetFloatValue(PLAYER_PARRY_PERCENTAGE) - parry + 0.5f));
                m_glyph = AmountOf(p, kRuneWeaponBuff, EFFECT_INDEX_1);
                m_both = p.Auras().HasAura(kRuneWeapon) && p.Auras().HasAura(kRuneWeaponBuff);
            }

            /// Half of the weapon's damage and a fourteenth of the attack power for each second of the 3.5 s swing
            /// (Pet::UpdateDamagePhysical's rule; 51906 halves).
            float Halved(float weapon) const
            {
                return 0.5f * (weapon + float(m_attackPower) / 14.0f * 3.5f);
            }

            void ReadWeapon(Player& p)
            {
                Pet* weapon = Weapon(p);
                if (!weapon)
                {
                    return;
                }
                m_swing = int64(weapon->GetFloatValue(UNIT_FIELD_BASEATTACKTIME) + 0.5f);
                m_half = std::fabs(weapon->GetFloatValue(UNIT_FIELD_MINDAMAGE) - Halved(m_weaponMin)) <= 1.0f &&
                         std::fabs(weapon->GetFloatValue(UNIT_FIELD_MAXDAMAGE) - Halved(m_weaponMax)) <= 1.0f;
                Item* held = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
                m_shows = held && weapon->GetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID) == held->GetEntry();
                CharmInfo* charm = weapon->GetCharmInfo();
                m_stance = !charm ? "none" : charm->HasReactState(REACT_ASSIST) ? "assist"
                           : charm->HasReactState(REACT_AGGRESSIVE) ? "aggressive" : "other";
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, true);
                m_power = std::abs(int32(weapon->GetTotalAttackPowerValue(BASE_ATTACK)) - m_attackPower) <= 1;
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 1000.0f, false);
                m_rec.Note("his attack power at the summon " + std::to_string(m_attackPower) + ", the weapon's " +
                           std::to_string(int32(weapon->GetTotalAttackPowerValue(BASE_ATTACK))));
            }

            int64 m_parry = -1;
            int32 m_glyph = -1;
            int64 m_swing = -1;
            int32 m_attackPower = 0;
            float m_weaponMin = 0.0f;
            float m_weaponMax = 0.0f;
            std::string m_stance = "none";
            bool m_summoned = false;
            bool m_both = false;
            bool m_power = false;
            bool m_half = false;
            bool m_shows = false;
            bool m_gone = false;
        };

        // --- 2320 --------------------------------------------------------------------------------------------------

        /**
         * S2320 `deathknight-rune-weapon-copies`: the talent cast, then each of the ten spells the weapon repeats cast
         * once by him (triggered; Rune Strike with his defense state on), and the weapon's own SMSG_SPELL_GO of it
         * counted; Death Coil by its damage spell 47632, as a triggered cast of 47541 itself sends none. `decay` is
         * Death and Decay, `ally` Death Coil at a friend made undead (the form 25), by its heal 47633, `runic` his
         * runic power in tenths after one Plague Strike from 0, cast as a player casts it.
         *
         * OK at the ten at 1, `decay=0,ally=0,runic=100`.
         */
        class DeathKnightRuneWeaponCopies : public DeathKnightRuneWeaponProof
        {
        public:
            DeathKnightRuneWeaponCopies()
                : DeathKnightRuneWeaponProof("deathknight-rune-weapon-copies", 2320, "deathknightRuneWeaponCopies") {}

        protected:
            bool Heals() const override { return true; }            // his Death Strike

            std::vector<Step> Steps() const override { return { Wait(1500), Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49028: 72 fields, fnv ff3d2417
{ 49028, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27893 }, { "eff0.EffectMiscValue_1", 208 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50707 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 1206 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1206: not in Spell.dbc (the trigger 49028 names)
{ 1206, { { "absent", 1 } } },
// 81256: 49 fields, fnv 2ead2985
{ 81256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51906: 72 fields, fnv 81f5e12b
{ 51906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 110474: 49 fields, fnv fa8c4885
{ 110474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 43265: 49 fields, fnv 569144cb
{ 43265, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 28 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52212: 26 fields, fnv c2dc6efc
{ 52212, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47633: 26 fields, fnv fc72450d
{ 47633, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 900 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48721: 26 fields, fnv 81296252
{ 48721, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50842: 72 fields, fnv 0675e98b
{ 50842, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 52 }, { "eff1.ImplicitTarget_0", 47 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 13 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
// 55050: 72 fields, fnv 700d6d62
{ 55050, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1061158912 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1061158912 }, { "eff1.EffectChainTargets", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77575: 49 fields, fnv 12cc3cf4
{ 77575, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 55078 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_summoned = Summon(*p, *camel);
                }
                else
                {
                    CastAll(*p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hands || !m_summoned || !m_cast)
                {
                    return "INVALID(no rune weapon stands, or a cast of his did not go)";
                }
                static char const* const names[kSpells] = { "plague", "icy", "blood", "heart", "death", "rune", "boil",
                                                            "coil", "pest", "outbreak" };
                std::string value;
                bool ok = true;
                for (uint32 i = 0; i < kSpells; ++i)
                {
                    value += std::string(names[i]) + "=" + std::to_string(m_copies[i]) + ",";
                    ok = ok && m_copies[i] == 1;
                }
                value += "decay=" + std::to_string(m_decay) + ",ally=" + std::to_string(m_ally) + ",runic=" +
                         std::to_string(m_runic);
                ok = ok && m_decay == 0 && m_ally == 0 && m_runic == 100;
                std::string const detail = "the weapon repeats his ten spells and no other, free of runic power";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kSpells = 10;
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint32 kBloodBoil = 48721;
            static constexpr uint32 kRuneStrike = 56815;
            static constexpr uint32 kDeathAndDecay = 43265;
            static constexpr uint32 kDeathCoilHeal = 47633;
            static constexpr uint32 kUndeadForm = 25;

            /// `spell` cast by him at `target`, triggered and armed to hit; the weapon's casts of `shown`, the spell
            /// whose SMSG_SPELL_GO tells of it.
            uint32 CastAndCount(Player& p, Pet& weapon, Unit& target, uint32 spell, uint32 shown)
            {
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&target, spell, true);
                DropForced();
                m_cast = m_cast && CastsSince(m_rec, from, p, shown) >= 1;
                return CastsSince(m_rec, from, weapon, shown);
            }

            void CastAll(Player& p, Creature& camel)
            {
                Pet* weapon = Weapon(p);
                if (!weapon)
                {
                    m_cast = false;
                    return;
                }
                uint32 const spells[kSpells] = { kPlagueStrike, 45477, 45902, kHeartStrike, kDeathStrike, kRuneStrike,
                                                 kBloodBoil, kDeathCoil, 50842, kOutbreak };
                for (uint32 i = 0; i < kSpells; ++i)
                {
                    Sturdy(camel);
                    if (spells[i] == kRuneStrike)
                    {
                        p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, true);
                    }
                    Unit& target = spells[i] == kBloodBoil ? static_cast<Unit&>(p) : static_cast<Unit&>(camel);
                    m_copies[i] = CastAndCount(p, *weapon, target, spells[i],
                                               spells[i] == kDeathCoil ? kDeathCoilDamage : spells[i]);
                }
                p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, false);

                ReadyCast(p, kDeathAndDecay);
                size_t from = m_rec.Packets().size();
                p.CastSpell(camel.Where().X(), camel.Where().Y(), camel.Where().Z(), kDeathAndDecay, true);
                m_cast = m_cast && CastsSince(m_rec, from, p, kDeathAndDecay) >= 1;
                m_decay = CastsSince(m_rec, from, *weapon, kDeathAndDecay);

                if (Player* other = FriendCaster(CLASS_WARRIOR))
                {
                    other->SetShapeshiftForm(ShapeshiftForm(kUndeadForm));
                    m_ally = CastAndCount(p, *weapon, *other, kDeathCoil, kDeathCoilHeal);
                    other->SetShapeshiftForm(FORM_NONE);
                    GroupBreak(p);
                }
                else
                {
                    m_cast = false;
                }

                Sturdy(camel);
                SetRunicPower(p, 0);
                ReadyCast(p, kPlagueStrike);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kPlagueStrike, false);
                DropForced();
                m_runic = RunicPower(p);
            }

            uint32 m_copies[kSpells] = {};
            uint32 m_decay = 99;
            uint32 m_ally = 99;
            uint32 m_runic = 0;
            bool m_summoned = false;
            bool m_cast = true;
        };

        // --- 2321 --------------------------------------------------------------------------------------------------

        /**
         * S2321 `deathknight-rune-weapon-own`: the talent cast and a second Camel 4 yards aside. `diseases`: the
         * holders on the Camel after one Outbreak, his / the weapon's. `heart`: the weapon's repeated Heart Strike with
         * his two diseases there, then with its own two beside them, in percent of the first, its damage fields held to
         * one value. `share`: its Death Coil in percent of his (47632, no critical strikes), read 1.5 s later, after
         * both missiles. `rune`: its Rune Strike in percent of his, with his damage fields held and its own held to
         * half of that value. `heal`: what a repeated Death Strike gave the weapon, set to half health. `threat`:
         * who the Camel holds the threat of one swing of the weapon by call against. `next`: the first Camel dead
         * and he attacking the second, the weapon does too.
         *
         * OK at `diseases=2/2,heart=100/130,share=50,rune=50,heal=0,threat=knight,next=yes`. `heal` rests on Death
         * Strike's heal being a player's alone.
         */
        class DeathKnightRuneWeaponOwn : public DeathKnightRuneWeaponProof
        {
        public:
            DeathKnightRuneWeaponOwn()
                : DeathKnightRuneWeaponProof("deathknight-rune-weapon-own", 2321, "deathknightRuneWeaponOwn") {}

        protected:
            bool Heals() const override { return true; }            // his Death Strike

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 4.0f) };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(1500), WaitRead(2500, 1500), WaitRead(2500, 2000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49028: 72 fields, fnv ff3d2417
{ 49028, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27893 }, { "eff0.EffectMiscValue_1", 208 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50707 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 1206 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1206: not in Spell.dbc (the trigger 49028 names)
{ 1206, { { "absent", 1 } } },
// 81256: 49 fields, fnv 2ead2985
{ 81256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51906: 72 fields, fnv 81f5e12b
{ 51906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 110474: 49 fields, fnv fa8c4885
{ 110474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 55050: 72 fields, fnv 700d6d62
{ 55050, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1061158912 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1061158912 }, { "eff1.EffectChainTargets", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 77575: 49 fields, fnv 12cc3cf4
{ 77575, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 55078 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!p || !second)
                {
                    return;
                }
                if (k == 1 && atRead && camel)
                {
                    ReadCoil(*p, *camel);
                }
                else if (k == 2 && atRead)
                {
                    Pet* weapon = Weapon(*p);
                    m_next = weapon && weapon->getVictim() == second;
                    p->Combat().AttackStop();
                }
                else if (atRead || !camel)
                {
                    return;
                }
                else if (k == 0)
                {
                    Sturdy(*second);
                    m_summoned = Summon(*p, *camel);
                }
                else if (k == 1)
                {
                    Act(*p, *camel);
                }
                else
                {
                    camel->SetHealth(0);
                    camel->SetDeathState(JUST_DIED);
                    p->Combat().Attack(second, true);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hands || !m_summoned || !m_staged)
                {
                    return "INVALID(no rune weapon stands, or a strike, disease or coil of his did not land)";
                }
                std::string const value = "diseases=" + std::to_string(m_his) + "/" + std::to_string(m_its) +
                                          ",heart=" + m_heart + ",share=" + std::to_string(m_share) + ",rune=" +
                                          std::to_string(m_rune) + ",heal=" +
                                          std::to_string(m_heal) + ",threat=" + m_threat + ",next=" + Word(m_next);
                bool const ok = m_his == 2 && m_its == 2 && m_heart == "100/130" && m_share == 50 && m_rune == 50 &&
                                m_heal == 0 &&
                                m_threat == "knight" && m_next;
                std::string const detail = "the weapon's diseases, damage and strikes are its own, its threat is his";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kRuneStrikeSpell = 56815;

            static void ClearDiseases(Unit& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
            }

            /// Every hit roll of `attacker`'s next casts armed to land, with no block, critical strike or resist.
            static void ArmPlain(Unit const& attacker)
            {
                for (uint32 n = 0; n < 3; ++n)
                {
                    Force(attacker, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(attacker, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(attacker, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(attacker, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(attacker, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
            }

            /// `spell` cast by him at the Camel, triggered, his rolls and the weapon's armed.
            static void Strike(Player& p, Pet& weapon, Creature& camel, uint32 spell)
            {
                Sturdy(camel);
                ReadyCast(p, spell);
                DropForced();
                ArmPlain(p);
                ArmPlain(weapon);
                p.CastSpell(&camel, spell, true);
                DropForced();
            }

            /// The damage and absorbed part of the first damage line of `spell` by `attacker` on `target` since `from`;
            /// 0 for none.
            int64 Line(size_t from, Unit const& attacker, Unit const& target, uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == spell && hit.attacker == attacker.GetObjectGuid().GetRawValue() &&
                        hit.target == target.GetObjectGuid().GetRawValue())
                    {
                        return int64(hit.damage) + int64(hit.absorb);
                    }
                }
                return 0;
            }

            static uint32 HeldDiseases(Unit const& target, ObjectGuid caster)
            {
                return (target.Auras().GetSpellAuraHolder(kBloodPlague, caster) ? 1u : 0u) +
                       (target.Auras().GetSpellAuraHolder(kFrostFever, caster) ? 1u : 0u);
            }

            void Act(Player& p, Creature& camel)
            {
                Pet* weapon = Weapon(p);
                if (!weapon)
                {
                    return;
                }

                ClearDiseases(camel);
                Strike(p, *weapon, camel, kOutbreak);
                m_his = HeldDiseases(camel, p.GetObjectGuid());
                m_its = HeldDiseases(camel, weapon->GetObjectGuid());

                ClearDiseases(camel);
                uint32 held = PutDiseases(p, camel);
                float const damage = weapon->GetFloatValue(UNIT_FIELD_MAXDAMAGE);
                weapon->SetStatFloatValue(UNIT_FIELD_MINDAMAGE, damage);
                NoArmor(camel);
                size_t from = m_rec.Packets().size();
                Strike(p, *weapon, camel, kHeartStrike);
                int64 const first = Line(from, *weapon, camel, kHeartStrike);
                bool const struck = Line(from, p, camel, kHeartStrike) > 0;
                PutDiseases(*weapon, camel);
                from = m_rec.Packets().size();
                Strike(p, *weapon, camel, kHeartStrike);
                int64 const both = Line(from, *weapon, camel, kHeartStrike);
                m_heart = first > 0 ? "100/" + std::to_string((both * 100 + first / 2) / first) : "0/0";
                m_rec.Note("the weapon's Heart Strike " + std::to_string(first) + ", with its own diseases " +
                           std::to_string(both));

                ClearDiseases(camel);
                ReadRuneStrike(p, *weapon, camel);

                m_coilFrom = m_rec.Packets().size();
                Strike(p, *weapon, camel, kDeathCoil);
                m_staged = held == 2 && struck && m_runeStruck;
            }

            /// His Rune Strike with his damage fields held, the weapon's held to half of that value, as its 51906
            /// halves: its repeat's damage in percent of his.
            void ReadRuneStrike(Player& p, Pet& weapon, Creature& camel)
            {
                float const before = weapon.GetFloatValue(UNIT_FIELD_MAXDAMAGE);
                float const half = 0.5f * float(HoldWeaponDamage(p));
                weapon.SetStatFloatValue(UNIT_FIELD_MINDAMAGE, half);
                weapon.SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, half);
                p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, true);
                size_t const from = m_rec.Packets().size();
                Strike(p, weapon, camel, kRuneStrikeSpell);
                p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, false);
                weapon.SetStatFloatValue(UNIT_FIELD_MINDAMAGE, before);
                weapon.SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, before);
                int64 const his = Line(from, p, camel, kRuneStrikeSpell);
                int64 const its = Line(from, weapon, camel, kRuneStrikeSpell);
                m_rune = his > 0 ? (its * 100 + his / 2) / his : -1;
                m_runeStruck = his > 0;
                m_rec.Note("Rune Strike: his " + std::to_string(his) + ", the weapon's " + std::to_string(its));
            }

            /// The Death Coils' damage once their missiles have landed, then the Death Strike and the swing.
            void ReadCoil(Player& p, Creature& camel)
            {
                Pet* weapon = Weapon(p);
                if (!weapon)
                {
                    return;
                }
                int64 const his = Line(m_coilFrom, p, camel, kDeathCoilDamage);
                int64 const its = Line(m_coilFrom, *weapon, camel, kDeathCoilDamage);
                m_share = his > 0 ? (its * 100 + his / 2) / his : -1;
                m_rec.Note("Death Coil: his " + std::to_string(his) + ", the weapon's " + std::to_string(its));
                m_staged = m_staged && his > 0;

                weapon->SetHealth(weapon->GetMaxHealth() / 2);
                int64 const before = int64(weapon->GetHealth());
                Strike(p, *weapon, camel, kDeathStrike);
                m_heal = std::max<int64>(int64(weapon->GetHealth()) - before, 0);

                Sturdy(camel);
                ThreatManager& threat = camel.Combat().GetThreatManager();
                float const knight = threat.getThreat(&p);
                float const own = threat.getThreat(weapon);
                DropForced();
                Force(*weapon, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                weapon->Combat().AttackerStateUpdate(&camel);
                DropForced();
                bool const onKnight = threat.getThreat(&p) > knight;
                bool const onWeapon = threat.getThreat(weapon) > own;
                m_threat = onKnight ? (onWeapon ? "both" : "knight") : (onWeapon ? "weapon" : "none");
            }

            uint32 m_his = 0;
            uint32 m_its = 0;
            size_t m_coilFrom = 0;
            std::string m_heart = "0/0";
            int64 m_share = -1;
            int64 m_rune = -1;
            bool m_runeStruck = false;
            int64 m_heal = -1;
            std::string m_threat = "none";
            bool m_next = false;
            bool m_summoned = false;
            bool m_staged = false;
        };

        // --- 2336 --------------------------------------------------------------------------------------------------

        /**
         * S2336 `deathknight-rune-weapon-duel`: a second level 85 death knight and duels between the two, each begun
         * and ended within one step. `keeps`: the other has his own 49028 up, he casts 49028 at him: does the
         * other still hold his own. `copy`: the other at 2 health, his Death Strike, so that the weapon's repeat
         * takes the last point before his strike lands. `off`: the same with no weapon and Threat of Thassarian, whose
         * off-hand strike is cast at the launch and takes it. A duel leaves its loser at 1 health and friendly again.
         * `kill`: the Camel at 1 health and his Death Strike with a weapon up: who struck the last blow. The weapon's
         * repeat comes first, so his own strike then finds a dead Camel.
         *
         * OK at `keeps=yes,copy=alive,off=alive,kill=weapon`.
         */
        class DeathKnightRuneWeaponDuel : public DeathKnightRuneWeaponProof
        {
        public:
            DeathKnightRuneWeaponDuel()
                : DeathKnightRuneWeaponProof("deathknight-rune-weapon-duel", 2336, "deathknightRuneWeaponDuel") {}

        protected:
            bool Heals() const override { return true; }            // his Death Strike

            void AfterStage(Player& p) override
            {
                DeathKnightRuneWeaponProof::AfterStage(p);
                m_foe = ObjectGuid();
                if (Player* foe = FriendCaster(CLASS_DEATH_KNIGHT))
                {
                    m_foe = foe->GetObjectGuid();
                }
                GroupBreak(p);
            }

            std::vector<Step> Steps() const override
            {
                Step last = Wait(1500);
                last.killing = true;                                // the Camel dies in it
                return { Wait(1500), Wait(1500), Wait(1500), last };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49028: 72 fields, fnv ff3d2417
{ 49028, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27893 }, { "eff0.EffectMiscValue_1", 208 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50707 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 1206 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1206: not in Spell.dbc (the trigger 49028 names)
{ 1206, { { "absent", 1 } } },
// 81256: 49 fields, fnv 2ead2985
{ 81256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51906: 72 fields, fnv 81f5e12b
{ 51906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 110474: 49 fields, fnv fa8c4885
{ 110474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 66188: 72 fields, fnv 3afa5c24
{ 66188, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectChainAmplitude", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66192: 49 fields, fnv 080b3ed2
{ 66192, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7267: 26 fields, fnv f74ac1fc
{ 7267, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Player* foe = p ? p->GetMap()->GetPlayer(m_foe) : NULL;
                if (atRead || !p || !camel || !foe)
                {
                    return;
                }
                if (k == 0)
                {
                    Keeps(*p, *foe, *camel);
                    ReadyAgain(*p, kRuneWeapon);        // his cast in the duel left its cooldown
                    m_summoned = Summon(*p, *camel);    // its numbers are taken before the next step
                }
                else if (k == 1)
                {
                    Copy(*p, *foe);
                }
                else if (k == 2)
                {
                    OffHand(*p, *foe);
                }
                else
                {
                    LastBlow(*p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_hands || !m_summoned || !m_keepsRead || !m_copyRead || !m_offRead || !m_killRead)
                {
                    return "INVALID(no second player or rune weapon, a duel did not start or end, a cast did not go, "
                           "the first hit did not end its duel, or the Camel lives)";
                }
                std::string const value = std::string("keeps=") + Word(m_keeps) + ",copy=" +
                                          (m_copy ? "alive" : "dead") + ",off=" + (m_off ? "alive" : "dead") +
                                          ",kill=" + (m_weaponKills ? "weapon" : "knight");
                bool const ok = m_keeps && m_copy && m_off && m_weaponKills;
                std::string const detail = "another's rune weapon stays his, the duel's loser survives the strike it "
                                           "ended under, and the weapon's repeat can take the kill";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kOffStrike = 66188;             ///< Death Strike's off-hand strike
            static constexpr uint32 kThassarian = 66192;            ///< Threat of Thassarian rank 3
            static constexpr uint32 kBeg = 7267;                    ///< what a duel's loser does

            /// A duel between the two as Spells' duel effect makes it, already counted down; whether they are in it.
            static bool StartDuel(Player& p, Player& foe)
            {
                if (p.duel || foe.duel)
                {
                    return false;
                }
                time_t const now = GameTime::GetGameTime();
                for (Player* each : { &p, &foe })
                {
                    each->duel = new DuelInfo;
                    each->duel->initiator = &p;
                    each->duel->opponent = each == &p ? &foe : &p;
                    each->duel->startTime = now;
                    each->duel->startTimer = now;
                }
                return p.IsInDuelWith(&foe) && foe.IsInDuelWith(&p);
            }

            /// The talent's auras and weapons of `owner` ended.
            static void EndRuneWeapon(Player& owner)
            {
                owner.Auras().RemoveAurasDueToSpell(kRuneWeapon);
                owner.Auras().RemoveAurasDueToSpell(kRuneWeaponBuff);
                for (Pet* weapon : GuardiansOf(owner, kRuneWeaponEntry))
                {
                    weapon->Unsummon(PET_SAVE_AS_DELETED, &owner);
                }
            }

            /// Nothing of a duel left for the next step: no duel, no combat, both alive and whole, no weapon.
            static void Restore(Player& p, Player& foe)
            {
                p.DuelComplete(DUEL_FLED);                          // nothing without a duel
                for (Player* each : { &p, &foe })
                {
                    each->Combat().AttackStop();
                    each->Combat().CombatStopWithPets(true);
                    if (!each->IsAlive())
                    {
                        each->ResurrectPlayer(1.0f);
                    }
                    each->SetHealth(each->GetMaxHealth());
                    each->Auras().RemoveAurasDueToSpell(kBeg);
                    EndRuneWeapon(*each);
                }
                DropForced();
            }

            void Keeps(Player& p, Player& foe, Creature& camel)
            {
                Sturdy(camel);
                PutReadyAura(&foe, kRuneWeapon, 12000);             // his own cast would ask for a weapon in hand
                bool const had = foe.Auras().GetSpellAuraHolder(kRuneWeapon, foe.GetObjectGuid()) != NULL;
                if (StartDuel(p, foe))
                {
                    DropForced();
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&foe, kRuneWeapon, true);
                    bool const landed = foe.Auras().GetSpellAuraHolder(kRuneWeapon, p.GetObjectGuid()) != NULL;
                    m_keeps = foe.Auras().GetSpellAuraHolder(kRuneWeapon, foe.GetObjectGuid()) != NULL;
                    p.DuelComplete(DUEL_FLED);
                    m_keepsRead = had && landed && !p.duel && !foe.duel;
                }
                Restore(p, foe);
            }

            /// The rolls of his Death Strike, both hands, and of the weapon's repeat armed to a plain hit.
            static void ArmStrikes(Player& p, Pet* weapon)
            {
                DropForced();
                for (uint32 hand = 0; hand < 2; ++hand)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                if (weapon)
                {
                    Force(*weapon, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*weapon, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(*weapon, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// The duel on and `foe` at 2 health: his Death Strike, cast as a player casts it (only such a cast is
            /// cancelled by the end of a duel). `alive` what became of `foe`. Whether the duel started and ended and
            /// the strike went.
            bool LastPoint(Player& p, Player& foe, Pet* weapon, bool& alive)
            {
                p.SetInFront(&foe);
                if (weapon)
                {
                    weapon->SetInFront(&foe);
                }
                if (!StartDuel(p, foe))
                {
                    return false;
                }
                ReadyCast(p, kDeathStrike);
                ArmStrikes(p, weapon);
                foe.SetHealth(2);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&foe, kDeathStrike, false);
                DropForced();
                alive = foe.IsAlive();
                m_rec.Note("after his Death Strike in the duel the other's health: " + std::to_string(foe.GetHealth()));
                bool const over = !p.duel && !foe.duel;
                p.DuelComplete(DUEL_FLED);
                return over && CastsSince(m_rec, from, p, kDeathStrike) >= 1;
            }

            /// Whether a damage line of `spell` by `attacker` with an amount stands in the packets since `from`.
            bool Damaged(size_t from, Unit const& attacker, uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == spell && hit.attacker == attacker.GetObjectGuid().GetRawValue() && hit.damage > 0)
                    {
                        return true;
                    }
                }
                return false;
            }

            void Copy(Player& p, Player& foe)
            {
                Pet* weapon = Weapon(p);
                if (weapon)
                {
                    size_t const from = m_rec.Packets().size();
                    bool const over = LastPoint(p, foe, weapon, m_copy);
                    // no repeat at all leaves his own strike to end the duel; a repeat must have ended it itself
                    bool const repeated = CastsSince(m_rec, from, *weapon, kDeathStrike) >= 1;
                    m_copyRead = over && (!repeated || Damaged(from, *weapon, kDeathStrike));
                }
                Restore(p, foe);
            }

            void OffHand(Player& p, Player& foe)
            {
                EndRuneWeapon(p);
                bool const armed = GiveDualWield(p);
                PutAura(&p, kThassarian);
                size_t const from = m_rec.Packets().size();
                bool const over = LastPoint(p, foe, NULL, m_off);
                m_offRead = armed && over && Damaged(from, p, kOffStrike);
                p.Auras().RemoveAurasDueToSpell(kThassarian);
                Restore(p, foe);
            }

            void LastBlow(Player& p, Creature& camel)
            {
                ReadyCast(p, kRuneWeapon);
                Pet* weapon = Summon(p, camel) ? Weapon(p) : NULL;
                if (weapon)
                {
                    p.SetInFront(&camel);
                    weapon->SetInFront(&camel);
                    ReadyCast(p, kDeathStrike);
                    ArmStrikes(p, weapon);
                    camel.SetHealth(1);
                    size_t const from = m_rec.Packets().size();
                    p.CastSpell(&camel, kDeathStrike, false);
                    DropForced();
                    m_killRead = !camel.IsAlive() && CastsSince(m_rec, from, p, kDeathStrike) >= 1;
                    m_weaponKills = Damaged(from, *weapon, kDeathStrike);
                }
                EndRuneWeapon(p);
            }

            ObjectGuid m_foe;                                       ///< the second player
            bool m_summoned = false;
            bool m_keepsRead = false;
            bool m_copyRead = false;
            bool m_offRead = false;
            bool m_killRead = false;
            bool m_weaponKills = false;
            bool m_keeps = false;
            bool m_copy = false;
            bool m_off = false;
        };
    }

    void RegisterDeathKnightDancingRuneWeaponScenarios(Runner& r)
    {
        r.Register(new DeathKnightDancingRuneWeapon());
        r.Register(new DeathKnightRuneWeaponCopies());
        r.Register(new DeathKnightRuneWeaponOwn());
        r.Register(new DeathKnightRuneWeaponDuel());
    }
}
