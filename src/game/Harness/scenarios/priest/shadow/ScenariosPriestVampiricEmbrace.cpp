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

#include "Harness/StagedCasterScenario.h"
#include "social/groups/Group.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"

#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestVampiricEmbrace.cpp
 * @brief The Shadow priest's Vampiric Embrace scenario, order 1238: what a hit, a tick and an area spell heal him and
 * his group for, and what Vampiric Touch's Replenishment gives.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1238 `priest-vampiric-embrace`: what Vampiric Embrace heals and what Vampiric Touch gives back. Staged as
         * PriestVampiricScenario stages him, with Vampiric Embrace (15286) and Vampiric Touch (34914) as the talents
         * the scenario reads; Mind Blast, Shadow Word: Pain and Mind Sear learned. A second harness player, a human
         * priest taken to level 85 with that level's stats, is spawned kFriendSide yards to his side and put in his
         * group (an in-memory Group linked by Player::SetGroup, as 1227 links one); a second Camel stands
         * kSecondCamelAcross yards beside the first, within Mind Sear's 10 yards. The priest's health and the friend's
         * are set to half by call, so that no heal is cut by their maximum. Steps, each cast a Cast step of the engine's
         * cast handler, each wait acting right after it starts, every step reading the logs that lie between its start
         * and the next step's (its windows):
         *  1. a wait: the two healths set, the data read;
         *  2. Vampiric Embrace cast at himself, triggered: he holds it;
         *  3. a Mind Blast at the Camel: its hit at about 1.5 s, which is the step's one event;
         *  4. Mind Sear at the Camel and the second Camel, a 5 s channel, its ticks at about 1 s each (the step lasts
         *     6.5 s, which holds them all);
         *  5. Shadow Word: Pain at the Camel, the step lasting 4.3 s: its one tick at 3 s is the step's one event;
         *  6. Vampiric Touch at the Camel, which takes his Shadow Word: Pain off the Camel by call at the step's act,
         *     so that no tick of it is left in a later step; the step lasts 2 s, and its first tick comes at about
         *     4.4 s, in the step after the next;
         *  7. a Mind Blast at the Camel, its cooldown taken off him, his mana and the friend's set to 40% of their
         *     maximum by call at the step's act: its hit at about 1.5 s is the step's one event, and, as a Mind Blast of
         *     his on a Camel holding his Vampiric Touch, it casts Replenishment (57669) on the units of his group,
         *     whose first tick comes 1 s later, in the next step;
         *  8. a wait of 4.3 s, in whose windows the ticks of Replenishment fall;
         *  9. a wait: the holders of Replenishment read, every judgement made, the group left.
         * The cooldown store runs on time(NULL), which the stepped clock does not advance: the second Mind Blast's
         * cooldown is taken off him by call. The hit and the tick are damage he deals; the heal each gives is read from
         * the SMSG_SPELLHEALLOG logs of 15290 that name him and the friend in the step's windows; the amount wanted of a
         * log is what the engine makes of the heal's base points (UnitCombat::SpellHealingBonusDone, then
         * SpellHealingBonusTaken, for each effect of 15290 on its target), with the base points the text says: V, the
         * aura's effect 0 value (6), of the damage D: the party's V x D / 200 on effect 0, which heals the friend and
         * him, and V x D / 100 less that on effect 1, which heals him alone, so that he is healed 6% of D and the friend
         * 3%. Shadow Power (87327) raises the damage he deals (the damage logs hold it) and is no aura of
         * SPELL_AURA_MOD_HEALING_DONE_PERCENT, which the heal's done bonus reads.
         *
         * `vampiricEmbrace`: `blast=<his heal in thousandths of the hit>/<the friend's>,tick=,second=,sear=<heal logs
         * in the Mind Sear step>/<damage logs of Mind Sear's tick>,regen=<Replenishment's tick on him in ten
         * thousandths of his maximum mana>/<the friend's>@<its duration in ms>,ticks=<its ticks logged on him>/<on the
         * friend>`. OK when he holds Vampiric Embrace, each of the three hits landed with no crit, each heal is within
         * 1 of the amount wanted, for him and for the friend, the Mind Sear step healed neither of them and logged at
         * least one hit of its tick, each of them holds Replenishment for 15000 ms with a tick of 0.1% of his maximum
         * mana (within 1 mana), each logged at least two ticks and every tick the holder's amount. On a tree where
         * the friend is healed 1.2% (the legacy split, which gave the group 15286's effect 0 x D / 500) and where
         * Replenishment gives 0.2%, the friend's heals are 12 thousandths and the ticks 20 ten thousandths, which is BUG.
         * Mind Sear's tick (49821) is cast by its channel's aura and starts no procs on either tree, so `sear` reads
         * 0/<hits> on both: it guards against an area spell's heal should the tick ever start procs; the area refusal
         * itself is unit-tested.
         */
        class PriestVampiricEmbrace : public PriestVampiricScenario
        {
        public:
            PriestVampiricEmbrace() : PriestVampiricScenario("priest-vampiric-embrace", 1238, "vampiricEmbrace") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<std::pair<uint32, uint32> > talents = Filler();
                talents.push_back({ kVampiricEmbraceTalent, 0 });
                talents.push_back({ kVampiricTouchTalent, 0 });
                return talents;
            }
            std::vector<uint32> Spells() const override { return { kMindBlast, kShadowWordPain, kMindSear }; }
            bool Heals() const override { return true; }

            /// A second Camel beside the first, within Mind Sear's radius of it.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kSecondCamelAcross } };
            }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                m_group.reset(new Group());
                p.SetGroup(m_group.get(), 0);
                const float y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetGroup(m_group.get(), 0);
                }
            }

            std::vector<Step> Steps() const override
            {
                Step blast = Cast(kMindBlast, false);
                blast.everyMs = kBlastEveryMs;
                Step second = Cast(kMindBlast, false);
                second.clearCooldown = true;
                second.everyMs = kBlastEveryMs;
                return { Wait(kSetupMs), SelfAura(kVampiricEmbrace, kEmbraceEveryMs), blast,
                         AuraCast(kMindSear, kSearEveryMs), AuraCast(kShadowWordPain, kPainEveryMs),
                         AuraCast(kVampiricTouch, kTouchEveryMs), second, Wait(kRegenMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 8092: 26 fields, fnv cbaf368b
                    { 8092, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1066225631 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 589: 26 fields, fnv cb49aeac
                    { 589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1042603311 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 34914: 72 fields, fnv 824c50e2
                    { 34914, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectBonusCoefficient", 1051998552 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 15286: 26 fields, fnv bb4bfa07
                    { 15286, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 15290: 49 fields, fnv f206d251
                    { 15290, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 20 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 48045: 26 fields, fnv 751f58a2
                    { 48045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 49821 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 49821: 26 fields, fnv db4a5343
                    { 49821, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 182 }, { "eff0.EffectBonusCoefficient", 1048985364 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 57669: 26 fields, fnv b2f8c526
                    { 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 95799: 49 fields, fnv c0ad4575
                    { 95799, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2257297405411328 }, { "eff0.EffectSpellClassMask.Flags2", 72 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 2256197893783552 }, { "eff1.EffectSpellClassMask.Flags2", 72 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Seen& seen = st.seen[k];
                Player* friendPlayer = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!atRead)
                {
                    if (k == kSetup)
                    {
                        p->SetHealth(p->GetMaxHealth() / 2);
                        if (friendPlayer)
                        {
                            friendPlayer->SetHealth(friendPlayer->GetMaxHealth() / 2);
                        }
                        seen.reads["data"] = DataValue(kVampiricEmbrace, EFFECT_INDEX_0);
                        m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " and " +
                                   std::string(friendPlayer ? "the friend's " + U(friendPlayer->GetHealth()) + " of " + U(friendPlayer->GetMaxHealth())
                                                            : std::string("no friend")) +
                                   " set to half; Vampiric Embrace's effect 0 value " + Shown(seen.reads["data"]) + "; the group holds " +
                                   U(m_group && p->GetGroup() == m_group.get() ? 1 : 0) + " (him) and " +
                                   U(friendPlayer && friendPlayer->GetGroup() == m_group.get() ? 1 : 0) + " (the friend)");
                    }
                    else if (k == kTouch)
                    {
                        const bool had = target->Auras().GetSpellAuraHolder(kShadowWordPain, p->GetObjectGuid()) != NULL;
                        target->Auras().RemoveAurasDueToSpell(kShadowWordPain);
                        m_rec.Note(std::string("his Shadow Word: Pain ") + (had ? "taken off the Camel by call" : "was not on the Camel"));
                    }
                    else if (k == kSecond)
                    {
                        p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) * kLowManaPercent / 100);
                        if (friendPlayer)
                        {
                            friendPlayer->SetPower(POWER_MANA, friendPlayer->GetMaxPower(POWER_MANA) * kLowManaPercent / 100);
                        }
                        m_rec.Note("his mana " + U(p->GetPower(POWER_MANA)) + " of " + U(p->GetMaxPower(POWER_MANA)) + " and the friend's " +
                                   U(friendPlayer ? friendPlayer->GetPower(POWER_MANA) : 0) + " of " +
                                   U(friendPlayer ? friendPlayer->GetMaxPower(POWER_MANA) : 0) + " set to " + U(kLowManaPercent) +
                                   "% by call");
                    }
                    return;
                }
                if (k == kEmbrace)
                {
                    seen.reads["held"] = p->Auras().HasAura(kVampiricEmbrace) ? 1 : 0;
                    m_rec.Note("his " + U(kVampiricEmbrace) + ": " + HolderOf(p, kVampiricEmbrace));
                }
                else if (k == kEnd)
                {
                    Judge(st, p, friendPlayer, seen);
                    LeaveTheGroup(p, friendPlayer);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                char const* events[] = { "blast", "tick", "second" };
                std::string value;
                bool ok = Kept(st, kEmbrace, "held") == 1 && Kept(st, kEnd, "friend") == 1;
                std::string detail;
                for (char const* event : events)
                {
                    const std::string name(event);
                    const int64 damage = Kept(st, kEnd, (name + ".d").c_str());
                    const int64 priestHeal = Kept(st, kEnd, (name + ".pa").c_str());
                    const int64 priestWanted = Kept(st, kEnd, (name + ".pe").c_str());
                    const int64 friendHeal = Kept(st, kEnd, (name + ".fa").c_str());
                    const int64 friendWanted = Kept(st, kEnd, (name + ".fe").c_str());
                    const bool close = damage > 0 && Near(priestHeal, priestWanted) && Near(friendHeal, friendWanted) &&
                                       Kept(st, kEnd, (name + ".pn").c_str()) >= 1 && Kept(st, kEnd, (name + ".fn").c_str()) >= 1;
                    ok = ok && close;
                    value += (value.empty() ? "" : ",") + name + "=" + Shown(Ratio(priestHeal, damage, 1000)) + "/" +
                             Shown(Ratio(friendHeal, damage, 1000));
                    detail += (detail.empty() ? "" : "; ") + name + " of " + Shown(damage) + ": him " + Shown(priestHeal) + " (wanted " +
                              Shown(priestWanted) + "), the friend " + Shown(friendHeal) + " (wanted " + Shown(friendWanted) + ")";
                }
                const int64 searHeals = Kept(st, kEnd, "sear.heals");
                const int64 searHits = Kept(st, kEnd, "sear.hits");
                const int64 maxMana = Kept(st, kEnd, "regen.plimit");
                const int64 friendMax = Kept(st, kEnd, "regen.flimit");
                const int64 amount = Kept(st, kEnd, "regen.pamount");
                const int64 friendAmount = Kept(st, kEnd, "regen.famount");
                const int64 duration = Kept(st, kEnd, "regen.pduration");
                const int64 friendDuration = Kept(st, kEnd, "regen.fduration");
                const int64 ticks = Kept(st, kEnd, "regen.pticks");
                const int64 friendTicks = Kept(st, kEnd, "regen.fticks");
                const bool regen = amount >= 0 && friendAmount >= 0 && Near(amount * 1000, maxMana, 1000) &&
                                   Near(friendAmount * 1000, friendMax, 1000) && duration == int64(kReplenishmentMs) &&
                                   friendDuration == int64(kReplenishmentMs) && ticks >= 2 && friendTicks >= 2 &&
                                   Kept(st, kEnd, "regen.pticksok") == 1 && Kept(st, kEnd, "regen.fticksok") == 1;
                ok = ok && searHeals == 0 && searHits >= 1 && regen;
                value += ",sear=" + Shown(searHeals) + "/" + Shown(searHits) + ",regen=" + Shown(Ratio(amount, maxMana, 10000)) + "/" +
                         Shown(Ratio(friendAmount, friendMax, 10000)) + "@" + Shown(duration) + ",ticks=" + Shown(ticks) + "/" +
                         Shown(friendTicks);
                detail += "; Mind Sear healed " + Shown(searHeals) + " times and its tick hit " + Shown(searHits) +
                          " times; Replenishment's amount on him " + Shown(amount) + " of his " + Shown(maxMana) +
                          " maximum mana, on the friend " + Shown(friendAmount) + " of " + Shown(friendMax) +
                          ", the amount wanted within 1 mana of a thousandth of the maximum";
                detail = "he held Vampiric Embrace; " + detail;
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kEmbraceEveryMs = 2000;
            static constexpr uint32 kBlastEveryMs = 2000;
            static constexpr uint32 kSearEveryMs = 6500;
            static constexpr uint32 kPainEveryMs = 4300;
            static constexpr uint32 kTouchEveryMs = 2000;
            static constexpr uint32 kRegenMs = 4300;
            static constexpr uint32 kEndMs = 600;
            static constexpr uint32 kReplenishmentMs = 15000;
            static constexpr uint32 kLowManaPercent = 40;
            static constexpr float kSecondCamelAcross = 6.0f;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kEmbrace = 1;
            static constexpr uint32 kBlast = 2;
            static constexpr uint32 kSear = 3;
            static constexpr uint32 kPain = 4;
            static constexpr uint32 kTouch = 5;
            static constexpr uint32 kSecond = 6;
            static constexpr uint32 kRegen = 7;
            static constexpr uint32 kEnd = 8;
            static constexpr size_t kSteps = kEnd + 1;

            ObjectGuid m_friend;                ///< the friend, spawned after the stage
            std::unique_ptr<Group> m_group;     ///< the group he and the friend are linked to; never stored

            /// Whether `actual` is within 1 of `wanted`: one point either side for the float products and the
            /// truncations the engine makes of a percent.
            static bool Near(int64 actual, int64 wanted, int64 slack = 1)
            {
                return actual >= 0 && wanted >= 0 && actual + slack >= wanted && actual <= wanted + slack;
            }

            /// What the engine makes of a heal of 15290 of `base` base points on one of its effects at `to`, cast by
            /// `p`: his done bonus, then the target's taken bonus, as Spell::EffectHeal applies them.
            static int64 EngineHeal(Player* p, Unit* to, int64 base)
            {
                SpellEntry const* heal = sSpellStore.LookupEntry(kEmbraceHeal);
                if (!heal || !to || base <= 0)
                {
                    return 0;
                }
                const uint32 done = p->Combat().SpellHealingBonusDone(to, heal, int32(base), HEAL);
                return int64(to->Combat().SpellHealingBonusTaken(p, heal, int32(done), HEAL));
            }

            /// What the event of step `step`, a hit or a tick of `damage`, is wanted to heal him and the friend: his
            /// effect 1 and effect 0 on him, effect 0 on the friend; kept under `name`.
            void JudgeEvent(Seen& seen, char const* name, uint32 step, int64 damage, int64 percent, Player* p, Player* friendPlayer,
                            St const& st)
            {
                const std::string key(name);
                const int64 party = damage > 0 ? percent * damage / 200 : 0;
                const int64 self = damage > 0 ? percent * damage / 100 - party : 0;
                const HealRead onHim = HealsOf(step, kEmbraceHeal, st.player.GetRawValue());
                const HealRead onFriend = friendPlayer ? HealsOf(step, kEmbraceHeal, friendPlayer->GetObjectGuid().GetRawValue()) : HealRead();
                seen.reads[key + ".d"] = damage;
                seen.reads[key + ".pa"] = onHim.healed;
                seen.reads[key + ".pn"] = onHim.logs;
                seen.reads[key + ".pe"] = EngineHeal(p, p, party) + EngineHeal(p, p, self);
                seen.reads[key + ".fa"] = onFriend.healed;
                seen.reads[key + ".fn"] = onFriend.logs;
                seen.reads[key + ".fe"] = EngineHeal(p, friendPlayer, party);
                m_rec.Note(key + ": the damage " + U(uint64(damage)) + "; base points on the party's effect " + U(uint64(party)) + ", on his own " +
                           U(uint64(self)) + "; the logs of " + U(kEmbraceHeal) + " healed him " + U(uint64(onHim.healed)) + " in " +
                           U(onHim.logs) + " and the friend " + U(uint64(onFriend.healed)) + " in " + U(onFriend.logs));
            }

            /// The damage of the first hit of `spell` he dealt in step k's windows; -1 when none came.
            int64 FirstHit(uint32 k, uint32 spell) const
            {
                std::vector<std::string> const hits = HitAmounts(k, spell);
                return hits.empty() ? -1 : int64(strtoul(hits[0].c_str(), NULL, 10));
            }

            /// The damage of the first tick of `spell` he dealt in step k's windows; -1 when none came.
            int64 FirstTick(uint32 k, uint32 spell) const
            {
                std::vector<uint32> const ticks = TickAmounts(k, spell);
                return ticks.empty() ? -1 : int64(ticks[0]);
            }

            /// Every judgement, made at the last step with the units at hand: the three events' heals against the
            /// amounts wanted, Mind Sear's, and the two holders of Replenishment with their ticks.
            void Judge(St const& st, Player* p, Player* friendPlayer, Seen& seen)
            {
                const int64 percent = DataValue(kVampiricEmbrace, EFFECT_INDEX_0);
                seen.reads["friend"] = friendPlayer ? 1 : 0;
                JudgeEvent(seen, "blast", kBlast, FirstHit(kBlast, kMindBlast), percent, p, friendPlayer, st);
                JudgeEvent(seen, "tick", kPain, FirstTick(kPain, kShadowWordPain), percent, p, friendPlayer, st);
                JudgeEvent(seen, "second", kSecond, FirstHit(kSecond, kMindBlast), percent, p, friendPlayer, st);

                const uint64 him = st.player.GetRawValue();
                const uint64 other = friendPlayer ? friendPlayer->GetObjectGuid().GetRawValue() : 0;
                seen.reads["sear.heals"] = int64(HealsOf(kSear, kEmbraceHeal, him).logs) + int64(HealsOf(kSear, kEmbraceHeal, other).logs);
                seen.reads["sear.hits"] = int64(HitAmounts(kSear, kMindSearTick).size());
                m_rec.Note("Mind Sear: " + Shown(seen.reads["sear.heals"]) + " logs of " + U(kEmbraceHeal) + " about him or the friend, " +
                           Shown(seen.reads["sear.hits"]) + " hit logs of " + U(kMindSearTick));

                ReadReplenishment(seen, "p", p, kRegen, him);
                ReadReplenishment(seen, "f", friendPlayer, kRegen, other);
            }

            /// Replenishment on `unit` (cast by him): its amount, its maximum duration, the unit's maximum mana, the
            /// ticks logged about it in step k's windows and whether each is the holder's amount; kept under
            /// `regen.<which>...`.
            void ReadReplenishment(Seen& seen, char const* which, Player* unit, uint32 k, uint64 guid)
            {
                const std::string key = std::string("regen.") + which;
                SpellAuraHolder* held = unit ? unit->Auras().GetSpellAuraHolder(kReplenishment) : NULL;
                Aura* aura = held ? held->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                seen.reads[key + "amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                seen.reads[key + "limit"] = unit ? int64(unit->GetMaxPower(POWER_MANA)) : -1;
                seen.reads[key + "duration"] = held ? int64(held->GetAuraMaxDuration()) : -1;
                seen.reads[key + "mana"] = unit ? int64(unit->GetPower(POWER_MANA)) : -1;
                std::vector<Tick> const ticks = TicksOn(k, kReplenishment, guid, SPELL_AURA_PERIODIC_ENERGIZE);
                bool every = !ticks.empty();
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    every = every && int64(ticks[i].amount) == seen.reads[key + "amount"];
                }
                seen.reads[key + "ticks"] = int64(ticks.size());
                seen.reads[key + "ticksok"] = every ? 1 : 0;
                m_rec.Note(std::string("Replenishment on ") + (which[0] == 'p' ? "him" : "the friend") + ": " +
                           (unit ? HolderOf(unit, kReplenishment) : std::string("no unit")) + ", amount " + Shown(seen.reads[key + "amount"]) +
                           " of a maximum of " + Shown(seen.reads[key + "limit"]) + " mana, " + U(ticks.size()) + " ticks logged in step " + U(k + 1));
            }

            /// He and the friend leave the group, which is deleted.
            void LeaveTheGroup(Player* p, Player* friendPlayer)
            {
                if (!m_group)
                {
                    return;
                }
                if (p->GetGroup() == m_group.get())
                {
                    p->SetGroup(NULL);
                }
                if (friendPlayer && friendPlayer->GetGroup() == m_group.get())
                {
                    friendPlayer->SetGroup(NULL);
                }
                m_group.reset();
                m_rec.Note("he and the friend left the group");
            }
        };
    }

    void RegisterPriestVampiricEmbraceScenarios(Runner& r)
    {
        r.Register(new PriestVampiricEmbrace());
    }
}
