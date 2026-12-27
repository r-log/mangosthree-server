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

#include "Utilities/RNGen.h"
#include "entities/player/PlayerRegistry.h"

#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

/**
 * @file ScenariosRogueDamageAuras.cpp
 * @brief The scenarios of the two damage auras of the rogue: 343, the white swings of the aura's caster on the unit
 * that holds it (Vendetta, 2888), and 303, every swing, hit and tick of a rogue against a unit in an aura state
 * (Sanguinary Vein against one that bleeds, 2889).
 *
 * Every white swing is pinned to 1000 damage in the main hand and 500 in the off hand against no armor, so that its
 * number is the damage itself; a strike and a poison are read in thousandths of the same one without the aura.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kSinisterStrike = 1752;
        constexpr uint32 kInstantPoisonHit = 8680;

        /// What the rogue damage aura scenarios share: the pinned swing and the measured strike.
        class RogueDamageAuraScenario : public RogueProofScenario
        {
        public:
            RogueDamageAuraScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            /// Both weapons' rolls held to one value, so that a strike deals the same number each time.
            static void HoldWeapons(Player& p)
            {
                HoldWeaponDamage(p, BASE_ATTACK);
                HoldWeaponDamage(p, OFF_ATTACK);
            }

            /// One plain white swing of `p`'s `hand` at the Camel, its armor off, the swing pinned to 1000 in the main
            /// hand and 500 in the off hand (the fields hold the off hand's half already); the health the Camel lost.
            static int64 PinnedSwing(Player& p, Creature& camel, WeaponAttackType hand = BASE_ATTACK)
            {
                NoArmor(camel);
                CamelDamage(p, 1000);
                p.SetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE, 500.0f);
                p.SetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE, 500.0f);
                DropForced();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                return StrikeRead(p, &camel, hand).damage;
            }

            /// The damage of one Sinister Strike that hits and does not crit; 0 when it dealt none.
            int64 StrikeDamage(Player& p, Creature& camel)
            {
                NoArmor(camel);
                ReadyAgain(p, kSinisterStrike);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                SpellCastResult const result = Strike(p, camel, kSinisterStrike);
                p.Combat().AttackStop();
                std::vector<int64> const amounts = DamagesSince(m_rec, from, p, kSinisterStrike);
                if (result != SPELL_CAST_OK || amounts.empty())
                {
                    m_rec.Note("no Sinister Strike damage, cast " + RefusalName(result));
                    return 0;
                }
                return amounts.front();
            }

            /// `measured` in thousandths of `base`; one of `expected` when `measured` is within two damage of it (the
            /// engine truncates the base and the raised number each), else rounded. 0 without a base.
            static int64 Thousandths(int64 measured, int64 base, std::initializer_list<int64> expected)
            {
                if (base <= 0)
                {
                    return 0;
                }
                for (int64 share : expected)
                {
                    if (std::llabs(measured * 1000 - share * base) <= 2000)
                    {
                        return share;
                    }
                }
                return (measured * 1000 + base / 2) / base;
            }
        };

        /**
         * S2888 `rogue-vendetta-swings`: a level 85 orc rogue with no talents and a second one in his group. One step:
         * a main-hand and an off-hand swing, a Sinister Strike, an Instant Poison (its roll seeded) and a swing of the
         * other rogue, then the same under his Vendetta (79140, cast triggered), then a main-hand swing after it is
         * taken off.
         *
         * `main=<damage>,off=<damage>,strike=<thousandths>,poison=<thousandths>,friend=<damage>,over=<damage>`.
         * BUG `main=1000,off=500,strike=1200,poison=1200,friend=1000,over=1000` (the white swings gain nothing);
         * OK `main=1200,off=600,strike=1200,poison=1200,friend=1000,over=1000`.
         */
        class RogueVendettaSwings : public RogueDamageAuraScenario
        {
        public:
            RogueVendettaSwings() : RogueDamageAuraScenario("rogue-vendetta-swings", 2888, "rogueVendettaSwings") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kSinisterStrike }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 79140: 72 fields, fnv 96a52bed
{ 79140, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1126033369589759 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 343 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 68 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 8680: 26 fields, fnv 03a8504e
{ 8680, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                HoldWeapons(*p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (!mate)
                {
                    m_rec.Note("the other rogue was not spawned");
                    return;
                }
                int64 const mainBase = PinnedSwing(*p, *camel);
                int64 const offBase = PinnedSwing(*p, *camel, OFF_ATTACK);
                int64 const strikeBase = StrikeDamage(*p, *camel);
                int64 const poisonBase = PoisonDamage(*p, *camel);
                int64 const mateBase = PinnedSwing(*mate, *camel);

                p->CastSpell(camel, kVendetta, true);
                bool const marked = camel->Auras().HasAura(kVendetta);
                int64 const main = PinnedSwing(*p, *camel);
                int64 const off = PinnedSwing(*p, *camel, OFF_ATTACK);
                int64 const strike = StrikeDamage(*p, *camel);
                int64 const poison = PoisonDamage(*p, *camel);
                int64 const friendly = PinnedSwing(*mate, *camel);
                camel->Auras().RemoveAurasDueToSpell(kVendetta);
                int64 const over = PinnedSwing(*p, *camel);
                GroupBreak(*p);

                m_value = "main=" + std::to_string(main) + ",off=" + std::to_string(off) +
                          ",strike=" + std::to_string(Thousandths(strike, strikeBase, { 1200, 1000 })) +
                          ",poison=" + std::to_string(Thousandths(poison, poisonBase, { 1200, 1000 })) +
                          ",friend=" + std::to_string(friendly) + ",over=" + std::to_string(over);
                m_rec.Note(m_value);
                m_rec.Note("without the mark: main/off/strike/poison/friend " +
                           Slashed({ mainBase, offBase, strikeBase, poisonBase, mateBase }) +
                           ", with it: strike/poison " + Slashed({ strike, poison }) + ", marked " + Word(marked));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "main=1200,off=600,strike=1200,poison=1200,friend=1000,over=1000";
                std::string const detail = "Vendetta raises his white swings by a fifth as it does his abilities and "
                                           "poisons, for him alone and while it lasts";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The damage of one Instant Poison that hits and does not crit, its base roll seeded alike each time.
            int64 PoisonDamage(Player& p, Creature& camel)
            {
                DropForced();
                ArmPoison(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                RNG::Seed(kPoisonSeed);
                p.CastSpell(&camel, kInstantPoisonHit, true);
                std::vector<int64> const amounts = DamagesSince(m_rec, from, p, kInstantPoisonHit);
                return amounts.empty() ? 0 : amounts.front();
            }

            static constexpr uint32 kVendetta = 79140;
            static constexpr uint32 kPoisonSeed = 2888;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
        };

        /**
         * S2889 `rogue-damage-to-bleeding`: a level 85 orc rogue with Sanguinary Vein (79147) taught as a spell and a
         * warrior in his group. Step 1: a swing and a Sinister Strike on the clean Camel, the same while the warrior's
         * Rend bleed (94009) is on it, the bleed off again, then his Rupture with 5 combo points and 100000 attack
         * power on the clean Camel, read at its first tick (142 + 100 + 3750 = 3992, raised to 4630). Step 2: a swing
         * of the warrior and, his Rupture off, one of his own.
         *
         * `clean=<damage>,rend=<damage>,strike=<thousandths>,tick=<damage>,friend=<damage>,gone=<damage>`.
         * BUG `clean=1000,rend=1000,strike=1000,tick=3992,friend=1000,gone=1000` (a bleeding target takes no more);
         * OK `clean=1000,rend=1160,strike=1160,tick=4630,friend=1000,gone=1000`.
         */
        class RogueDamageToBleeding : public RogueDamageAuraScenario
        {
        public:
            RogueDamageToBleeding()
                : RogueDamageAuraScenario("rogue-damage-to-bleeding", 2889, "rogueDamageToBleeding") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(kTickWaitMs, kTickReadMs), Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kSanguinaryVein, kSinisterStrike, kRupture }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 79147: 49 fields, fnv 616372e0
{ 79147, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 303 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Bleeds(*p, *camel);
                }
                else if (k == 0)
                {
                    std::vector<int64> const ticks = TicksSince(m_rec, m_from, *p, kRupture);
                    m_tick = ticks.empty() ? 0 : ticks.front();
                }
                else if (!atRead)
                {
                    Gone(*p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "clean=" + std::to_string(m_clean) + ",rend=" + std::to_string(m_rend) +
                                          ",strike=" + std::to_string(m_strike) + ",tick=" + std::to_string(m_tick) +
                                          ",friend=" + std::to_string(m_friendly) + ",gone=" + std::to_string(m_gone);
                bool const ok = value == "clean=1000,rend=1160,strike=1160,tick=4630,friend=1000,gone=1000";
                std::string const detail = "Sanguinary Vein raises his swings, strikes and ticks on a bleeding target "
                                           "by 16 percent, whoever made it bleed, and no one else's";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The clean reads, the reads under the warrior's bleed, then Rupture on the clean Camel.
            void Bleeds(Player& p, Creature& camel)
            {
                HoldWeapons(p);
                Player* mate = FriendCaster(CLASS_WARRIOR);
                if (!mate)
                {
                    m_rec.Note("the warrior was not spawned");
                    return;
                }
                m_mate = mate->GetObjectGuid();
                m_clean = PinnedSwing(p, camel);
                int64 const strikeBase = StrikeDamage(p, camel);
                int64 const mateBase = PinnedSwing(*mate, camel);

                PutAura(&camel, kRendBleed, mate);
                bool const bleeding = camel.Auras().HasAuraState(AURA_STATE_BLEEDING);
                m_rend = PinnedSwing(p, camel);
                int64 const strike = StrikeDamage(p, camel);
                m_strike = Thousandths(strike, strikeBase, { 1160, 1000 });
                camel.Auras().RemoveAurasDueToSpell(kRendBleed);
                bool const stillBleeding = camel.Auras().HasAuraState(AURA_STATE_BLEEDING);

                SetAttackPower(p, 100000);
                ReadyAgain(p, kRupture);
                SetCombo(p, camel, 5);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                SpellCastResult const result = Strike(p, camel, kRupture);
                p.Combat().AttackStop();
                m_rec.Note("clean strike/warrior " + Slashed({ strikeBase, mateBase }) + ", under Rend bleeding " +
                           Word(bleeding) + ", strike " + std::to_string(strike) + ", after it bleeding " +
                           Word(stillBleeding) + ", Rupture " + RefusalName(result) + ", attack power " +
                           std::to_string(int64(p.GetTotalAttackPowerValue(BASE_ATTACK))));
            }

            /// The warrior's swing on the Camel he has Ruptured, then Rupture off and his own swing.
            void Gone(Player& p, Creature& camel)
            {
                Player* mate = m_mate ? sPlayerRegistry.Find(m_mate) : NULL;
                if (!mate)
                {
                    m_rec.Note("the warrior is gone");
                    return;
                }
                bool const ruptured = camel.Auras().HasAura(kRupture);
                m_friendly = PinnedSwing(*mate, camel);
                camel.Auras().RemoveAurasDueToSpell(kRupture);
                m_gone = PinnedSwing(p, camel);
                GroupBreak(p);
                m_rec.Note("ruptured at the warrior's swing " + std::string(Word(ruptured)));
            }

            static constexpr uint32 kSanguinaryVein = 79147;
            static constexpr uint32 kRupture = 1943;
            static constexpr uint32 kRendBleed = 94009;     ///< the bleed Rend 772 triggers
            static constexpr uint32 kTickWaitMs = 3000;
            static constexpr uint32 kTickReadMs = 2500;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 2;

            ObjectGuid m_mate;
            size_t m_from = 0;
            int64 m_clean = 0;
            int64 m_rend = 0;
            int64 m_strike = 0;
            int64 m_tick = 0;
            int64 m_friendly = 0;
            int64 m_gone = 0;
        };
    }

    void RegisterRogueDamageAurasScenarios(Runner& r)
    {
        r.Register(new RogueVendettaSwings());
        r.Register(new RogueDamageToBleeding());
    }
}
