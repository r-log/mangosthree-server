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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanDeepHealing.cpp
 * @brief Deep Healing (1737): the mastery of Restoration raises his heals by the health the target lacks times his mastery with its
 * fraction kept, in a Riptide's periodic amount and in a Healing Stream Totem's tick.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprint of Riptide (61295), as prints.py writes it from the client data.
        std::vector<SpellPrint> const& DeepHealingPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1737 `shaman-deep-healing`: the Restoration stage with his healing power raised to 30000 (so that the two readings of the
         * mastery, with its fraction and without, part by several points) and his mastery rating staged at 956 (5.33 points at
         * 179.28 a rating point, so that his mastery is a whole number of points and 5.33, and three times it 39.99 a Deep Healing
         * percent, which the aura's integer holds as 39), and one level 85 human mage friend 20 yards ahead of him in his
         * group at half health. Three steps, each acting at its start:
         *  1. the friend's health set to half and Riptide cast at him, triggered, its cooldown taken off by call; the periodic
         *     amount its aura stored at its apply (the done amount of one tick, which the tick's heal takes at 100 percent) read
         *     at the step's read, against the two wants below;
         *  2. Riptide taken off the friend, his health set to a fifth, a combat flag put on him (the Camel) and Healing Stream Totem dropped (his triggered cast of
         *     5394, as 1600 does); the first heal of 52042 the friend takes (the totem's first tick, about 2.1 s after the drop,
         *     before the second) read from the step's windows, against the two wants;
         *  3. the totem ended and the group left.
         *
         * The wants are the engine's rule read in the act, never through Unit::SpellHealingBonusDone: the effect's own value as
         * a cast takes it (Riptide's effect 1 holds no variance; the totem's own 5672 aura amount) plus the share of his healing
         * power (the effect's client coefficient, 0.1125 for Riptide's periodic effect and 0.0827 for 5672, times his healing
         * power, the integer of the product), times his healing-done percents, times 1 plus Deep Healing's term: the coefficient
         * of 77226 (3.0) times his mastery points, divided by 100 and times the health the friend lacks as a part of his maximum,
         * in the act that heals, and times the spell modifiers of the heal's kind. `float` keeps the mastery's fraction (39.99),
         * `int` takes the aura's stored amount as it stands (the integer 39).
         *
         * `deepHealing`: `tick=<float|int|other>,totem=<float|int|other>`: the reading each amount is within 2 points of. OK at
         * `tick=float,totem=float`; the master's loop reads the aura's integer: BUG at `tick=int,totem=int`. If the two wants lie
         * less than 18 points apart, the friend, the totem or the mastery's fraction were not staged as wanted: BUG (staging).
         */
        class ShamanDeepHealing : public RestorationProofScenario
        {
        public:
            ShamanDeepHealing() : RestorationProofScenario("shaman-deep-healing", 1737, "deepHealing") {}

        protected:
            std::vector<uint32> Spells() const override { return { kRiptide, kHealingStreamTotemSpell }; }
            int32 SpellPower() const override { return kHealingPower; }
            int32 MasteryRating() const override { return kMasteryRating; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal });
                prints.insert(prints.end(), DeepHealingPrints().begin(), DeepHealingPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away, at half health; his healing power " +
                           std::to_string(p.SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) + " (staged " + std::to_string(kHealingPower) + ")");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRiptideMs), Wait(kTotemMs), Wait(kEndMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = Friend();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kRiptideStep)
                    {
                        reads["tick"] = AmountOf(friendPlayer, kRiptide, EFFECT_INDEX_1);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!friendPlayer || p->GetGroup() != m_group.get() || friendPlayer->GetGroup() != m_group.get())
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                reads["staged"] = 1;
                if (k == kRiptideStep)
                {
                    HalveHealth(friendPlayer);
                    SpellEntry const* riptide = sSpellStore.LookupEntry(kRiptide);
                    SpellEffectEntry const* periodic = riptide ? riptide->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                    if (!periodic)
                    {
                        return;
                    }
                    int32 points = periodic->EffectBasePoints;
                    int32 const base = p->CalculateSpellDamage(friendPlayer, riptide, EFFECT_INDEX_1, &points);
                    KeepWants(*p, *friendPlayer, double(base), periodic->EffectBonusCoefficient, SPELLMOD_DOT, kRiptide, reads);
                    m_rec.Note("his mastery " + std::to_string(int64(p->GetFloatValue(PLAYER_MASTERY) * 1000.0f)) + " thousandths of a point; Deep Healing's stored amount " +
                               std::to_string(reads["stored"]) + "; the wants for a periodic amount of base " + std::to_string(base) + ": " + std::to_string(reads["wantFloat"]) +
                               " with the fraction, " + std::to_string(reads["wantInt"]) + " with the integer");
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->RemoveSpellCooldown(kRiptide, true);
                    p->CastSpell(friendPlayer, kRiptide, true);
                    m_rec.Note("Riptide cast at the friend, triggered");
                }
                else if (k == kTotemStep)
                {
                    friendPlayer->RemoveAurasByCasterSpell(kRiptide, p->GetObjectGuid());
                    // the friend at a fifth of his maximum and in combat with the Camel (a flag only, five seconds), so that his
                    // out-of-combat regeneration gives him nothing before the first tick and the term reads the health set here
                    friendPlayer->SetHealth(friendPlayer->GetMaxHealth() / 5);
                    if (camel)
                    {
                        friendPlayer->SetInCombatState(true, camel);
                    }
                    reads["combat"] = friendPlayer->IsInCombat() ? 1 : 0;
                    m_rec.Note(std::string("the friend at a fifth of his health, in combat: ") + (reads["combat"] ? "yes" : "no"));
                    DropTotem(*p, kHealingStreamTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem ? 1 : 0;
                    int64 const own = AmountOf(totem, kHealingStream, EFFECT_INDEX_0);
                    reads["own"] = own;
                    SpellEntry const* stream = sSpellStore.LookupEntry(kHealingStream);
                    SpellEffectEntry const* effect = stream ? stream->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    if (effect && own > 0)
                    {
                        KeepWants(*p, *friendPlayer, double(own), effect->EffectBonusCoefficient, SPELLMOD_DAMAGE, kHealingStream, reads);
                    }
                    m_rec.Note(TotemText(ReadTotem(totem)) + "; its own 5672 amount " + std::to_string(own) + "; the wants for a tick: " +
                               std::to_string(reads["wantFloat"]) + " with the fraction, " + std::to_string(reads["wantInt"]) + " with the integer");
                }
                else
                {
                    EndTotems(p);
                    LeaveTheGroup(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kRiptideStep, "staged") != 1 || Kept(st, kTotemStep, "staged") != 1 || Kept(st, kTotemStep, "totem") != 1 ||
                    Kept(st, kTotemStep, "combat") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friend and the totem were not staged as wanted)";
                }
                Player* friendPlayer = Friend();
                std::vector<uint32> const ticks = friendPlayer ? HealsOn(kTotemStep, kHealingStreamHeal, friendPlayer->GetObjectGuid()) : std::vector<uint32>();
                int64 const riptide = Kept(st, kRiptideStep, "tick");
                int64 const totem = ticks.empty() ? -1 : int64(ticks[0]);
                // the mastery's fraction: three times his points must lie close under a whole number, so that the integer and the fraction part
                int64 const thousandths = Kept(st, kRiptideStep, "threeTimes");
                bool const fraction = thousandths >= 0 && thousandths % 1000 >= 900;
                bool const apart = Apart(st, kRiptideStep) && Apart(st, kTotemStep);
                std::string const tick = Reading(st, kRiptideStep, riptide);
                std::string const totemReading = Reading(st, kTotemStep, totem);
                bool const staged = fraction && apart && Kept(st, kRiptideStep, "stored") > 0;
                bool const ok = staged && tick == "float" && totemReading == "float";
                std::string const line = "tick=" + tick + ",totem=" + totemReading;
                std::string const detail =
                    "Deep Healing (77226: the Restoration mastery, 3.0 a point) raises the amount a heal of his takes by the mastery times the health the "
                    "target lacks, with the mastery's fraction kept, not the aura's integer; Riptide's periodic amount stored " + std::to_string(riptide) + " (wanted " +
                    std::to_string(Kept(st, kRiptideStep, "wantFloat")) + " with the fraction, " + std::to_string(Kept(st, kRiptideStep, "wantInt")) + " with the integer) and the "
                    "totem's first tick healed " + std::to_string(totem) + " (wanted " + std::to_string(Kept(st, kTotemStep, "wantFloat")) + " and " +
                    std::to_string(Kept(st, kTotemStep, "wantInt")) + "); his mastery's three times " + std::to_string(thousandths) + " thousandths of a Deep Healing percent, "
                    "the aura's integer " + std::to_string(Kept(st, kRiptideStep, "stored")) + "; staged as wanted (the fraction near a whole number, the two readings "
                    "parted by 18 or more: " + (staged ? "yes" : "no") + "; the two wants' gap " + std::to_string(std::llabs(Kept(st, kRiptideStep, "wantFloat") - Kept(st, kRiptideStep, "wantInt"))) + " and " +
                    std::to_string(std::llabs(Kept(st, kTotemStep, "wantFloat") - Kept(st, kTotemStep, "wantInt"))) + "; the totem healed " + U(uint32(ticks.size())) + " times in its step";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kHealingPower = 30000;      ///< the healing power staged, so that the two readings part by several points
            static constexpr int32 kMasteryRating = 956;       ///< 5.33 mastery points at 179.28 a rating point
            static constexpr uint32 kDeepHealing = 77226;
            static constexpr float kFriendYards = 20.0f;
            static constexpr uint32 kRiptideMs = 2500;
            static constexpr uint32 kTotemMs = 3200;           ///< the totem's first tick comes about 2.1 s after the drop, the second 2 s later
            static constexpr uint32 kEndMs = 1500;
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kRiptideStep = 0;
            static constexpr uint32 kTotemStep = 1;
            static constexpr int64 kApartFloor = 18;           ///< the least gap between the two wants: nine times the tolerance
            static constexpr int64 kTolerance = 2;             ///< the points a reading may differ from its want: the roundings of the engine's float arithmetic

            /// What step k kept as the wants: whether they part by 18 points or more.
            static bool Apart(St const& st, uint32 k)
            {
                int64 const f = Kept(st, k, "wantFloat");
                int64 const i = Kept(st, k, "wantInt");
                return f > 0 && i > 0 && std::llabs(f - i) >= kApartFloor;
            }

            /// Which want `amount` is within the tolerance of, step k's: `float`, `int` or `other`.
            static std::string Reading(St const& st, uint32 k, int64 amount)
            {
                if (amount > 0 && std::llabs(amount - Kept(st, k, "wantFloat")) <= kTolerance)
                {
                    return "float";
                }
                if (amount > 0 && std::llabs(amount - Kept(st, k, "wantInt")) <= kTolerance)
                {
                    return "int";
                }
                return "other";
            }

            /// Keeps in `reads` the two wants for a heal of `spell` whose effect holds `base`, with the client coefficient `coefficient`
            /// of its heal effect: (base + the integer of his healing power times the coefficient) times his healing-done percents and
            /// 1 plus Deep Healing's term (the mastery's coefficient times his points, with the fraction as `wantFloat`, with the aura's
            /// stored integer as `wantInt`, divided by 100 and times the health the friend lacks, in the act that heals), times
            /// the spell modifiers of `op`; the stored amount and three times his points in thousandths too.
            void KeepWants(Player& p, Unit& target, double base, float coefficient, SpellModOp op, uint32 spell, std::map<std::string, int64>& reads)
            {
                SpellEntry const* mastery = sSpellStore.LookupEntry(kDeepHealing);
                SpellEffectEntry const* masteryEffect = mastery ? mastery->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!masteryEffect)
                {
                    return;
                }
                double const points = double(p.GetFloatValue(PLAYER_MASTERY));
                double const withFraction = double(masteryEffect->EffectBonusCoefficient) * points;
                int64 const stored = AmountOf(&p, kDeepHealing, EFFECT_INDEX_0);
                double const withInteger = double(stored);
                float const lacks = target.GetMaxHealth() ? std::max(0.0f, 1.0f - float(target.GetHealth()) / float(target.GetMaxHealth())) : 0.0f;
                double percents = 1.0;
                Unit::AuraList const& done = p.GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (Unit::AuraList::const_iterator i = done.begin(); i != done.end(); ++i)
                {
                    percents *= (100.0 + double((*i)->GetModifier()->m_amount)) / 100.0;
                }
                double const modifiers = double(ModifiedPercent(p, spell, op)) / 100.0;
                int32 const share = int32(float(p.SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) * coefficient);
                double const sum = base + double(share);
                reads["stored"] = stored;
                reads["threeTimes"] = int64(std::floor(points * 3.0 * 1000.0 + 0.5));
                reads["wantFloat"] = int64(std::floor(sum * percents * (100.0 + withFraction * double(lacks)) / 100.0 * modifiers));
                reads["wantInt"] = int64(std::floor(sum * percents * (100.0 + withInteger * double(lacks)) / 100.0 * modifiers));
            }
        };
    }

    void RegisterShamanDeepHealingScenarios(Runner& r)
    {
        r.Register(new ShamanDeepHealing());
    }
}
