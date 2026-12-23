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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorSlamBattleTrance.cpp
 * @brief The scenario of Battle Trance's free special attack against Slam (1938): a Slam that Bloodsurge made free and
 * Slam's off-hand blow keep it, a Slam that is paid for spends it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1938 `warrior-slam-battle-trance`: a level 85 human warrior in Battle Stance staged as a Fury warrior with
         * Single-Minded Fury (FuryPath() and 81099: 31 points), 15000 more attack power, Slam and Heroic Strike in his
         * kit, and a Camel three yards ahead with its armor taken to 0, him and the Camel held in combat in each act.
         * Battle Trance's buff (12964: -100 percent on the cost of its class mask, which holds Slam's and Heroic
         * Strike's bits, one charge, 15000 ms) and Bloodsurge's (46916) are put on him by call, he their caster. Each
         * cast is made in the act of a wait by the cast handler, a plain hit armed for each roll in the order they ask
         * (ArmSlam):
         *  1. the buffs of both put on him, a two-hander in his hands (so that no off-hand blow is cast, whatever the
         *     talent): Slam is instant (the cast time 0), costs nothing, casts 50783, and the buff of Battle Trance is
         *     still on him with its one charge, Bloodsurge's gone;
         *  2. Heroic Strike with rage 60 (the buff still on him): it costs nothing, and the buff is gone;
         *  3. Battle Trance's buff alone, his rage set full, Slam: the cast costs nothing (the live cast's cost 0) and
         *     takes its 1500 ms, and the buff is spent at its cast end (read a step later), as a Slam that is paid for
         *     spends it;
         *  4. a one-hander in each hand (the sword 70229 and the mace 63799), both buffs put on him: Slam casts 50783
         *     and the off hand's 97992, and the buff of Battle Trance is still on him.
         *
         * The client's text of Battle Trance reads "Your Bloodthirst, Mortal Strike and Shield Slam hits have a chance
         * to make your next special attack that costs more than 5 Rage consume no Rage"; the buff's class mask holds
         * Slam's bit, so the engine's cast-end rule for a charged modifier spends the charge at the first cast end of a
         * Slam that reaches it. On the master that is Slam's own cast, whether it was paid for or Bloodsurge made it
         * free. On the head the cast end of a Slam that Bloodsurge made free, and the cast end of every hit of Slam,
         * are refused the charge (ruling 32: the live bug of February 2011, when a free Slam spent the Trance, is not
         * copied), and a Slam that is paid for spends it at its own cast end as before.
         *
         * `slamBattleTrance`: `surge=<cast time ms>/<rage taken in tenths>/<hits logged>/<amounts in band>/<Battle
         * Trance's buff held after>/<Bloodsurge's held after>,strike=<rage before>/<rage after>/<buff held after>,
         * paid=<rage cost the live cast fixed>/<cast time ms>/<buff held after the cast ended>,pair=<hits logged>/<in
         * band>/<buff held after>`. Master (world 22.16.042): `surge=0/0/50782/yes/0/0,strike=600/300/0,paid=0/1500/0,
         * pair=50782/yes/0` (BUG: the Slam spent the buff, so the Heroic Strike was paid for, and the dual-wield pair
         * is 50782 alone). Head: `surge=0/0/50783/yes/1/0,strike=600/600/0,paid=0/1500/0,pair=50783+97992/yes/1` (OK).
         */
        class WarriorSlamBattleTrance : public WarriorSlamScenario
        {
        public:
            WarriorSlamBattleTrance() : WarriorSlamScenario("warrior-slam-battle-trance", 1938, "slamBattleTrance") {}

        protected:
            bool StagesSingleMindedFury() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kSlam, kHeroicStrike }; }

            void AfterStage(Player& p) override
            {
                m_twoHander = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kFree; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return SlamPrints({
// 85742: 26 fields, fnv 8757486b
{ 85742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12964 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12964: 26 fields, fnv 5fc04b5d
{ 12964, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 5782875239358677218 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                SettleSlam(st, k, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        camel->SetArmor(0);
                        reads["talent"] = Holds(p, kSingleMindedFury);
                        reads["known"] = p->HasSpell(kSlam) ? 1 : 0;
                        m_rec.Note("his attack power raised by " + U(uint32(kMoreAttackPower)) + " to " +
                                   U(uint32(AddAttackPower(*p, kMoreAttackPower))) + "; the Camel's armor taken to " + U(camel->GetArmor()) +
                                   "; his two-hander " + (m_twoHander ? "equipped" : "not equipped") + ", Single-Minded Fury held " +
                                   std::to_string(reads["talent"]));
                        break;
                    case kFree:
                        PutBuffs(*p, true, reads);
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        ReadBuffs(*p, reads);
                        break;
                    case kStrike:
                        CastStrike(*p, *camel, k, reads);
                        break;
                    case kPaid:
                        PutBuffs(*p, false, reads);
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        break;
                    default:
                        // the Slam of the step before has ended: its buff read before the next pair puts a fresh one on
                        st.seen[kPaid].reads["trance"] = Holds(p, kBattleTranceBuff);
                        reads["hands"] = GiveDualWield(*p) ? 1 : 0;
                        PutBuffs(*p, true, reads);
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        ReadBuffs(*p, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                SlamLogs const surge = LogsOf(st, kFree);
                SlamLogs const pair = LogsOf(st, kPair);
                int64 const taken = read(kFree, "rageBefore") - read(kFree, "rageAfter");
                std::string const value =
                    "surge=" + std::to_string(CastMsOf(kFree)) + "/" + std::to_string(taken) + "/" + surge.spells + "/" + Word(surge.inBand) + "/" +
                    std::to_string(read(kFree, "trance")) + "/" + std::to_string(read(kFree, "surge")) + ",strike=" +
                    std::to_string(read(kStrike, "before")) + "/" + std::to_string(read(kStrike, "after")) + "/" +
                    std::to_string(read(kStrike, "trance")) + ",paid=" + std::to_string(read(kPaid, "cost")) + "/" +
                    std::to_string(CastMsOf(kPaid)) + "/" + std::to_string(read(kPaid, "trance")) + ",pair=" + pair.spells + "/" +
                    Word(pair.inBand) + "/" + std::to_string(read(kPair, "trance"));
                bool const staged = m_twoHander && read(kStage, "talent") == 1 && read(kStage, "known") == 1 && read(kFree, "putTrance") == 1 &&
                                    read(kFree, "putSurge") == 1 && read(kPaid, "putTrance") == 1 && read(kPair, "putTrance") == 1 &&
                                    read(kPair, "putSurge") == 1 && read(kPair, "hands") == 1 && read(kFree, "cast") == int64(kSlam) &&
                                    read(kStrike, "cast") == int64(kHeroicStrike) && read(kPaid, "cast") == int64(kSlam) &&
                                    read(kPair, "cast") == int64(kSlam);
                if (!staged)
                {
                    return "INVALID(his two-hander or his dual-wield set did not hold, Single-Minded Fury or Slam was not his, a buff was not "
                           "put on him, or a cast was not taken by the spellbook; the notes name which: " + value + ")";
                }
                bool const ok = CastMsOf(kFree) == 0 && taken == 0 && surge.spells == "50783" && surge.inBand && read(kFree, "trance") == 1 &&
                                read(kFree, "charges") == 1 && read(kFree, "surge") == 0 && read(kStrike, "before") == 600 &&
                                read(kStrike, "after") == 600 && read(kStrike, "trance") == 0 && read(kPaid, "cost") == 0 &&
                                CastMsOf(kPaid) == 1500 && read(kPaid, "trance") == 0 && pair.spells == "50783+97992" && pair.inBand &&
                                read(kPair, "trance") == 1;
                std::string const detail =
                    "a Slam that Bloodsurge made free keeps Battle Trance's free ability (so does the off-hand blow, and every hit of Slam), the "
                    "next Heroic Strike then costs nothing and spends it, and a Slam that is paid for spends it at its cast end";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kFree, kStrike, kPaid, kPair,
                kSteps
            };

            /// Battle Trance's buff (rank 3's 85742 casts it): -100 percent on the cost, one charge, 15000 ms.
            static constexpr uint32 kBattleTranceBuff = 12964;
            /// Heroic Strike's cost in tenths (30 rage) and the rage Heroic Strike starts from (60).
            static constexpr uint32 kStrikeStartRage = 600;

            /// Battle Trance's buff put on him by call, fresh (one charge), he its caster, and Bloodsurge's too when
            /// `withSurge` (the holder taken off first). Kept in `reads`: `putTrance` and `putSurge`, held right after.
            void PutBuffs(Player& p, bool withSurge, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kBattleTranceBuff);
                p.Auras().RemoveAurasDueToSpell(kBloodsurgeBuff);
                PutAura(&p, kBattleTranceBuff, &p);
                reads["putTrance"] = Holds(&p, kBattleTranceBuff);
                if (withSurge)
                {
                    PutAura(&p, kBloodsurgeBuff, &p);
                }
                reads["putSurge"] = withSurge ? Holds(&p, kBloodsurgeBuff) : 1;
                m_rec.Note("Battle Trance's buff put on him: " + std::to_string(reads["putTrance"]) + ", Bloodsurge's: " +
                           (withSurge ? std::to_string(reads["putSurge"]) : std::string("not put")));
            }

            /// What a Slam that ended inside the act left on him: `trance` (Battle Trance's buff held), `charges` (its
            /// charges, -1 for none) and `surge` (Bloodsurge's held).
            void ReadBuffs(Player& p, std::map<std::string, int64>& reads)
            {
                reads["trance"] = Holds(&p, kBattleTranceBuff);
                reads["charges"] = ChargesOf(&p, kBattleTranceBuff);
                reads["surge"] = Holds(&p, kBloodsurgeBuff);
                m_rec.Note("after the Slam: Battle Trance's buff " + std::to_string(reads["trance"]) + " with " + std::to_string(reads["charges"]) +
                           " charges, Bloodsurge's " + std::to_string(reads["surge"]));
            }

            /// His Heroic Strike at the Camel with rage 60 and Battle Trance's buff as the last step left it. Kept in
            /// `reads`: `before` and `after` (his rage in tenths around the call), `cast` and `trance` (the buff held
            /// right after).
            void CastStrike(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                DropForced();
                DropForcedProcs();
                ReadyFoe(p, camel, kStrikeStartRage);
                ReadyAgain(p, kHeroicStrike);
                ForceCleanHits(p, 2);
                ArmBloodsurge(p, false);
                reads["before"] = int64(p.GetPower(POWER_RAGE));
                reads["cast"] = int64(CastAsHandler(&p, kHeroicStrike, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                reads["after"] = int64(p.GetPower(POWER_RAGE));
                reads["trance"] = Holds(&p, kBattleTranceBuff);
                m_rec.Note("his Heroic Strike at the Camel: cast " + std::to_string(reads["cast"]) + ", rage " + std::to_string(reads["before"]) +
                           " before and " + std::to_string(reads["after"]) + " after, Battle Trance's buff " + std::to_string(reads["trance"]));
            }

            bool m_twoHander = false;           ///< the two-hander held in his main hand
        };
    }

    void RegisterWarriorSlamBattleTranceScenarios(Runner& r)
    {
        r.Register(new WarriorSlamBattleTrance());
    }
}
