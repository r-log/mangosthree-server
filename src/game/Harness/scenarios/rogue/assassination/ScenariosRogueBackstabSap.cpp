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

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueBackstabSap.cpp
 * @brief Murderous Intent's energy at Backstab (2973), Blackjack's Groggy after Sap (2974) and after a Sap that is
 * cleared away (3068).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kBackstab = 53;
        constexpr uint32 kSap = 6770;

        /**
         * S2973 `rogue-murderous-intent`: a level 85 orc rogue with Murderous Intent (14159) taught as a spell, behind
         * the Camel, whose maximum health is 100000. A Backstab with 100 energy at 34% health, one at exactly 35%, and
         * one at 34% that is dodged.
         *
         * `below=<energy>,edge=<energy>,dodged=<energy>`: his energy right after each.
         * BUG `below=40,edge=40,dodged=88`; OK `below=70,edge=40,dodged=88` (100 - 60 + 30; a dodged one gets 48 of its
         * 60 back).
         */
        class RogueMurderousIntent : public RogueProofScenario
        {
        public:
            RogueMurderousIntent()
                : RogueProofScenario("rogue-murderous-intent", 2973, "rogueMurderousIntent") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kBackstab, kTalent }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 53: 72 fields, fnv a3a851f7
{ 53, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 109 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1069279085 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 79132: 26 fields, fnv fbd6a829
{ 79132, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14159: 49 fields, fnv 2ac60ced
{ 14159, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 255 }, { "eff0.EffectSpellClassMask.Flags", 4065152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 35 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kHealth);
                m_below = Backstab(*p, *camel, 34000, Combat::ForcedOutcome::Hit);
                m_edge = Backstab(*p, *camel, 35000, Combat::ForcedOutcome::Hit);
                m_dodged = Backstab(*p, *camel, 34000, Combat::ForcedOutcome::Dodge);
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (m_refused)
                {
                    return "INVALID(a Backstab was refused)";
                }
                std::string const value = "below=" + std::to_string(m_below) + ",edge=" + std::to_string(m_edge) +
                                          ",dodged=" + std::to_string(m_dodged);
                bool const ok = value == "below=70,edge=40,dodged=88";
                return value + (ok ? "(OK: " : "(BUG: ") + "a Backstab that lands on a target below 35% health gives "
                       "energy back at once)";
            }

        private:
            /// His energy right after one Backstab at the Camel, which holds `health`.
            int64 Backstab(Player& p, Creature& camel, uint32 health, Combat::ForcedOutcome hit)
            {
                PlaceBehind(p, camel, 3.0f);
                camel.SetHealth(health);
                ReadyAgain(p, kBackstab);
                ArmStrike(p, hit);
                SpellCastResult const result = Strike(p, camel, kBackstab);
                if (result != SPELL_CAST_OK)
                {
                    m_refused = true;
                    m_rec.Note("Backstab refused: " + RefusalName(result));
                }
                return int64(p.GetPower(POWER_ENERGY));
            }

            static constexpr uint32 kTalent = 14159;
            static constexpr uint32 kHealth = 100000;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            bool m_refused = false;
            int64 m_below = -1;
            int64 m_edge = -1;
            int64 m_dodged = -1;
        };

        /**
         * S2974 `rogue-blackjack`: a level 85 orc rogue with Blackjack (79125) taught as a spell and a second one in
         * his group, two Camels, both with their backs to him while he saps (a Camel that sees him is another matter).
         * He saps from Stealth, the Camels out of combat. Step 1: the other rogue's swing breaks a Sap; a second Camel
         * is sapped while the first one is; the same Camel is sapped twice; a Sap set to end after 0.1 s runs out, read
         * then, with whether he is in combat, and the Camel's swing at him while Groggy. Step 2: the sapped second
         * Camel is killed.
         *
         * `broken=<ms>,moved=<ms>,expired=<ms>,again=<ms>,dead=<ms>,swing=<thousandths>,fight=<yes|no>`: Groggy's time
         * left rounded up to a second (0 for none), and the Camel's swing against its swing before any Sap. BUG
         * `broken=0,moved=0,expired=0,again=0,dead=0,swing=1000,fight=no`; OK
         * `broken=8000,moved=8000,expired=8000,again=0,dead=0,swing=300,fight=no`.
         */
        class RogueBlackjack : public RogueProofScenario
        {
        public:
            RogueBlackjack() : RogueProofScenario("rogue-blackjack", 2974, "rogueBlackjack") {}

        protected:
            RogueBlackjack(char const* name, int order, char const* category)
                : RogueProofScenario(name, order, category) {}

            std::vector<Step> Steps() const override
            {
                Step kill = Kill(kKillMs);
                kill.target = 1;
                return { WaitRead(kExpireMs, kExpireReadMs), kill };
            }

            std::vector<uint32> KitSpells() const override { return { kStealth, kSap, kTalent }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 1.5f) };
            }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 98877: 26 fields, fnv fcb99c41
{ 98877, { { "eff0.present", 1 }, { "eff0.Effect", 176 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1784: 72 fields, fnv 675dbb43
{ 1784, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 30 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 16 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1084227584 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 129 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 6770: 26 fields, fnv 67da24d9
{ 6770, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79125: 26 fields, fnv ba87eed9
{ 79125, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79126: 26 fields, fnv a09e6e7f
{ 79126, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void AfterStage(Player& p) override
            {
                RogueProofScenario::AfterStage(p);
                Player* mate = FriendCaster(CLASS_ROGUE);
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                Creature* first = st.targets.empty() ? NULL : Get(st.targets[0]);
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!Mark(st, k, atRead) || !p || !mate || !first || !second)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Cases(*p, *mate, *first, *second);
                }
                else if (k == 0)
                {
                    m_expired = Groggy(*first);
                    m_fight = p->IsInCombat();
                    m_groggy = CamelSwing(*p, *first);
                    Reset(*p, *mate, *first, *second);
                    Sap(*p, *second);
                    DropForced();
                }
                else if (atRead)
                {
                    m_dead = Groggy(*second);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_sapped || !m_clean)
                {
                    return "INVALID(a Sap did not land or the Camel's swing did no damage)";
                }
                std::string const value = "broken=" + std::to_string(m_broken) + ",moved=" + std::to_string(m_moved) +
                                          ",expired=" + std::to_string(m_expired) +
                                          ",again=" + std::to_string(m_again) + ",dead=" + std::to_string(m_dead) +
                                          ",swing=" + std::to_string(Share()) + ",fight=" + Word(m_fight);
                bool const ok = value == "broken=8000,moved=8000,expired=8000,again=0,dead=0,swing=300,fight=no";
                return value + (ok ? "(OK: " : "(BUG: ") + "a Sap that ends otherwise than by death leaves its target "
                       "Groggy, who does 70% less damage)";
            }

        protected:
            /// The plain swing and the four Sap cases of step 1; the last Sap is left to run out.
            void Cases(Player& p, Player& mate, Creature& first, Creature& second)
            {
                m_clean = CamelSwing(p, first);

                Reset(p, mate, first, second);
                Sap(p, first);
                Swing(mate, first, BASE_ATTACK, Combat::ForcedOutcome::Hit);
                m_rec.Note("after the other rogue's swing: Sap " + std::to_string(Holds(&first, kSap)));
                m_broken = Groggy(first);

                Reset(p, mate, first, second);
                Sap(p, first);
                Sap(p, second);
                m_moved = Groggy(first);

                Reset(p, mate, first, second);
                Sap(p, first);
                Sap(p, first);
                m_again = Groggy(first);

                Reset(p, mate, first, second);
                Sap(p, first);
                if (SpellAuraHolder* holder = first.Auras().GetSpellAuraHolder(kSap))
                {
                    holder->SetAuraDuration(kShortMs);
                }
                DropForced();
            }

            /// Sap from Stealth, a hit; a note and `INVALID` when it does not land.
            void Sap(Player& p, Creature& camel)
            {
                if (!InStealth(p))
                {
                    EnterStealth(p);
                }
                ReadyAgain(p, kSap);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                SpellCastResult const result = Strike(p, camel, kSap);
                if (result != SPELL_CAST_OK || !Holds(&camel, kSap))
                {
                    m_sapped = false;
                    m_rec.Note("Sap did not land: " + RefusalName(result));
                }
            }

            /// Both Camels without Sap and Groggy (Sap first: its removal leaves a Groggy), turned from him, and
            /// everyone out of combat.
            static void Reset(Player& p, Player& mate, Creature& first, Creature& second)
            {
                for (Creature* camel : { &first, &second })
                {
                    camel->Auras().RemoveAurasDueToSpell(kSap);
                    camel->Auras().RemoveAurasDueToSpell(kGroggy);
                    camel->NearTeleportTo(camel->Where().X(), camel->Where().Y(), camel->Where().Z(),
                                          p.Where().Facing());
                    camel->Combat().CombatStop(true);
                }
                mate.Combat().CombatStop(true);
                p.Combat().CombatStop(true);
            }

            /// The health one white swing of the Camel takes from him, its weapon damage held to 10000 and his armor
            /// off; it faces him for it.
            int64 CamelSwing(Player& p, Creature& camel)
            {
                PlaceTarget(p, camel, 3.0f);
                camel.SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, kCamelHit);
                camel.SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, kCamelHit);
                camel.UpdateDamagePhysical(BASE_ATTACK);
                NoArmor(p);
                uint32 const full = StageMaxHealth(p, kHealth);
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                camel.Combat().AttackerStateUpdate(&p);
                camel.Combat().AttackStop();
                DropForced();
                return int64(full) - int64(p.GetHealth());
            }

            /// Groggy's time left on `camel`, rounded up to a second; 0 when it has none.
            static int64 Groggy(Unit const& camel)
            {
                int32 const left = LeftOf(camel, kGroggy);
                return left <= 0 ? left : (left + 999) / 1000 * 1000;
            }

            /// The Groggy swing in thousandths of the plain one: 300 or 1000 when it is within two damage of it, else
            /// rounded.
            int64 Share() const
            {
                for (int64 share : { 300, 1000 })
                {
                    if (std::llabs(m_groggy * 1000 - share * m_clean) <= 2000)
                    {
                        return share;
                    }
                }
                return (m_groggy * 1000 + m_clean / 2) / m_clean;
            }

            static constexpr uint32 kTalent = 79125;
            static constexpr uint32 kGroggy = 79126;
            static constexpr float kCamelHit = 10000.0f;
            static constexpr uint32 kHealth = 1000000;
            static constexpr int32 kShortMs = 100;
            static constexpr uint32 kExpireMs = 1500;
            static constexpr uint32 kExpireReadMs = 300;
            static constexpr uint32 kKillMs = 1000;
            static constexpr size_t kSteps = 2;

            ObjectGuid m_mate;
            bool m_sapped = true;
            bool m_fight = false;
            int64 m_clean = 0;
            int64 m_groggy = 0;
            int64 m_broken = -1;
            int64 m_moved = -1;
            int64 m_again = -1;
            int64 m_expired = -1;
            int64 m_dead = -1;
        };

        /**
         * S3068 `rogue-sap-cleared`: Blackjack's rogue saps the Camel four times, and each Sap is taken off another
         * way. `arena`: the clean-up of a player leaving an arena (UnitAuras::RemoveArenaAuras). `rogue`: the call that
         * takes his auras off others as he leaves a map. `target`: the same call for the Camel. `removed`: a plain
         * removal, as a trinket's is. Each value is Groggy's time left after it, rounded up to a second.
         *
         * BUG on the base: `arena=0,rogue=8000,target=8000,removed=8000`. OK
         * `arena=0,rogue=0,target=0,removed=8000`.
         */
        class RogueSapCleared : public RogueBlackjack
        {
        public:
            RogueSapCleared() : RogueBlackjack("rogue-sap-cleared", 3068, "rogueSapCleared") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Player* mate = sPlayerRegistry.Find(m_mate);
                Creature* first = st.targets.empty() ? NULL : Get(st.targets[0]);
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!Mark(st, k, atRead) || !p || !mate || !first || !second)
                {
                    return;
                }
                if (atRead)
                {
                    GroupBreak(*p);
                    return;
                }
                static char const* const names[] = { "arena", "rogue", "target", "removed" };
                for (uint32 way = 0; way < 4; ++way)
                {
                    Reset(*p, *mate, *first, *second);
                    Sap(*p, *first);
                    switch (way)
                    {
                        case 0:
                            first->Auras().RemoveArenaAuras(true);
                            break;
                        case 1:
                            p->Auras().RemoveNotOwnTrackedTargetAuras();
                            break;
                        case 2:
                            first->Auras().RemoveNotOwnTrackedTargetAuras();
                            break;
                        default:
                            first->Auras().RemoveAurasDueToSpell(kSap);
                            break;
                    }
                    m_cleared = m_cleared && !Holds(first, kSap);
                    m_value += (way ? "," : "") + std::string(names[way]) + "=" + std::to_string(Groggy(*first));
                }
                Reset(*p, *mate, *first, *second);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_sapped || !m_cleared)
                {
                    return "INVALID(a Sap did not land or did not go)";
                }
                bool const ok = m_value == "arena=0,rogue=0,target=0,removed=8000";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a Sap cleared away with the rogue's or the target's leaving leaves no Groggy)";
            }

        private:
            std::string m_value;
            bool m_cleared = true;
        };
    }

    void RegisterRogueBackstabSapScenarios(Runner& r)
    {
        r.Register(new RogueMurderousIntent());
        r.Register(new RogueBlackjack());
        r.Register(new RogueSapCleared());
    }
}
