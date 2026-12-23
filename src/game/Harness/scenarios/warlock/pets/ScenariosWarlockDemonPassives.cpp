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
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockDemonPassives.cpp
 * @brief The five demons' passives at the summon, order 1498: the family passives, the six scaling passives and the mastery passive's amount.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1498 `warlock-demon-passives`: the passives each of the five demons holds at the summon (issue #932, To prove 1, "the
         * five demons' passives at the summon"). A demon learns the spells of its family that the client's SkillLineAbility rows
         * mark with the four passive attributes (`Spells::LearnedAsFamilyPassive`, `SummonPetTables.cpp:135-138`, `Pet::
         * LearnPetPassives`, `Pet.cpp:1034`) and, as a warlock's demon, the six scaling passives (34947, 34956, 34957, 34958,
         * 61013, 89953). Its Tamed Pet Passive, the mastery passive of its family (18728 Imp, 18727 Voidwalker, 18729 Succubus,
         * 18730 Felhunter, 30147 Felguard: MOD_DAMAGE_PERCENT_DONE at 0 base points on the class mask of the warlock's Mastery),
         * takes Master Demonologist's modifier: a level 85 human warlock (3000 spell power, no talent) is given the Mastery passive
         * (86478, 8 points, learned by call as 1437 learns it) and Master Demonologist (77219: ADD_FLAT_MODIFIER on the demons'
         * mastery passives, 2.3 a point, put on him by call as its own caster, lesson 22) before the first summon, so that the
         * amount of a mastery passive is 8 points x 2.3 = 18.4 cut to 18 (1340 proves the number, 41 at 18 points).
         * Each demon is summoned as 1319 summons them, by its summon spell cast by him triggered (`SummonDemon`), the demon he has
         * ended first (`EndSummonedDemon`). Steps of 3.4 s, each a wait whose act is named: the read of the demon the step before
         * summoned (3 s after its summon), then the end of it and the summon of the next:
         *  1. 0.3 s Imp;  2. 3.7 s the Imp read, Voidwalker;  3. 7.1 s Voidwalker read, Succubus;  4. 10.5 s Succubus read,
         *  Felhunter;  5. 13.9 s Felhunter read, Felguard;  6. 17.3 s the Felguard read and ended; the step marks the end.
         * A spell counts as held when the demon knows it (`Pet::HasSpell`) and holds its aura (`GetSpellAuraHolder`).
         *
         * `passives`: `passives=imp=<held>/<listed>:<mastery amount>,voidwalker=...,succubus=...,felhunter=...,felguard=...`. OK at
         * `imp=13/13:18,voidwalker=12/12:18,succubus=12/12:18,felhunter=13/13:18,felguard=12/12:18`: the listed spells are the
         * family passives (Imp 18728, 18737, 18740, 35695, 35697, 54278, 91702; Voidwalker 18727, 18735, 18742, 35695, 35697, 91702;
         * Succubus 18729, 18736, 18741, 35695, 35697, 91702; Felhunter 18730, 18738, 18739, 19007, 35695, 35697, 91702; Felguard
         * 30147, 30148, 30149, 35695, 35697, 91702, from `spell_info.py` and the client's SkillLineAbility) and the six scaling
         * passives, the amount that of effect 0 of the family's mastery passive. A demon missing a passive reads less than its list
         * (the note of its step names the missing spells). Units: counts of spells, points of mastery. The master reads the same
         * client data: the line is the same on both trees.
         */
        class WarlockDemonPassives : public WarlockSpecProofScenario
        {
        public:
            WarlockDemonPassives() : WarlockSpecProofScenario("warlock-demon-passives", 1498, "demonpassives") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagePrints({
// 688: 26 fields, fnv 58613417
{ 688, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 416 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 697: 26 fields, fnv 4ab8d6e6
{ 697, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1860 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 712: 26 fields, fnv 51633feb
{ 712, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1863 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 691: 26 fields, fnv 5379f7cf
{ 691, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 417 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 30146: 26 fields, fnv 3fecf82e
{ 30146, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17252 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86478: 26 fields, fnv d7de8265
{ 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77219: 72 fields, fnv 92134683
{ 77219, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1075000115 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBonusCoefficient", 1075000115 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags2", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 230 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
                for (Demon demon : { DEMON_IMP, DEMON_VOIDWALKER, DEMON_SUCCUBUS, DEMON_FELHUNTER, DEMON_FELGUARD })
                {
                    AppendDemonPrints(prints, demon);
                }
                return prints;
            }

            /// The spells demon `which` should hold: its family passives, then the six scaling passives.
            static std::vector<uint32> ListOf(Demon which)
            {
                std::vector<uint32> list;
                switch (which)
                {
                    case DEMON_IMP:         list = { 18728, 18737, 18740, 35695, 35697, 54278, 91702 }; break;
                    case DEMON_VOIDWALKER:  list = { 18727, 18735, 18742, 35695, 35697, 91702 }; break;
                    case DEMON_SUCCUBUS:    list = { 18729, 18736, 18741, 35695, 35697, 91702 }; break;
                    case DEMON_FELHUNTER:   list = { 18730, 18738, 18739, 19007, 35695, 35697, 91702 }; break;
                    case DEMON_FELGUARD:    list = { 30147, 30148, 30149, 35695, 35697, 91702 }; break;
                }
                list.insert(list.end(), std::begin(kScalingPassives), std::end(kScalingPassives));
                return list;
            }

            /// The mastery passive of demon `which`.
            static uint32 MasteryOf(Demon which)
            {
                static uint32 const passives[5] = { 18728, 18727, 18729, 18730, 30147 };
                return passives[which];
            }

            static Demon DemonOf(uint32 index) { return Demon(index); }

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
                if (k == kEnd)
                {
                    return;
                }
                if (k == 0)
                {
                    p->learnSpell(kMasteryPassive, false);
                    PutAura(p, kMasterDemonologist, p);
                    m_rec.Note("he learns his Mastery passive (" + U(kMasteryPassive) + "): " + (p->HasSpell(kMasteryPassive) ? "known" : "unknown") +
                               "; Master Demonologist (" + U(kMasterDemonologist) + ") put on him by call: " + HolderOf(p, kMasterDemonologist));
                }
                if (k > 0)
                {
                    Demon const which = DemonOf(k - 1);
                    Pet* demon = p->GetPet();
                    std::vector<uint32> const list = ListOf(which);
                    int64 held = 0;
                    std::string missing;
                    for (uint32 spell : list)
                    {
                        bool const has = demon && demon->HasSpell(spell) && demon->Auras().GetSpellAuraHolder(spell);
                        held += has ? 1 : 0;
                        missing += has ? std::string() : (missing.empty() ? "" : ",") + U(spell);
                    }
                    SpellAuraHolder* holder = demon ? demon->Auras().GetSpellAuraHolder(MasteryOf(which)) : NULL;
                    Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    reads["held"] = held;
                    reads["listed"] = int64(list.size());
                    reads["mastery"] = aura ? int64(aura->GetModifier()->m_amount) : -9999;
                    m_rec.Note(std::string("the demon of step ") + U(k) + (demon ? " stands" : " is not there") + ": " + std::to_string(held) + " of " +
                               std::to_string(list.size()) + " passives held (missing [" + missing + "]), its mastery passive " + U(MasteryOf(which)) + " amount " +
                               std::to_string(reads["mastery"]));
                }
                if (k < kSummons)
                {
                    EndSummonedDemon(p);
                    Pet* made = SummonDemon(*p, DemonOf(k));
                    reads["made"] = made ? int64(made->GetEntry()) : 0;
                    m_rec.Note(std::string("his summon of demon ") + U(k + 1) + ": " + (made ? "a demon of entry " + U(made->GetEntry()) : std::string("no demon")));
                }
                else
                {
                    EndSummonedDemon(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                static char const* const names[5] = { "imp", "voidwalker", "succubus", "felhunter", "felguard" };
                std::string value = "passives=";
                bool ok = true;
                for (uint32 i = 0; i < kSummons; ++i)
                {
                    int64 const held = Kept(st, i + 1, "held"), listed = Kept(st, i + 1, "listed"), mastery = Kept(st, i + 1, "mastery");
                    ok = ok && Kept(st, i, "made") == int64(DemonEntry(DemonOf(i))) && listed > 0 && held == listed && mastery == 18;
                    value += std::string(i ? "," : "") + names[i] + "=" + std::to_string(held) + "/" + std::to_string(listed) + ":" + std::to_string(mastery);
                }
                std::string const detail =
                    "each of the five demons holds its family passives and the six scaling passives at the summon, and its mastery passive carries 18 (8 points x 2.3 from "
                    "Master Demonologist, " + U(kMasterDemonologist) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMasteryPassive = 86478;    ///< the warlock's Mastery: 8 points
            static constexpr uint32 kMasterDemonologist = 77219;///< 2.3 a point on the demons' mastery passives
            static constexpr uint32 kRunMs = 3400;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummons = 5;
            static constexpr uint32 kEnd = 6;
            static constexpr size_t kSteps = 7;
        };
    }

    void RegisterWarlockDemonPassivesScenarios(Runner& r)
    {
        r.Register(new WarlockDemonPassives());
    }
}
