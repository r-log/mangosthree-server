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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanAncestralAwakening.cpp
 * @brief Ancestral Awakening (1728): a critical heal of his heals the lowest-percent friend within 40 yards for the
 * rank's percent of it, with no Deep Healing.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Ancestral Awakening rank 3 (51558), its two spells (52759, 52752) and the four heals the
        /// scenario casts (Greater Healing Wave 77472, Unleash Life 73685 with Unleash Elements 73680, Healing Surge 8004),
        /// as prints.py writes them from the client data.
        std::vector<SpellPrint> const& AncestralAwakeningPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51558: 26 fields, fnv 910e1656
                { 51558, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52759: 26 fields, fnv 2ba60d83
                { 52759, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 27 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52752: 26 fields, fnv 5018fb79
                { 52752, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1728 `shaman-ancestral-awakening`: the Restoration stage, Ancestral Awakening rank 3 (51558) put on him by call with
         * himself as its caster, and four friends in his group, level 85 human mages: A 20 yards from him at 60 percent of its
         * health, B 45 yards at 30 percent, C 10 yards at 90 percent and N 20 yards to the side at 100 percent. His spell crit is
         * made certain (SetCrit) before each heal, his mana is full and his own health too. Four steps of 2.5 s (the first of
         * 1.5 s), each acting at its start: 0. the stage; 1. a critical Greater Healing Wave at C, triggered; 2. a critical
         * Unleash Life at C, triggered (the buff it leaves on him taken off after the cast); 3. B at 100 percent and N at 30
         * percent, a critical Healing Surge at C, triggered. The instant casts land in their acts; each step's heal logs of 52752
         * are read from its own windows, and the logs of the heal the cast made.
         *
         * Who is picked: the friend whose log of 52752 the step holds, named by its letter (`S` for him). The pick is the lowest
         * health percent within 40 yards of him: A in steps 1 and 2 (B is lower but 45 yards away), N in step 3 (B, now the
         * highest, is passed over). The master picks the same friends (its Deep Healing term is what parts its
         * amount).
         *
         * The amount: 52752's log is the rank's percent of the whole heal (the heal log's amount word, which holds the overheal
         * with the rest: the proc sees the heal before the overheal is cut), with no Deep Healing for the picked friend's health
         * (the retail 4.3.4 sniff, build 15595: 21864 = 0.30 x 68756 x 1.06 at 0.627 of his health, the 1.06 the friend's healing
         * taken): `heal x 30 / 100`, one point of tolerance. The friends are staged under full health, so that Deep Healing, if it
         * were taken, would part from the plain share by more than a point (`wantMastery`, kept for that check:
         * `heal x 30 / 100 x (1 + c x M x (1 - h / H) / 100)`, c the mastery's coefficient from 77226's effect 0, M his mastery
         * points and h / H the friend's health and maximum read in the act that heals). 52752 has no family and cannot crit
         * (attribute 0x20000000 of the second word, SPELL_ATTR_EX2_CANT_CRIT), so no class modifier of his and no crit scales it;
         * the percent the heal can take is every healing-done percent aura of his and the damage modifiers (SPELLMOD_DAMAGE)
         * that name it, read in the act and folded into the want.
         *
         * `pick=<step 1>/<step 2>/<step 3>,amount=<plain|mastery|other>`. OK at `pick=A/A/N,amount=plain`; the master's heal
         * takes Deep Healing: BUG at `pick=A/A/N,amount=mastery`.
         */
        class ShamanAncestralAwakening : public RestorationProofScenario
        {
        public:
            ShamanAncestralAwakening() : RestorationProofScenario("shaman-ancestral-awakening", 1728, "ancestralAwakening") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kGreaterHealingWave, kUnleashElementsSpell, kHealingSurge };
            }

            /// C 10 yards ahead of him, A 20 yards, B 45 yards (all on his +y side), N 20 yards to his +x side; all in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kCYards);
                if (Player* c = Friend())
                {
                    m_c = c->GetObjectGuid();
                }
                Player* a = m_staged ? StageSecondFriend(kAYards) : NULL;
                Player* b = m_staged ? StageSecondFriend(kBYards) : NULL;
                Player* n = m_staged ? StageNearFriend(kNYards) : NULL;
                m_a = a ? a->GetObjectGuid() : ObjectGuid();
                m_b = b ? b->GetObjectGuid() : ObjectGuid();
                m_n = n ? n->GetObjectGuid() : ObjectGuid();
                m_staged = m_staged && a && b && n;
                m_rec.Note(std::string("the four friends ") + (m_staged ? "spawned" : "not all spawned") + " (C 10 yards, A 20, B 45, N 20 to the side), in his group");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kStageMs));
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), AncestralAwakeningPrints().begin(), AncestralAwakeningPrints().end());
                return prints;
            }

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
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* c = sPlayerRegistry.Find(m_c);
                Player* a = sPlayerRegistry.Find(m_a);
                Player* b = sPlayerRegistry.Find(m_b);
                Player* n = sPlayerRegistry.Find(m_n);
                bool const here = m_staged && c && a && b && n && c->GetGroup() == m_group.get() && a->GetGroup() == m_group.get() &&
                                  b->GetGroup() == m_group.get() && n->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friends were not staged as wanted");
                    return;
                }
                m_shaman = p->GetObjectGuid();
                p->SetHealth(p->GetMaxHealth());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == 0)
                {
                    PutAura(p, kAncestralAwakening, p);
                    reads["percent"] = AmountOf(p, kAncestralAwakening, EFFECT_INDEX_0);
                    reads["rank"] = Holds(p, kAncestralAwakening);
                    SpellEntry const* mastery = sSpellStore.LookupEntry(kDeepHealing);
                    SpellEffectEntry const* effect = mastery ? mastery->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    reads["coefficient"] = effect ? int64(std::lround(effect->EffectBonusCoefficient * 1000.0f)) : -1;
                    m_rec.Note("Ancestral Awakening rank 3 put on him by call: " + std::string(Kept(st, 0, "rank") == 1 ? "held" : "not held") + ", its percent " +
                               std::to_string(Kept(st, 0, "percent")) + "; his mastery " + std::to_string(p->GetFloatValue(PLAYER_MASTERY)) +
                               ", the mastery's coefficient (thousandths) " + std::to_string(Kept(st, 0, "coefficient")));
                    return;
                }
                // the friends' healths, set before the cast: A 60, B 30 (100 in the last step), C 90, N 100 (30 in the last step)
                SetPercent(a, 60);
                SetPercent(b, k == kLastStep ? 100 : 30);
                SetPercent(c, 90);
                SetPercent(n, k == kLastStep ? 30 : 100);
                SetCrit(*p, true);
                // what the amount is reckoned from, read in the act that heals
                reads["mastery"] = int64(std::lround(p->GetFloatValue(PLAYER_MASTERY) * 1000.0f));
                reads["hA"] = int64(a->GetHealth());
                reads["maxA"] = int64(a->GetMaxHealth());
                reads["hB"] = int64(b->GetHealth());
                reads["maxB"] = int64(b->GetMaxHealth());
                reads["hC"] = int64(c->GetHealth());
                reads["maxC"] = int64(c->GetMaxHealth());
                reads["hN"] = int64(n->GetHealth());
                reads["maxN"] = int64(n->GetMaxHealth());
                reads["donePermille"] = int64(std::lround(DonePercent(*p) * 1000.0));
                uint32 const spell = SpellOf(k);
                p->Casting().RemoveSpellCooldown(spell, true);
                m_rec.Note("a critical heal of " + U(spell) + " at C, triggered; the friends' healths A " + std::to_string(Kept(st, k, "hA")) + " of " +
                           std::to_string(Kept(st, k, "maxA")) + ", B " + std::to_string(Kept(st, k, "hB")) + " of " + std::to_string(Kept(st, k, "maxB")) +
                           ", C " + std::to_string(Kept(st, k, "hC")) + " of " + std::to_string(Kept(st, k, "maxC")) + ", N " + std::to_string(Kept(st, k, "hN")) +
                           " of " + std::to_string(Kept(st, k, "maxN")));
                p->CastSpell(c, spell, true);
                if (spell == kUnleashLifeSpell)
                {
                    p->Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                    p->Casting().RemoveSpellCooldown(kUnleashLifeSpell, true);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "rank") != 1 || Kept(st, 0, "percent") <= 0 ||
                    Kept(st, 0, "coefficient") <= 0)
                {
                    return "BUG(staging: the steps did not all run, or the friends, the rank or the mastery's coefficient were not staged as wanted)";
                }
                int64 const percent = Kept(st, 0, "percent");
                double const coefficient = double(Kept(st, 0, "coefficient")) / 1000.0;
                std::string picks;
                bool allMastery = true;
                bool allPlain = true;
                std::string detail;
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    int64 const mastery = Kept(st, k, "mastery");
                    if (mastery <= 0 || Kept(st, k, "staged") != 1)
                    {
                        return "BUG(staging: a step did not stage the friends, or his mastery was 0)";
                    }
                    // the heal the cast made at C, and the logs of 52752 by friend
                    std::vector<HealLog> const heal = HealLogsOf(k, SpellOf(k), m_c);
                    char const letters[] = { 'A', 'B', 'C', 'N', 'S' };
                    ObjectGuid const guids[] = { m_a, m_b, m_c, m_n, m_shaman };
                    std::string who;
                    uint32 healed = 0;
                    std::vector<HealLog> picked;
                    for (uint32 i = 0; i < 5; ++i)
                    {
                        std::vector<HealLog> const logs = HealLogsOf(k, kAwakeningHeal, guids[i]);
                        if (!logs.empty())
                        {
                            who += letters[i];
                            healed += uint32(logs.size());
                            picked = logs;
                        }
                    }
                    std::string const pick = healed == 0 ? std::string("none") : healed == 1 ? who : "many(" + who + ")";
                    picks += (picks.empty() ? "" : "/") + pick;
                    if (heal.size() != 1 || healed != 1)
                    {
                        allMastery = false;
                        allPlain = false;
                        detail += "step " + U(k) + ": " + U(uint32(heal.size())) + " heals of " + U(SpellOf(k)) + " at C, " + U(healed) + " of 52752 (" + pick + "); ";
                        continue;
                    }
                    // the picked friend's health and maximum, read in the act
                    char const name = who[0];
                    int64 const h = Kept(st, k, name == 'A' ? "hA" : name == 'B' ? "hB" : name == 'C' ? "hC" : "hN");
                    int64 const maxHealth = Kept(st, k, name == 'A' ? "maxA" : name == 'B' ? "maxB" : name == 'C' ? "maxC" : "maxN");
                    double const missing = name == 'S' || maxHealth <= 0 ? 0.0 : 1.0 - double(h) / double(maxHealth);
                    double const done = double(Kept(st, k, "donePermille")) / 1000.0;
                    int64 const whole = int64(heal[0].heal);
                    int64 const base = whole * percent / 100;
                    int64 const wantPlain = int64(double(base) * done);
                    int64 const wantMastery = int64(double(base) * (1.0 + coefficient * (double(mastery) / 1000.0) * missing / 100.0) * done);
                    int64 const amount = int64(picked[0].heal);
                    // the two wants must part, else a heal with Deep Healing could not be told from one without
                    bool const parted = wantMastery > wantPlain + 1;
                    bool const plain = parted && amount >= wantPlain - 1 && amount <= wantPlain + 1;
                    bool const withMastery = parted && amount >= wantMastery - 1 && amount <= wantMastery + 1;
                    allMastery = allMastery && withMastery;
                    allPlain = allPlain && plain;
                    detail += "step " + U(k) + ": the heal " + std::to_string(whole) + " (overheal " + std::to_string(int64(heal[0].overheal)) + "), 52752 on " + pick +
                              " for " + std::to_string(amount) + ", the plain share " + std::to_string(wantPlain) + ", what Deep Healing would give " +
                              std::to_string(wantMastery) + " (the friend's health " + std::to_string(h) + " of " + std::to_string(maxHealth) + "); ";
                }
                std::string const amount = allPlain ? "plain" : allMastery ? "mastery" : "other";
                bool const ok = picks == "A/A/N" && allPlain;
                std::string const line = "pick=" + picks + ",amount=" + amount;
                return line + (ok ? "(OK: " : "(BUG: ") +
                       std::string("a critical heal of his casts Ancestral Awakening, which picks the lowest-percent friend within 40 yards of him (A, not B at 45 yards; "
                                   "then N, once B is the highest) and heals it for the rank's percent of the whole heal, with no Deep Healing for that friend's health: ") +
                       detail + ")";
            }

        private:
            static constexpr uint32 kAncestralAwakening = 51558;
            static constexpr uint32 kAwakeningHeal = 52752;
            static constexpr uint32 kDeepHealing = 77226;
            static constexpr uint32 kStageMs = 1500;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kLastStep = 3;
            static constexpr float kCYards = 10.0f;
            static constexpr float kAYards = 20.0f;
            static constexpr float kBYards = 45.0f;
            static constexpr float kNYards = 20.0f;

            bool m_staged = false;
            ObjectGuid m_a;
            ObjectGuid m_b;
            ObjectGuid m_c;
            ObjectGuid m_n;
            ObjectGuid m_shaman;

            /// The heal step k casts at C: Greater Healing Wave, Unleash Life, Healing Surge.
            static uint32 SpellOf(uint32 k)
            {
                static uint32 const spells[] = { 0, kGreaterHealingWave, kUnleashLifeSpell, kHealingSurge };
                return k < kSteps ? spells[k] : 0;
            }

            /// `unit`'s health set to `percent` of its maximum.
            static void SetPercent(Player* unit, uint32 percent)
            {
                unit->SetHealth(unit->GetMaxHealth() * percent / 100);
            }

            /// A level 85 human mage, `yards` from him on his +x side and in his group (the one StageFriend made).
            Player* StageNearFriend(float yards)
            {
                float const x = P0.x + yards;
                Player* side = SpawnPlayer(x, P0.y, Ground(x, P0.y, P0.z), PlayerFacing(), CLASS_MAGE);
                if (!side)
                {
                    return NULL;
                }
                side->SetLevel(kFriendLevel);
                side->InitStatsForLevel(true);
                side->SetGroup(m_group.get(), 0);
                return side;
            }

            /// The product of the healing-done percent auras on `p` and the percent the damage modifiers that name 52752 make of
            /// 100: what a heal that no family mask fits still takes (none, on this stage: read to prove it).
            static double DonePercent(Player& p)
            {
                double done = 1.0;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0 + (*i)->GetModifier()->m_amount) / 100.0;
                }
                return done * double(ModifiedPercent(p, kAwakeningHeal, SPELLMOD_DAMAGE)) / 100.0;
            }
        };
    }

    void RegisterShamanAncestralAwakeningScenarios(Runner& r)
    {
        r.Register(new ShamanAncestralAwakening());
    }
}
