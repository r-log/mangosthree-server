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
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorVictoryRush.cpp
 * @brief The scenario of Victory Rush's damage, heal and state, and of the glyphs that lengthen Victorious and strengthen
 * the heal (1834).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Victory Rush (34428), Glyph of Victory Rush (58104: Victorious lasts 5 s more) and the glyph
        /// that raises the heal (58382), as prints.py writes them from the client data; the base prints (the stances,
        /// Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& VictoryRushPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 34428: 49 fields, fnv 2217e91d
{ 34428, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 136 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 58104: 26 fields, fnv fd047863
{ 58104, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1125899906842624 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58382: 49 fields, fnv 258bdc03
{ 58382, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 1099511627776 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of Victory Rush (34428), Impending Victory's second rank (80129: 50%, effect 0 holds 5) and
        /// the Victorious it casts (82368), as prints.py writes them from the client data; the base prints (the
        /// stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& VictoryRushSpendPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 34428: 49 fields, fnv 2217e91d
{ 34428, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 136 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 80129: 26 fields, fnv 1fe0b10b
{ 80129, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82368: 26 fields, fnv ba87eed9
{ 82368, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1834 `warrior-victory-rush`: a level 85 human warrior in Battle Stance, taught Victory Rush (34428), with four
         * Camels in reach (a yard and a half and three yards to the side of the first, three yards ahead of him).
         *  1. He kills the first Camel with a plain blow: Victorious (32216) comes on him with its aura state; its length
         *     is read.
         *  2. His health is set to a tenth of his maximum, a plain hit forced, and he casts Victory Rush at the third Camel:
         *     it hits for 56% of his attack power and heals him by 20% of his maximum health, and the state is cleared
         *     and Victorious goes with it, as the retail 4.3.4 sniff (build 15595, 2012-05-28) shows after each of its
         *     14 casts.
         *  3. He casts it again at the same Camel: it is refused for his aura state.
         *  4. The first Victorious is taken off him by call, Glyph of Victory Rush (58382, the heal) and the glyph of
         *     Victorious's length (58104) are put on him by call, he their caster, and kAddedAttackPower more attack power is
         *     added as an item's stat adds it. He kills the second Camel: Victorious lasts 5 s more, 25 s.
         *  5. His health is set to a tenth again, a plain hit forced, and he casts Victory Rush at the fourth Camel: the heal
         *     is 30% of his maximum health, the damage is 56% of the greater attack power, and the state is cleared and
         *     Victorious (the 25 s one of step 4, read at the kill before the cast) is gone.
         * His Victory Rush cooldown is taken off him by call before each cast. The armor and the done bonuses are the same
         * for both hits, so the ratio of the two amounts is the ratio of the two attack powers.
         *
         * `victoryRush`: `victorious=<first length>/<second length ms>,after=<Victorious's length after the first
         * cast>/<after the second>,state=<after the first cast>/<after the second>,again=<the
         * refusal>,ap=<first>/<second>,amounts=<first>/<second>,ratio=<measured>/<wanted>,heal=<first>/<second>` (the
         * heals in thousandths of his maximum health). OK at `victorious=20000/25000,after=0/0,state=0/0,
         * again=caster-aurastate`, the ratio within 1% of the wanted one and the heal `200/300`. At master the buff
         * stays on him after each cast and `after` reads its length, `20000/25000` (the first two fields and the state
         * hold there): BUG.
         */
        class WarriorVictoryRush : public WarriorStrikeScenario
        {
        public:
            WarriorVictoryRush() : WarriorStrikeScenario("warrior-victory-rush", 1834, "victoryRush") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kVictoryRush }; }

            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second, third and fourth Camel, to the side of the first
                return { std::make_pair(0.0f, 1.5f), std::make_pair(0.0f, -1.5f), std::make_pair(0.0f, 3.0f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(500));
                steps.push_back(Kill(1000));                                // the first Camel
                steps.push_back(StrikeStep(2, false));                      // the third Camel
                steps.push_back(StrikeStep(2, true));                       // refused: the state is gone
                Step kill = Kill(1000);
                kill.target = 1;                                            // the second Camel
                steps.push_back(kill);
                steps.push_back(StrikeStep(3, false));                      // the fourth Camel
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return VictoryRushPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == kFirstCast || k == kSecondCast)
                    {
                        reads["ap"] = AttackPowerOf(*p);
                        reads["maxHealth"] = int64(p->GetMaxHealth());
                    }
                    return;
                }
                reads["state"] = p->Auras().HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
                reads["length"] = int64(HolderDuration(p, kVictorious));
                m_rec.Note("step " + U(k) + ": Victorious " + U(uint32(Holds(p, kVictorious))) + ", its length " +
                           std::to_string(reads["length"]) + " ms, Victory Rush's state " + U(uint32(reads["state"])));
                if (k == kKill)
                {
                    PrepareCast(*p);
                }
                else if (k == kRefused)
                {
                    // the second kill: the first Victorious off him, the glyphs on him, and more attack power for the second cast
                    p->Auras().RemoveAurasDueToSpell(kVictorious);
                    PutAura(p, kGlyphOfVictoryRush, p);
                    PutAura(p, kGlyphOfVictorious, p);
                    AddAttackPower(*p, kAddedAttackPower);
                    m_rec.Note("the glyphs " + U(kGlyphOfVictoryRush) + " and " + U(kGlyphOfVictorious) + " put on him by call: " +
                               HolderOf(p, kGlyphOfVictoryRush) + ", " + HolderOf(p, kGlyphOfVictorious) +
                               "; his attack power raised by " + U(uint32(kAddedAttackPower)) + " to " + U(uint32(AttackPowerOf(*p))));
                }
                else if (k == kSecondKill)
                {
                    PrepareCast(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const lengthFirst = Kept(st, kKill, "length");
                int64 const lengthSecond = Kept(st, kSecondKill, "length");
                // after each cast: Victorious's length while he still holds it, 0 when the cast took it off (HolderDuration
                // reads -1 for no holder)
                int64 const afterFirst = std::max<int64>(Kept(st, kFirstCast, "length"), 0);
                int64 const afterSecond = std::max<int64>(Kept(st, kSecondCast, "length"), 0);
                int64 const stateFirst = Kept(st, kFirstCast, "state");
                int64 const stateSecond = Kept(st, kSecondCast, "state");
                int32 const refusal = CastFailedResult(kRefused, kVictoryRush);
                int64 const apFirst = Kept(st, kFirstCast, "ap");
                int64 const apSecond = Kept(st, kSecondCast, "ap");
                int64 const amountFirst = st.seen[kFirstCast].logRead ? int64(st.seen[kFirstCast].amount) : 0;
                int64 const amountSecond = st.seen[kSecondCast].logRead ? int64(st.seen[kSecondCast].amount) : 0;
                double const wanted = double(apSecond) / double(std::max<int64>(apFirst, 1));
                double const measured = amountFirst > 0 ? double(amountSecond) / double(amountFirst) : 0.0;
                int64 const healFirst = HealPermille(kFirstCast, st);
                int64 const healSecond = HealPermille(kSecondCast, st);
                std::string const value = "victorious=" + std::to_string(lengthFirst) + "/" +
                                          std::to_string(lengthSecond) + ",after=" + std::to_string(afterFirst) + "/" +
                                          std::to_string(afterSecond) + ",state=" + std::to_string(stateFirst) + "/" +
                                          std::to_string(stateSecond) + ",again=" + RefusalName(refusal) + ",ap=" +
                                          std::to_string(apFirst) + "/" + std::to_string(apSecond) + ",amounts=" +
                                          std::to_string(amountFirst) + "/" + std::to_string(amountSecond) +
                                          ",ratio=" + Thousandths(measured) + "/" + Thousandths(wanted) + ",heal=" +
                                          std::to_string(healFirst) + "/" + std::to_string(healSecond);
                bool const ok = lengthFirst == 20000 && lengthSecond == 25000 && afterFirst == 0 &&
                                afterSecond == 0 && stateFirst == 0 && stateSecond == 0 &&
                                refusal == SPELL_FAILED_CASTER_AURASTATE && amountFirst > 0 && amountSecond > 0 &&
                                apSecond > apFirst && NearTo(measured, wanted, 1.0, 0.0) && healFirst == 200 &&
                                healSecond == 300;
                std::string const detail =
                    "a kill puts Victorious (32216, 20 s) and its state on him, Victory Rush hits for 56% of his "
                    "attack power, heals him by 20% of his maximum health and clears the state and takes Victorious "
                    "off him, a second cast is refused for his aura state, and with the glyphs on him Victorious "
                    "lasts 25 s and the heal is 30%";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kVictorious = 32216;
            static constexpr uint32 kGlyphOfVictorious = 58104;
            static constexpr uint32 kGlyphOfVictoryRush = 58382;
            static constexpr int32 kAddedAttackPower = 1000;
            static constexpr uint32 kSteps = 6;
            static constexpr uint32 kKill = 1;
            static constexpr uint32 kFirstCast = 2;
            static constexpr uint32 kRefused = 3;
            static constexpr uint32 kSecondKill = 4;
            static constexpr uint32 kSecondCast = 5;

            /// A cast of Victory Rush at the Camel `camel`, with its cooldown taken off him first; `refusal` for the cast
            /// the aura state refuses (the own category judges it).
            static Step StrikeStep(uint32 camel, bool refusal)
            {
                Step strike = Cast(kVictoryRush, false);
                strike.target = camel;
                strike.clearCooldown = true;
                strike.refusal = refusal;
                return strike;
            }

            /// His health set to a tenth of its maximum, so that the heal is all of it, and a plain hit forced.
            void PrepareCast(Player& p)
            {
                p.SetHealth(std::max<uint32>(p.GetMaxHealth() / 10, 1));
                ForceCleanHit(p);
                m_rec.Note("his health set to " + U(p.GetHealth()) + " of " + U(p.GetMaxHealth()) + ", a plain hit forced");
            }

            /// What the heal log of Victory Rush on him in step k's windows healed, with the overheal, as thousandths of his
            /// maximum health; -1 when no log came.
            int64 HealPermille(uint32 k, St const& st) const
            {
                Player* p = sPlayerRegistry.Find(st.player);
                if (!p)
                {
                    return -1;
                }
                int64 const maxHealth = Kept(st, k, "maxHealth");
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 healed = 0;
                uint32 logs = 0;
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellHealLog log;
                    if (packet.opcode != SMSG_SPELLHEALLOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kVictoryRush || log.target != p->GetObjectGuid().GetRawValue())
                    {
                        continue;
                    }
                    ++logs;
                    healed += int64(log.heal) + int64(log.overheal);
                }
                return logs && maxHealth > 0 ? (healed * 1000 + maxHealth / 2) / maxHealth : -1;
            }
        };

        /**
         * S1980 `warrior-victory-rush-spend`: S1834's stage (a level 85 human warrior in Battle Stance with three
         * Camels in reach: the first three yards ahead of him, held in combat, the other two a yard and a half to
         * either side of it), his maximum health 150000, taught Victory Rush (34428) and Impending Victory's second
         * rank (80129, so that the heal row reads its 5; it procs only from Devastate, which is never cast, but a melee
         * hit still draws its chance before its mask). Each step is its own act: a cast is made, or a white swing, and
         * before each one his health is halved, a plain hit forced (a hit, no block and no crit for the cast, a hit for
         * the swing), the failing answer of 80129's chance armed, each three times (the margin of three for every draw
         * point), and the cooldown taken off him; what no roll took is dropped after the act. Nothing is taken off him
         * between the acts, so that what an act leaves on him is what the next one finds:
         *  1. Victorious (32216) is put on him, he its caster, as a buff from a kill a second ago (a second of its
         *     length taken off, as an earlier kill's buff has lost it when the cast begins); Victory Rush at the first
         *     Camel: the heal log on him is 20% of 150000, 30000, and the retail 4.3.4 sniff (build 15595, 2012-05-28)
         *     shows the buff's slot cleared within 0 to 405 ms after each of its 14 casts: 32216 is gone after the
         *     cast;
         *  2. Victorious of Impending Victory (82368) is put on him: the heal is 5%, 7500, and 82368 is gone;
         *  3. the second Camel's health is set to 1 and a plain white swing kills it: Victorious State (32215) procs
         *     and casts 32216 by the engine's path (no put). Read: whether 32216 is held, how long it has left, and
         *     what is left of Impending Victory's 82368 (noted only);
         *  4. Victory Rush at the first Camel again, with nothing put on him: it is cast or refused (the result is
         *     read);
         *  5. Victorious (32216) is put on him as in step 1, the third Camel's health is set to 1 and Victory Rush
         *     kills it: the kill's proc gives him a fresh 32216 inside the cast, before the after-cast row runs, and
         *     the row leaves that one: 32216 is held after the cast, its length 20000.
         *
         * The kills give experience, which Victorious State's proc asks for (UnitAuraProcHandler.cpp:587-596: the
         * killer is a player and `Player::isHonorOrXPTarget` is true, PlayerReward.cpp:50-62): the Camel (50249) is
         * level 85, above the gray level of a level 85 player, and `Creature::GrantsXPAtKill` (Creature.h) is true
         * for a creature that is no totem, no pet and has no no-experience flag; the first kill of 1811 and 1834
         * (`kill=11`, `victorious=20000/25000`, OK on the record run) is the same Camel killed the same way
         * (`Unit::DealDamage`).
         *
         * The rule that makes the two Victorious auras replace one another, read and not changed. 32216 and 82368 are
         * both family 4 with mask word 1 bit 18, one DUMMY aura effect, 20 s, the same name and the same icon (2053),
         * and neither has a modifier aura. `Unit::AddSpellAuraHolder` (UnitAura.cpp:711-716) asks
         * `RemoveNoStackAurasDueToAuraHolder` (:917) for each holder the unit has. Both are SPELL_NORMAL
         * (`GetSpellSpecific`), so the spell-specific branches (:993-1055) pass, and the generic branch (:1058-1086)
         * asks `SpellMgr::IsNoStackSpellDueToSpell` (:1066). Neither the warrior's stacking table
         * (`WarriorSpellsStack`) nor the stance table names them, and the family switch has no warrior case, so the
         * answer is the "more generic checks" of SpellMgr.cpp:2565-2591: the same non-zero icon and no ADD_FLAT or
         * ADD_PCT modifier aura means they do not stack, and the branch takes the HELD holder off
         * (`RemoveAurasDueToSpell(i_spellId)`, UnitAura.cpp:1074) before the new one is added. So whichever Victorious
         * comes last replaces the other, in either order, and none is ever refused. The record run's "the put of 32216
         * did not take" was the old third step's own order: it put 32216 and at once 82368, which took the 32216 off.
         * The exception for a spell a talent aura can affect (:1060-1064) does not reach the kill's proc: it asks the
         * class mask of Victorious State's effect (`IsSpellCanAffectSpell`, SpellMgr.cpp:2644-2654) and that effect has
         * none (fingerprint 32215).
         *
         * What each tree leaves after step 2: the head's after-cast row takes 82368 off, so nothing stands; the master
         * leaves it (82368 having replaced the kill's 32216 of step 1 at its put). The real kill of step 3 casts a new
         * 32216, which by the rule above replaces the 82368 that lingers at the master, so the step reads the same on
         * both trees: it is a proof, not a bug of the master (the lingering buff never blocks the next kill's buff, and
         * Victory Rush can be cast after it). The spend's fix shows in `kill` and `impending`, and in the heal of the
         * cast after a kill and an Impending Victory that a lingering 32216 would have made 20% (#959's edge: it cannot
         * happen, the put of 82368 takes the 32216 away).
         *
         * `victoryRushSpend`: `spend=kill:<heal>:<32216 held after>,impending:<heal>:<82368 held after>,next=<32216
         * held after the real kill>/<its length>/<step 4's cast>,kills=<32216 held after the killing cast>/<its
         * length>`. The remaining time of the real kill's 32216 is read and noted, and judged to be more than none and
         * not more than its length (the stepped clock decides the exact value, so it is not printed). OK at
         * `spend=kill:30000:0,impending:7500:0,next=1/20000/hit,kills=1/20000`. The master keeps the buffs a cast used:
         * `spend=kill:30000:1,impending:7500:1,next=1/20000/hit,kills=1/20000` (BUG on the first two held fields only;
         * the heals are the design's on both trees: 82368 has taken the kill's 32216 off before the second cast, so the
         * heal is 5% there too, and `next` and `kills` read the same).
         */
        class WarriorVictoryRushSpend : public WarriorStrikeScenario
        {
        public:
            WarriorVictoryRushSpend() : WarriorStrikeScenario("warrior-victory-rush-spend", 1980, "victoryRushSpend") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kVictoryRush, kImpendingVictory }; }

            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second and the third Camel, to either side of the first
                return { std::make_pair(0.0f, 1.5f), std::make_pair(0.0f, -1.5f) };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(500));
                steps.push_back(RushStep(0));                               // 1: the kill's Victorious put on him
                steps.push_back(RushStep(0));                               // 2: Impending Victory's put on him
                Step kill = Wait(1000);                                     // 3: a white swing kills the second Camel
                kill.target = 1;
                steps.push_back(kill);
                steps.push_back(RushStep(0));                               // 4: nothing put on him
                Step killing = KillingCast(kVictoryRush, false);            // 5: the third Camel's health is 1 by then
                killing.target = 2;
                killing.clearCooldown = true;
                steps.push_back(killing);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return VictoryRushSpendPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                // a Camel is dead in the read of a kill: only the preparations need the next one
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == kRealKill && camel)
                    {
                        WhiteSwingKill(*p, *camel, reads);
                    }
                    // every answer and outcome the act left unspent dropped
                    ClearForced();
                    return;
                }
                if (k >= kKillCast)
                {
                    reads["kill"] = Holds(p, kVictorious);
                    reads["impending"] = Holds(p, kImpendingVictorious);
                    reads["state"] = p->Auras().HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
                    reads["length"] = int64(HolderDuration(p, kVictorious));
                    SpellAuraHolder* held = p->Auras().GetSpellAuraHolder(kVictorious);
                    reads["left"] = held ? int64(held->GetAuraDuration()) : -1;
                    m_rec.Note("step " + U(k) + ": Victorious " + U(uint32(reads["kill"])) + " (length " +
                               std::to_string(reads["length"]) + " ms, left " + std::to_string(reads["left"]) +
                               " ms), Victorious of Impending Victory " + U(uint32(reads["impending"])) +
                               ", Victory Rush's state " + U(uint32(reads["state"])));
                }
                if (k == kRealKill)
                {
                    reads["slain"] = camel && !camel->IsAlive() ? 1 : 0;
                }
                if (k + 1 < kSteps && k + 1 != kRealKill)
                {
                    if (Creature* next = Get(TargetOf(st, k + 1)))
                    {
                        PrepareCast(*p, *next, k + 1, reads);
                    }
                }
                else if (k + 1 == kRealKill)
                {
                    // the swing is made in its own act
                    reads["maxHealth"] = int64(StageMaxHealth(*p, kHealth));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(kSteps) + ")";
                }
                int64 const healKill = HealOf(st, kKillCast);
                int64 const healImpending = HealOf(st, kImpendingCast);
                int64 const heldKill = Kept(st, kKillCast, "kill");
                int64 const heldImpending = Kept(st, kImpendingCast, "impending");
                int64 const heldNext = Kept(st, kRealKill, "kill");
                int64 const lengthNext = Kept(st, kRealKill, "length");
                int64 const leftNext = Kept(st, kRealKill, "left");
                std::string const castNext = CastWord(st, kNextCast, kVictoryRush);
                int64 const heldKilling = Kept(st, kKillingCast, "kill");
                int64 const lengthKilling = Kept(st, kKillingCast, "length");
                std::string const value = "spend=kill:" + std::to_string(healKill) + ":" +
                                          std::to_string(heldKill) + ",impending:" + std::to_string(healImpending) +
                                          ":" + std::to_string(heldImpending) + ",next=" +
                                          std::to_string(heldNext) + "/" + std::to_string(lengthNext) + "/" +
                                          castNext + ",kills=" + std::to_string(heldKilling) + "/" +
                                          std::to_string(lengthKilling);
                // the read before each act keeps what it staged for it, and the swing did what it was armed to do
                bool const staged = Kept(st, kBeforeKill, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kKillCast, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kImpendingCast, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kRealKill, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kNextCast, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kBeforeKill, "put") == 1 && Kept(st, kKillCast, "put") == 1 &&
                                    Kept(st, kNextCast, "put") == 1 && Kept(st, kNextCast, "camelHealth") == 1 &&
                                    Kept(st, kRealKill, "swungHealth") == 1 && Kept(st, kRealKill, "answered") == 1 &&
                                    Kept(st, kRealKill, "slain") == 1 &&
                                    CastFailedResult(kKillCast, kVictoryRush) < 0 &&
                                    CastFailedResult(kImpendingCast, kVictoryRush) < 0 &&
                                    CastFailedResult(kKillingCast, kVictoryRush) < 0 && healKill >= 0 &&
                                    healImpending >= 0;
                if (!staged)
                {
                    return value + "(INVALID: a cast was refused, the buffs were not put on him, the white swing did "
                                   "not kill the Camel it was forced against, or a health was not as set)";
                }
                bool const ok = healKill == kHealth / 5 && healImpending == kHealth / 20 && heldKill == 0 &&
                                heldImpending == 0 && heldNext == 1 && lengthNext == int64(kVictoriousLength) &&
                                leftNext > 0 && leftNext <= int64(kVictoriousLength) && castNext == "hit" &&
                                heldKilling == 1 && lengthKilling == int64(kVictoriousLength);
                std::string const detail =
                    "each Victory Rush takes the Victorious it used off him as it is cast (32216, 82368), as the "
                    "retail sniff shows, and leaves the one its own killing blow gave; the heal is 20% of his maximum "
                    "health after a kill and 5% after Impending Victory; a kill by a white swing gives him 32216 "
                    "whatever lingered, and Victory Rush can be cast after it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kVictorious = 32216;
            static constexpr uint32 kImpendingVictorious = 82368;
            static constexpr uint32 kImpendingVictory = 80129;
            static constexpr uint32 kHealth = 150000;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kAnswers = 3;
            static constexpr uint32 kSteps = 6;
            static constexpr uint32 kBeforeKill = 0;
            static constexpr uint32 kKillCast = 1;
            static constexpr uint32 kImpendingCast = 2;
            static constexpr uint32 kRealKill = 3;
            static constexpr uint32 kNextCast = 4;
            static constexpr uint32 kKillingCast = 5;
            static constexpr int32 kVictoriousLength = 20000;
            static constexpr int32 kAgedMs = 1000;

            /// A cast of Victory Rush at the Camel `camel`, its cooldown taken off him first.
            static Step RushStep(uint32 camel)
            {
                Step rush = Cast(kVictoryRush, false);
                rush.target = camel;
                rush.clearCooldown = true;
                return rush;
            }

            /// `kAnswers` answers for every roll the next act draws, the earlier ones' leftovers dropped first: for a
            /// cast a hit, no block and no crit; for a white swing a hit; and for each, the failing answer of 80129's
            /// chance (a melee hit draws it before its mask).
            static void ArmAnswers(Player& p, bool whiteSwing)
            {
                DropForced();
                DropForcedProcs();
                for (uint32 answer = 0; answer < kAnswers; ++answer)
                {
                    if (whiteSwing)
                    {
                        Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    }
                    else
                    {
                        Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                        Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                        Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                    ForceProc(p, kImpendingVictory, false);
                }
            }

            /// The act of the real kill: him and the Camel held in combat, its health set to 1, a plain white swing
            /// forced, and one white swing at it by call (StrikeRead): Victorious State's proc gives him 32216 by the
            /// engine's path. What the swing did is kept for the read.
            void WhiteSwingKill(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                camel.SetHealth(1);
                reads["swungHealth"] = int64(camel.GetHealth());
                ArmAnswers(p, true);
                SwingRead const swing = StrikeRead(p, &camel);
                reads["answered"] = swing.answered && swing.forced == Combat::ForcedOutcome::Hit ? 1 : 0;
                reads["swingDamage"] = swing.damage;
                m_rec.Note("a plain white swing at the Camel of health 1: " +
                           std::string(swing.answered ? "answered" : "not answered") + ", it lost " +
                           std::to_string(swing.damage) + " health, " + (camel.IsAlive() ? "alive" : "dead") +
                           "; Victorious " + HolderOf(&p, kVictorious) + ", Victorious of Impending Victory " +
                           HolderOf(&p, kImpendingVictorious));
            }

            /// Everything the cast of step `next` needs, in the read before it: him and its Camel held in combat, the
            /// Camel's health large (1 for the killing cast), the buffs of that cast put on him by call (32216 aged by
            /// a second for the casts of a kill's buff; what an earlier act left on him stays: that is the engine's
            /// rule at work, and the master's), his maximum health staged and half of it set, and the answers armed.
            void PrepareCast(Player& p, Creature& camel, uint32 next, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                if (next != kKillingCast)
                {
                    camel.SetMaxHealth(kCamelHealth);
                }
                camel.SetHealth(next == kKillingCast ? 1 : kCamelHealth);
                bool const kill = next == kKillCast || next == kKillingCast;
                bool const impending = next == kImpendingCast;
                if (kill)
                {
                    PutAura(&p, kVictorious, &p);
                    // a buff from a kill a second ago: a holder's timer has run since it was put on, as that of an
                    // earlier kill's buff has when the cast begins
                    if (SpellAuraHolder* held = p.Auras().GetSpellAuraHolder(kVictorious))
                    {
                        held->SetAuraDuration(held->GetAuraMaxDuration() - kAgedMs);
                    }
                }
                if (impending)
                {
                    PutAura(&p, kImpendingVictorious, &p);
                }
                ArmAnswers(p, false);
                reads["maxHealth"] = int64(StageMaxHealth(p, kHealth));
                reads["camelHealth"] = int64(camel.GetHealth());
                p.SetHealth(kHealth / 2);
                reads["put"] = (!kill || Holds(&p, kVictorious) == 1) &&
                               (!impending || Holds(&p, kImpendingVictorious) == 1) ? 1 : 0;
                m_rec.Note("for the cast of step " + U(next) + ": Victorious " + HolderOf(&p, kVictorious) +
                           ", Victorious of Impending Victory " + HolderOf(&p, kImpendingVictorious) +
                           ", his health set to " + U(p.GetHealth()) + " of " + U(p.GetMaxHealth()) +
                           ", the Camel's " + U(camel.GetHealth()) + ", a plain hit forced");
            }

            /// What the heal logs of Victory Rush on him in step k's windows healed, with the overheal; -1 for no log.
            int64 HealOf(St const& st, uint32 k) const
            {
                Player* p = sPlayerRegistry.Find(st.player);
                if (!p)
                {
                    return -1;
                }
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 healed = 0;
                uint32 logs = 0;
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellHealLog log;
                    if (packet.opcode != SMSG_SPELLHEALLOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) ||
                        log.spell != kVictoryRush || log.target != p->GetObjectGuid().GetRawValue())
                    {
                        continue;
                    }
                    ++logs;
                    healed += int64(log.heal) + int64(log.overheal);
                }
                return logs ? healed : -1;
            }
        };

    }

    void RegisterWarriorVictoryRushScenarios(Runner& r)
    {
        r.Register(new WarriorVictoryRush());
        r.Register(new WarriorVictoryRushSpend());
    }
}
