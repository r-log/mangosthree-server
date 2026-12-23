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
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "spells/auras/SpellAuras.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"

#include <algorithm>
#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockHandOfGuldan.cpp
 * @brief The warlock's Hand of Gul'dan scenarios, orders 1344 and 1345: the meteor with Aura of Foreboding (the curse, the
 * root and the stun on the Camels within its four yards and not on the one beyond) and Cremation's refresh of Immolate.
 * Neither file nor scenario names a warlock header or a leaf: the scenarios read what the engine holds (the meteor, its
 * faction and owner, the auras a Camel holds, a holder's time left and ticks) and judge it against the client's own
 * numbers. The curse's crit is a roll, never a record line: WarlockHandOfGuldanTest.cpp pins it.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the two scenarios share: a level 85 human warlock with Demonic Embrace (talent 10994, so that Demonology is
         * his primary tree, which teaches Master Demonologist and Summon Felguard), Hand of Gul'dan (71521), Precision
         * (13843, put on him by call, so that no hit can miss: the meteor, whose owner he is, shares the hit he holds) and
         * a crit aura (23434) at -100 put on him by call, so that nothing crits. The talents the scenario names beyond
         * Hand of Gul'dan, a talent beyond the first tier the staging reaches, are put on him by call as the passive
         * auras of their rank spells. Each scenario's steps are waits whose acts are in ReadOwn.
         */
        class WarlockGuldanScenario : public StagedWarlockScenario
        {
        public:
            WarlockGuldanScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDemonicEmbraceTalent = 10994; ///< Talent.dbc id of Demonic Embrace (spell 18697 at rank index 0), the first talent of the Demonology tree
            static constexpr uint32 kHand = 71521;                 ///< Hand of Gul'dan: a 2 s cast, school damage and the trigger of 86041
            static constexpr uint32 kCurse = 86000;                ///< Curse of Gul'dan: the area aura of the enemies within 4 yards, 15 s
            static constexpr uint32 kForebodingRank2 = 89605;      ///< Aura of Foreboding rank 2: root and stun of 3 s
            static constexpr uint32 kRootRank2 = 93987;            ///< its root, an area of the enemies within 4 yards of the meteor
            static constexpr uint32 kStunRank2 = 93986;            ///< its stun, the same area
            static constexpr uint32 kMeteor = 46157;               ///< the creature 86041 summons
            static constexpr uint32 kPrecision = 13843;            ///< +6% spell hit, put on a unit by call so that no hit can miss
            static constexpr float kSearchYards = 1.5f;           ///< the meteor stands where the Hand's target stood: within 1 yard of it
            static constexpr float kBYards = 3.0f;                ///< B stands this many yards across the line from A, inside the curse's 4
            static constexpr float kCYards = 8.0f;                ///< C stands this many yards across the line from A, outside it

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDemonicEmbraceTalent, 0 } };
            }

            /// The rank spells of the talents put on him by call as passive auras; none unless the scenario names some.
            virtual std::vector<uint32> Passives() const { return std::vector<uint32>(); }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) + " at -100: " +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                for (uint32 const spell : Passives())
                {
                    PutAura(&p, spell);
                    m_rec.Note("his " + U(spell) + " put on him by call: " + (p.Auras().HasAura(spell) ? "held" : "not held"));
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

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->Auras().HasAura(spell) ? 1 : 0;
            }

            /// The live meteors within kSearchYards of `around`, found through the map's grid (a temporary summon is a grid
            /// creature, not a pet).
            static std::vector<Creature*> Meteors(Creature* around)
            {
                std::vector<Creature*> out;
                if (!around || !around->IsInWorld())
                {
                    return out;
                }
                std::list<Creature*> found;
                MaNGOS::AllCreaturesOfEntryInRangeCheck check(around, kMeteor, kSearchYards);
                MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
                Cell::VisitGridObjects(around, searcher, kSearchYards);
                for (Creature* meteor : found)
                {
                    if (meteor->IsAlive())
                    {
                        out.push_back(meteor);
                    }
                }
                return out;
            }

            /// The meteors within reach of `around` sent away, as a scenario that leaves one standing ends it.
            static void SendAway(Creature* around)
            {
                for (Creature* meteor : Meteors(around))
                {
                    meteor->ForcedDespawn();
                }
            }

            /// The prints of every spell the two scenarios reach: the staging set (Demonic Embrace, Master Demonologist, the
            /// Demonology passive and Summon Felguard), Hand of Gul'dan and the meteor's summon, the curse, Aura of
            /// Foreboding rank 2 with its root and stun, Precision and the crit aura.
            static std::vector<SpellPrint> GuldanPrints()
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
                    // 71521: 49 fields, fnv 810836a4
                    { 71521, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1064816345 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 32 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86041 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 86041: 26 fields, fnv 5bdf4037
                    { 86041, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46157 }, { "eff0.EffectMiscValue_1", 3002 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 53 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 86000: 26 fields, fnv 40ce7c3f
                    { 86000, { { "eff0.present", 1 }, { "eff0.Effect", 129 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 26 }, { "eff0.EffectRadiusIndex_1", 26 }, { "eff0.ImplicitTarget_0", 1 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 89605: 26 fields, fnv 2a3e2a8a
                    { 89605, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 93987: 26 fields, fnv 6f7415db
                    { 93987, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.EffectRadiusIndex_1", 26 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 93986: 26 fields, fnv 062fef9d
                    { 93986, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.EffectRadiusIndex_1", 26 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };

        /**
         * S1344 `warlock-hand-of-guldan`: Hand of Gul'dan (71521) at Camel A with Aura of Foreboding rank 2 (89605, put on
         * him by call as a passive aura). Three Camels: A ten yards ahead of him, B three yards across the line from A
         * (inside the meteor's four yards) and C eight yards from A (outside them); Precision on him, which the meteor
         * shares as its owner's hit, so that the stun cannot miss. Steps, each a wait whose act is named; the Hand's cast
         * is 2 s (the client's data: its scaling holds 2000 for the cast time at every level), so its hit is 2 s after
         * the act of step 1, and the meteor lands then:
         *  1. at 0.3 s: the Hand cast at A; the step lasts 2.4 s;
         *  2. 0.4 s after the hit: the meteor, its faction and its owner, the curse and the root on A, B and C; the step
         *     lasts 6.0 s;
         *  3. 6.4 s after the hit, which is 0.4 s after the stun's cast (the curse's 6 s, the meteor's updates and the
         *     cast's 3 s): the stun on A, B and C; the step lasts 9.1 s;
         *  4. 15.5 s after the hit, 0.5 s after the meteor's 15 s: the curse on A, B and C and the meteors around A, which a
         *     meteor left standing is sent away at; the step lasts 0.6 s.
         *
         * `hand`: `hand=meteor=<live meteors within 1.5 yards of A>/<1 when its faction is his>/<1 when it is owned by him>,
         * curse=<A>/<B>/<C>,root=<A>/<B>/<C>,stun=<A>/<B>/<C>,end=<curses held at the end>/<meteors left>`. OK at
         * `meteor=1/1/1,curse=1/1/0,root=1/1/0,stun=1/1/0,end=0/0` (the text of the curse, "any enemy within 4 yards is
         * cursed for 15 sec", and of Aura of Foreboding: rooted for 3 s and stunned for the same duration if still within
         * the curse 6 s afterward; the meteor lasts its 15 s). The master has the meteor, of faction 35 and with no owner,
         * and nothing else: `meteor=1/0/0,curse=0/0/0,root=0/0/0,stun=0/0/0,end=0/0` (BUG).
         */
        class WarlockHandOfGuldan : public WarlockGuldanScenario
        {
        public:
            WarlockHandOfGuldan() : WarlockGuldanScenario("warlock-hand-of-guldan", 1344, "hand-of-guldan") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHand }; }
            std::vector<uint32> Passives() const override { return { kForebodingRank2 }; }

            /// B and C: each across the line from A, B three yards from it and C eight.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, kBYards), std::make_pair(0.0f, kCYards) };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kHandMs), Wait(kLandedMs), Wait(kStunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return GuldanPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const b = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                Creature* const c = st.targets.size() > 2 ? Get(st.targets[2]) : NULL;
                reads["ran"] = 1;
                if (k == kHandStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kHand, camel, uint8(k + 1)));
                    reads["forebodingHeld"] = Holds(p, kForebodingRank2);
                    m_rec.Note("he casts Hand of Gul'dan at the Camel A: cast " + U(uint32(reads["cast"])) + "; Aura of Foreboding rank 2 " +
                               (reads["forebodingHeld"] ? "held" : "not held"));
                    return;
                }
                reads["curseA"] = Holds(camel, kCurse);
                reads["curseB"] = Holds(b, kCurse);
                reads["curseC"] = Holds(c, kCurse);
                if (k == kLandedStep)
                {
                    std::vector<Creature*> const meteors = Meteors(camel);
                    reads["meteors"] = int64(meteors.size());
                    reads["faction"] = !meteors.empty() && meteors[0]->getFaction() == p->getFaction() ? 1 : 0;
                    reads["owner"] = !meteors.empty() && meteors[0]->GetOwnerGuid() == p->GetObjectGuid() ? 1 : 0;
                    reads["rootA"] = Holds(camel, kRootRank2);
                    reads["rootB"] = Holds(b, kRootRank2);
                    reads["rootC"] = Holds(c, kRootRank2);
                    m_rec.Note("0.4 s after the hit: " + U(uint32(reads["meteors"])) + " meteors within 1.5 yards of A, its faction his: " + U(uint32(reads["faction"])) +
                               ", owned by him: " + U(uint32(reads["owner"])) + "; the curse on A/B/C " + U(uint32(reads["curseA"])) + "/" + U(uint32(reads["curseB"])) + "/" +
                               U(uint32(reads["curseC"])) + "; the root " + U(uint32(reads["rootA"])) + "/" + U(uint32(reads["rootB"])) + "/" + U(uint32(reads["rootC"])));
                }
                else if (k == kStunStep)
                {
                    reads["stunA"] = Holds(camel, kStunRank2);
                    reads["stunB"] = Holds(b, kStunRank2);
                    reads["stunC"] = Holds(c, kStunRank2);
                    m_rec.Note("6.4 s after the hit: the stun on A/B/C " + U(uint32(reads["stunA"])) + "/" + U(uint32(reads["stunB"])) + "/" + U(uint32(reads["stunC"])) +
                               "; the curse " + U(uint32(reads["curseA"])) + "/" + U(uint32(reads["curseB"])) + "/" + U(uint32(reads["curseC"])));
                }
                else if (k == kEndStep)
                {
                    reads["meteors"] = int64(Meteors(camel).size());
                    reads["curses"] = reads["curseA"] + reads["curseB"] + reads["curseC"];
                    m_rec.Note("15.5 s after the hit: " + U(uint32(reads["meteors"])) + " meteors left, " + U(uint32(reads["curses"])) + " curses held");
                    SendAway(camel);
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
                ran = ran && Kept(st, kHandStep, "cast") == int64(kHand) && Kept(st, kHandStep, "forebodingHeld") == 1;

                int64 const meteors = Kept(st, kLandedStep, "meteors");
                bool const landed = meteors == 1 && Kept(st, kLandedStep, "faction") == 1 && Kept(st, kLandedStep, "owner") == 1;
                bool const curse = Kept(st, kLandedStep, "curseA") == 1 && Kept(st, kLandedStep, "curseB") == 1 && Kept(st, kLandedStep, "curseC") == 0;
                bool const root = Kept(st, kLandedStep, "rootA") == 1 && Kept(st, kLandedStep, "rootB") == 1 && Kept(st, kLandedStep, "rootC") == 0;
                bool const stun = Kept(st, kStunStep, "stunA") == 1 && Kept(st, kStunStep, "stunB") == 1 && Kept(st, kStunStep, "stunC") == 0;
                bool const over = Kept(st, kEndStep, "curses") == 0 && Kept(st, kEndStep, "meteors") == 0;

                std::string const value = "hand=meteor=" + std::to_string(meteors) + "/" + std::to_string(Kept(st, kLandedStep, "faction")) + "/" +
                                          std::to_string(Kept(st, kLandedStep, "owner")) + ",curse=" + std::to_string(Kept(st, kLandedStep, "curseA")) + "/" +
                                          std::to_string(Kept(st, kLandedStep, "curseB")) + "/" + std::to_string(Kept(st, kLandedStep, "curseC")) +
                                          ",root=" + std::to_string(Kept(st, kLandedStep, "rootA")) + "/" + std::to_string(Kept(st, kLandedStep, "rootB")) + "/" +
                                          std::to_string(Kept(st, kLandedStep, "rootC")) + ",stun=" + std::to_string(Kept(st, kStunStep, "stunA")) + "/" +
                                          std::to_string(Kept(st, kStunStep, "stunB")) + "/" + std::to_string(Kept(st, kStunStep, "stunC")) + ",end=" +
                                          std::to_string(Kept(st, kEndStep, "curses")) + "/" + std::to_string(Kept(st, kEndStep, "meteors"));
                bool const ok = ran && landed && curse && root && stun && over;
                std::string const detail =
                    "Hand of Gul'dan (" + U(kHand) + ") lands a meteor that is his: of his faction and owned by him, so that its curse (" + U(kCurse) +
                    ") takes the two Camels within 4 yards of it and not the one eight yards away, with Aura of Foreboding rank 2 (" + U(kForebodingRank2) +
                    ") the root (" + U(kRootRank2) + ") takes the same two for 3 s, and 6 s on the stun (" + U(kStunRank2) + ") takes those still within the 4 yards; "
                    "the curse and the meteor are gone 15.5 s after the hit; the master's meteor is of faction 35 with no owner and does nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHandMs = 2400;            ///< the Hand's 2 s cast and 0.4 s: step 2's act is 0.4 s after the hit
            static constexpr uint32 kLandedMs = 6000;          ///< to 6.4 s after the hit: 0.4 s after the stun's cast at 6 s
            static constexpr uint32 kStunMs = 9100;            ///< to 15.5 s after the hit
            static constexpr uint32 kEndMs = 600;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kHandStep = 0;
            static constexpr uint32 kLandedStep = 1;
            static constexpr uint32 kStunStep = 2;
            static constexpr uint32 kEndStep = 3;
        };

        /**
         * S1345 `warlock-cremation`: Cremation rank 2 (85104: a 100% chance, its proc row the world's of 22.16.027) with
         * Inferno (85105: Immolate's +6 s), both put on him by call as passive auras; an Immolate (348) at Camel A, the Hand
         * of Gul'dan at A five seconds on. Precision on him. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate cast at A (2 s: the client's data holds 2000 for its cast time at every level); the step
         *     lasts 2.6 s;
         *  2. 0.6 s after the Immolate landed: its whole duration read; the step lasts 5.0 s;
         *  3. 5.6 s after the Immolate landed: its time left and ticks read, the Hand cast at A; the step lasts 2.4 s;
         *  4. 0.4 s after the Hand's hit: the Immolate's time left, whole duration and ticks read; the meteor the hand made
         *     sent away; the step lasts 0.6 s.
         *
         * `cremation`: `cremation=whole=<the Immolate's whole duration before the Hand, to 100 ms>/<after>,left=<its time
         * left before>/<after>,ticks=<the ticks it had made before>/<after>,reset=<1 when the time left after is at least
         * 20 s>`. OK when the whole duration before is 21,000 (the text of Cremation, "your Hand of Gul'dan has a 50/100%
         * chance to refresh the duration of your Immolate", and the 2011-02-08 hotfix: to the 21 s that Inferno gives),
         * the time left before is at most 16,000, the time left after is at least 20,000 and the ticks made are kept (not
         * fewer than before, and at least one), as the refresh keeps the tick that is due. The master (at the wave's
         * world, whose proc row casts 89603, which does nothing there) leaves the time left under 16,000 (BUG).
         */
        class WarlockCremation : public WarlockGuldanScenario
        {
        public:
            WarlockCremation() : WarlockGuldanScenario("warlock-cremation", 1345, "cremation") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHand, kImmolate }; }
            std::vector<uint32> Passives() const override { return { kInferno, kCremationRank2 }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kWaitMs), Wait(kHandMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = GuldanPrints();
                std::vector<SpellPrint> const more = {
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 85105: 49 fields, fnv 48794313
                    { 85105, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 330 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 6000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 85104: 49 fields, fnv 6c8811cf
                    { 85104, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 89603 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89603: 26 fields, fnv c8898861
                    { 89603, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            /// An Immolate holder as a read keeps it: whether it is held, its whole duration and time left, and the ticks
            /// its periodic damage aura has made.
            struct ImmolateRead
            {
                bool held = false;
                int64 whole = 0;
                int64 left = 0;
                int64 ticks = 0;
            };

            /// `camel`'s Immolate (the warlock's, the only one on it).
            static ImmolateRead ReadImmolate(Unit* camel)
            {
                ImmolateRead read;
                SpellAuraHolder* holder = camel ? camel->Auras().GetSpellAuraHolder(kImmolate) : NULL;
                if (!holder)
                {
                    return read;
                }
                read.held = true;
                read.whole = holder->GetAuraMaxDuration();
                read.left = holder->GetAuraDuration();
                if (Aura* periodic = holder->GetAuraByEffectIndex(EFFECT_INDEX_2))
                {
                    read.ticks = int64(periodic->GetAuraTicks());
                }
                return read;
            }

            /// The read of the Immolate on `camel` kept in step k's reads under `prefix`, and noted.
            void KeepImmolate(St& st, uint32 k, std::string const& prefix, Unit* camel)
            {
                ImmolateRead const read = ReadImmolate(camel);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads[prefix + ".held"] = read.held ? 1 : 0;
                reads[prefix + ".whole"] = read.whole;
                reads[prefix + ".left"] = read.left;
                reads[prefix + ".ticks"] = read.ticks;
                m_rec.Note(prefix + ": the Camel's Immolate " + (read.held ? "held, whole " + std::to_string(Round(read.whole)) + " ms, left " +
                           std::to_string(Round(read.left)) + " ms, " + std::to_string(read.ticks) + " ticks made" : std::string("not held")));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kImmolateStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, camel, uint8(k + 1)));
                    reads["passives"] = Holds(p, kInferno) + Holds(p, kCremationRank2);
                    m_rec.Note("he casts Immolate at the Camel A: cast " + U(uint32(reads["cast"])) + "; Inferno and Cremation rank 2 held: " +
                               std::to_string(reads["passives"]) + " of 2");
                }
                else if (k == kWaitStep)
                {
                    KeepImmolate(st, k, "landed", camel);
                }
                else if (k == kHandStep)
                {
                    KeepImmolate(st, k, "before", camel);
                    reads["cast"] = int64(CastAsHandler(p, kHand, camel, uint8(k + 1)));
                    m_rec.Note("he casts Hand of Gul'dan at the Camel A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kEndStep)
                {
                    KeepImmolate(st, k, "after", camel);
                    reads["meteors"] = int64(Meteors(camel).size());
                    SendAway(camel);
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
                ran = ran && Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kImmolateStep, "passives") == 2 &&
                      Kept(st, kHandStep, "cast") == int64(kHand);

                int64 const wholeBefore = Kept(st, kHandStep, "before.whole");
                int64 const leftBefore = Kept(st, kHandStep, "before.left");
                int64 const ticksBefore = Kept(st, kHandStep, "before.ticks");
                int64 const wholeAfter = Kept(st, kEndStep, "after.whole");
                int64 const leftAfter = Kept(st, kEndStep, "after.left");
                int64 const ticksAfter = Kept(st, kEndStep, "after.ticks");
                bool const held = Kept(st, kHandStep, "before.held") == 1 && Kept(st, kEndStep, "after.held") == 1;
                bool const reset = leftAfter >= kResetMs;
                bool const ok = ran && held && Kept(st, kWaitStep, "landed.whole") == kWholeMs && wholeBefore == kWholeMs && leftBefore <= kBeforeMaxMs && reset &&
                                ticksBefore >= 1 && ticksAfter >= ticksBefore;

                std::string const value = "cremation=whole=" + std::to_string(Round(wholeBefore)) + "/" + std::to_string(Round(wholeAfter)) + ",left=" +
                                          std::to_string(Round(leftBefore)) + "/" + std::to_string(Round(leftAfter)) + ",ticks=" + std::to_string(ticksBefore) + "/" +
                                          std::to_string(ticksAfter) + ",reset=" + (reset ? "1" : "0");
                std::string const detail =
                    "a Hand of Gul'dan (" + U(kHand) + ") at a Camel that holds his Immolate (" + U(kImmolate) + ") with Cremation rank 2 (" + U(kCremationRank2) +
                    "), a chance of 100, makes the Immolate last its whole duration again, the 21 s his Inferno (" + U(kInferno) + ") gives, plus the time to the tick that "
                    "was due, so that at least 20 s are left 0.4 s after the hit, with the ticks it had made kept; the master's proc casts the script spell (" +
                    U(kCremationScript) + ") and nothing refreshes it, so that under 16 s are left";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kInferno = 85105;           ///< +6000 ms to the duration of Immolate (effect 1: ADD_FLAT_MODIFIER at 6000, SPELLMOD_DURATION)
            static constexpr uint32 kCremationRank2 = 85104;    ///< a proc chance of 100 and the trigger of 89603
            static constexpr uint32 kCremationScript = 89603;   ///< the script effect the proc casts at the Hand's target
            static constexpr int64 kWholeMs = 21000;            ///< Immolate's 15,000 ms and Inferno's 6,000
            static constexpr int64 kBeforeMaxMs = 16000;        ///< what is left of it 5 s on, at most
            static constexpr int64 kResetMs = 20000;            ///< what is left of it 0.4 s after the refresh, at least
            static constexpr uint32 kImmolateMs = 2600;         ///< Immolate's 2 s cast and 0.6 s
            static constexpr uint32 kWaitMs = 5000;             ///< the 5 s before the Hand
            static constexpr uint32 kHandMs = 2400;             ///< the Hand's 2 s cast and 0.4 s: the next act is 0.4 s after the hit
            static constexpr uint32 kEndMs = 600;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kImmolateStep = 0;
            static constexpr uint32 kWaitStep = 1;
            static constexpr uint32 kHandStep = 2;
            static constexpr uint32 kEndStep = 3;

            /// `value` to the nearest 100 ms, the way the record prints a time.
            static int64 Round(int64 value)
            {
                return value >= 0 ? (value + 50) / 100 * 100 : -((-value + 50) / 100 * 100);
            }
        };
    }

    void RegisterWarlockHandOfGuldanScenarios(Runner& r)
    {
        r.Register(new WarlockHandOfGuldan());
        r.Register(new WarlockCremation());
    }
}
