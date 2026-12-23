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
#include "Opcodes.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanHealKit.cpp
 * @brief The Restoration heal kit (1738): the heals' amounts, costs and casting times, Riptide's heal over time with its
 * glyph and under haste, Unleash Life's twenty percent, the heal crit at twice, Purification's twenty-five percent and
 * half second, and Healing Stream Totem's reach, each judged against the client's rule.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the kit stages and casts, as prints.py writes them from the client data: Healing Rain (73920)
        /// and its heal (73921), Healing Wave (331), Healing Surge (8004), Greater Healing Wave (77472), Riptide (61295),
        /// Glyph of Riptide (63273), Unleash Elements (73680) with Unleash Life (73685), and the haste aura (44605) the kit puts on
        /// him. The totem's four (5394, 5672, 52041, 52042) come from the totem table, the stage's holders from the base.
        std::vector<SpellPrint> const& HealKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 73920: 49 fields, fnv 351054fa
                { 73920, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73921: 26 fields, fnv 3ff05ca7
                { 73921, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1826 }, { "eff0.EffectBonusCoefficient", 1033610723 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 347 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 63273: 26 fields, fnv 8ca18a44
                { 63273, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 44605: 26 fields, fnv 203c7b77
                { 44605, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1738 `shaman-heal-kit`: the Restoration stage at 3000 spell power with no mastery rating staged (so his mastery is his
         * Mastery passive's whole base, and Deep Healing's term, three times it, is a whole number the engine's integer and float
         * readings share), a level 85 human mage friend A 20 yards ahead of him and a second friend B 35 yards ahead, both in his
         * group, and a third mage C 10 yards to his side outside it; each at half health before every act. Seventeen steps, each
         * acting at its start; a cast lands in its step's wait and is read there (the heal logs of its step's windows), what the
         * act before it left is read in the next act:
         *  0. the stage (1.5 s): the client numbers read;
         *  1. Healing Wave at A, cast as the cast handler makes it (3.2 s);
         *  2. Healing Surge (2.5 s);
         *  3. Greater Healing Wave (3.2 s);
         *  4. Riptide at A, triggered: the direct heal in the act's window, its aura read at the step's read, the ticks over 15 s
         *     (16.5 s);
         *  5. Glyph of Riptide (63273) put on him, Riptide again (22.5 s);
         *  6. the glyph off, his crit made certain, Healing Surge (2.5 s);
         *  7. the crit off, Unleash Life (73685) cast at A, triggered, its buff read at the step's read (1.5 s);
         *  8. Healing Surge with the buff (2.5 s);
         *  9. the buff read gone, Unleash Life again (1.5 s);
         * 10. Riptide with the buff (3.6 s: the direct heal and the first tick);
         * 11. the buff read gone, Unleash Life again: the buff is cast at the start of this step, T = 0 (1.5 s);
         * 12. Healing Rain at A's place, triggered, at T = 1.5 s (5 s: its heals at 0, 2 and 4 s after its cast);
         * 13. at T = 6.5 s, inside the buff's 8000 ms (the client data's duration of 73685), the buff is read as it stood after
         *     Healing Rain's cast and three ticks, then taken off; a Healing Stream Totem dropped (4.5 s);
         * 14. the totem ended, Purification (16213) taken off him, Healing Wave (3.7 s);
         * 15. the glyph put on him again, a haste aura (44605 at four percent) added, Riptide again (22 s). The haste step is the
         *     last of the scenario: putting 44605 on and taking it off leaves his cast speed a float32 short of 1, so no
         *     cast-time judge may follow it;
         * 16. the last cost read, the group left (1 s).
         *
         * Every amount is the engine's rule for a scaled heal (the effect's base points and die are ignored) read in the act from
         * the client data: the scaled value `V` = the SpellScaling coefficient of the effect times the level 85 value of the class
         * table's row, `r` = the integer of `V` times the effect's variance, the roll `irand(-r, r) / 2` (so the base runs from
         * `V - r / 2` to `V + r / 2`), plus the effect's spell power coefficient times his read healing power as an integer, through
         * the product of his healing-done percent auras and Deep Healing's term (`3.0 x M x (1 - h / H)` percent for his mastery M
         * and the friend's health h of H as it stands in the act; the aura's mask names all four heals), then the percent his spell
         * modifiers make of 100 for the heal's kind. The engine's own bonus calls are never made. A Riptide tick takes Deep
         * Healing at the friend's health at its own moment, which climbs with the direct heal and each tick before it: its band runs
         * from the term at the highest health the step's last tick can meet (the act's health plus the direct heal's band high plus
         * the band highs of the ticks before it, plus, out of combat, 1.5% of his maximum health per 2 s of regeneration to that
         * tick and one more for the timer's phase) to the term at the health the act found, and no tick is larger than the one
         * before. A heal is in its band within three points and a third of a percent. A cost is the spell's percent of his base mana through his cost modifiers (Tidal Focus's -2), paid at the cast's end and read
         * by the next act as a fall of mana; Player::Regenerate (every 2 s, no fraction carried between calls) adds `UNIT_FIELD_POWER_
         * REGEN_(INTERRUPTED_)FLAT_MODIFIER x the mana rate x 2` per call, read in the cast's act with his combat state, so the judge
         * takes the smallest n of 0 to 2 for which `fall + n x tick` equals the cost within 2 points, prints n and the tick, and refuses
         * the cost with no Tidal Focus (printed too). A casting time is the SpellScaling cast time at his level plus Purification's flat
         * -500 on Healing Wave and Greater Healing Wave, as SMSG_SPELL_START tells it.
         *
         * Twelve keys (OK when every one holds):
         *  wave, surge, ghw: the heal in its band as one non-critical log, its cost and its casting time (2500, 1500, 2500);
         *  rip: Riptide's direct heal in its band, five ticks in 15 s of 3000 ms, each in the tick band and none larger than the one before;
         *  glyph: the glyph's seven ticks in 21 000 ms of 3000 ms;
         *  haste: the period the hasted caster's rounding gives (the engine's rule: 3000 times his cast haste rounded to even),
         *    the duration a whole number of those periods closest to 21 000, and that many ticks;
         *  crit: Healing Surge with his crit certain is one critical log at twice its band;
         *  ulSurge: Unleash Life's buff stands after its cast, Healing Surge with it adds the buff's own points to the modifiers'
         *    percent (20, the data's) and its heal lies in that band, and the buff is gone after;
         *  ulRip: Riptide with the buff adds those points to the direct heal's and to the tick's modifier percent, both in band, the
         *    buff gone after;
         *  ulRain: the buff stands after Healing Rain's cast and ticks (its mask misses the heal), and the rain did tick;
         *  noPur: Purification off, Healing Wave in its band at 100 against the wave key's 125 percent, 3000 ms to cast;
         *  stream: A takes the totem's heal, B at 35 yards and C outside the group take none.
         *
         * `healKit`: `kit=<ok|off>,keys=<n>/12,off=<the keys that failed, joined by +, or ->`. OK at `kit=ok,keys=12/12,off=-`. The
         * kit is expected to read OK on the master as on the head (nothing of it is changed by the wave); a key off on the master names
         * a defect. At the world of the wave the heals the head's Healing Rain split touches are Healing Rain's own and are not judged
         * here (1662 judges them).
         */
        class ShamanHealKit : public RestorationProofScenario
        {
        public:
            ShamanHealKit() : RestorationProofScenario("shaman-heal-kit", 1738, "healKit") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kHealingWave, kHealingSurge, kGreaterHealingWave, kRiptide, kUnleashElementsSpell, kHealingStreamTotemSpell, kHealingRainSpell };
            }
            /// No mastery rating: his mastery is the Mastery passive's whole base, where Deep Healing's integer and float readings agree.
            int32 MasteryRating() const override { return 0; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ kHealingStreamTotemSpell, kHealingStream, 52041, kHealingStreamHeal });
                prints.insert(prints.end(), HealKitPrints().begin(), HealKitPrints().end());
                return prints;
            }

            /// A 20 yards ahead and B 35 yards ahead in his group, C 10 yards to his side outside it, each at half health.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                bool const first = StageFriend(p, kFirstYards);
                float const bx = P0.x;
                float const by = P0.y + kSecondYards;
                Load(bx, by);
                Player* second = SpawnPlayer(bx, by, Ground(bx, by, P0.z), PlayerFacing(), CLASS_MAGE);
                m_second = ObjectGuid();
                if (second)
                {
                    second->SetLevel(kFriendLevel);
                    second->InitStatsForLevel(true);
                    second->SetGroup(m_group.get(), 0);
                    second->SetHealth(second->GetMaxHealth() / 2);
                    m_second = second->GetObjectGuid();
                }
                float const x = P0.x + kSideYards;
                float const y = P0.y;
                Load(x, y);
                Player* outsider = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                m_outsider = ObjectGuid();
                if (outsider)
                {
                    outsider->SetLevel(kFriendLevel);
                    outsider->InitStatsForLevel(true);
                    outsider->SetHealth(outsider->GetMaxHealth() / 2);
                    m_outsider = outsider->GetObjectGuid();
                }
                m_staged = first && second && outsider;
                m_rec.Note(std::string("A (20 yards), B (35 yards, in his group) and C (outside it) ") + (m_staged ? "spawned" : "were not all spawned") +
                           "; no mastery rating staged: his mastery " + std::to_string(int64(std::lround(p.GetFloatValue(PLAYER_MASTERY) * 1000.0f))) +
                           " thousandths of a point, his healing power " + std::to_string(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* a = Friend();
                if (atRead)
                {
                    reads["read"] = 1;
                    // the buff after the act that cast Unleash Life; the aura Riptide put on A after the act that cast it
                    if (k == kUlSurgeA || k == kUlRiptideA || k == kUlRainA)
                    {
                        reads["heldNow"] = Holds(p, kUnleashLifeSpell);
                        reads["chargesNow"] = ChargesOfHolder(p, kUnleashLifeSpell);
                    }
                    if (k == kRiptideStep || k == kGlyphStep || k == kHasteStep || k == kUlRiptideB)
                    {
                        SpellAuraHolder* holder = a ? a->Auras().GetSpellAuraHolder(kRiptide, p->GetObjectGuid()) : NULL;
                        Aura const* aura = a ? a->Auras().GetAura(kRiptide, EFFECT_INDEX_1) : NULL;
                        reads["holder"] = holder ? 1 : 0;
                        reads["duration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                        reads["period"] = aura ? int64(aura->GetModifier()->periodictime) : -1;
                        reads["stored"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                    }
                    if (k == kSteps - 1)
                    {
                        Leave(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* b = Second();
                Player* c = Outsider();
                bool const here = m_staged && a && b && c && p->GetGroup() == m_group.get() && a->GetGroup() == m_group.get() &&
                                  b->GetGroup() == m_group.get() && c->GetGroup() == NULL;
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("A, B and C were not staged as wanted");
                    return;
                }
                if (k == kStageStep)
                {
                    ReadStage(st, *p, reads);
                    return;
                }
                // what the act before left: the mana a cast took (read before it is made full again) and the buff
                reads["deficit"] = int64(p->GetMaxPower(POWER_MANA)) - int64(p->GetPower(POWER_MANA));
                reads["tickRead"] = RegenTick(*p);
                reads["combatRead"] = p->IsInCombat() ? 1 : 0;
                reads["held"] = Holds(p, kUnleashLifeSpell);
                a->Auras().RemoveAurasByCasterSpell(kRiptide, p->GetObjectGuid());
                HalveHealth(a);
                HalveHealth(b);
                HalveHealth(c);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case kWaveStep:
                        RealCast(*p, *a, kHealingWave, k, reads);
                        break;
                    case kSurgeStep:
                        RealCast(*p, *a, kHealingSurge, k, reads);
                        break;
                    case kGhwStep:
                        RealCast(*p, *a, kGreaterHealingWave, k, reads);
                        break;
                    case kRiptideStep:
                    case kGlyphStep:
                    case kHasteStep:
                    case kUlRiptideB:
                        RiptideAct(*p, *a, k, reads);
                        break;
                    case kCritStep:
                        p->Auras().RemoveAurasDueToSpell(kGlyphOfRiptide);
                        SetCrit(*p, true);
                        m_rec.Note("the glyph taken off him, his crit made certain");
                        RealCast(*p, *a, kHealingSurge, k, reads);
                        break;
                    case kUlSurgeA:
                    case kUlRiptideA:
                    case kUlRainA:
                        if (k == kUlSurgeA)
                        {
                            SetCrit(*p, false);
                            m_rec.Note("his crit taken off again");
                        }
                        p->Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                        p->Casting().RemoveSpellCooldown(kUnleashLifeSpell, true);
                        p->CastSpell(a, kUnleashLifeSpell, true);
                        m_rec.Note("Unleash Life cast at A, triggered; the buff before it: " + std::string(Kept(st, k, "held") ? "held" : "gone"));
                        break;
                    case kUlSurgeB:
                        RealCast(*p, *a, kHealingSurge, k, reads);
                        break;
                    case kUlRainB:
                    {
                        p->Casting().RemoveSpellCooldown(kHealingRainSpell, true);
                        float const x = a->Where().X();
                        float const y = a->Where().Y();
                        float const z = a->Where().Z();
                        m_rec.Note("Healing Rain cast at A's place, triggered; the buff before it: " + std::string(Kept(st, k, "held") ? "held" : "gone"));
                        p->CastSpell(x, y, z, kHealingRainSpell, true);
                        break;
                    }
                    case kStreamStep:
                    {
                        p->Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                        DropTotem(*p, kHealingStreamTotemSpell);
                        Totem* totem = FirstTotem(*p);
                        reads["totem"] = totem ? 1 : 0;
                        m_rec.Note("the buff as it stood after Healing Rain: " + std::string(Kept(st, k, "held") ? "held" : "gone") + "; " +
                                   TotemText(ReadTotem(totem)));
                        break;
                    }
                    case kNoPurStep:
                        EndTotems(p);
                        p->Auras().RemoveAurasDueToSpell(kPurification);
                        reads["purificationGone"] = Holds(p, kPurification) ? 0 : 1;
                        m_rec.Note(std::string("the totem ended, Purification taken off him: ") + (Kept(st, k, "purificationGone") ? "gone" : "still held"));
                        RealCast(*p, *a, kHealingWave, k, reads);
                        break;
                    default:
                        m_rec.Note("the last cost read");
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "staged") != 1 || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, the three friends, his healing power, his whole mastery, Deep Healing, Purification or the client numbers were not staged as wanted)";
                }
                Player* a = Friend();
                if (!a)
                {
                    return "BUG(staging: the friend A is gone)";
                }
                ObjectGuid const guidA = a->GetObjectGuid();
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;

                keys.push_back(std::make_pair("wave", RealHeal(st, kWaveStep, kHealingWave, guidA, 2500, false, detail)));
                keys.push_back(std::make_pair("surge", RealHeal(st, kSurgeStep, kHealingSurge, guidA, 1500, false, detail)));
                keys.push_back(std::make_pair("ghw", RealHeal(st, kGhwStep, kGreaterHealingWave, guidA, 2500, false, detail)));
                keys.push_back(std::make_pair("rip", RiptideKey(st, kRiptideStep, guidA, 15000, 5, detail, "rip")));
                keys.push_back(std::make_pair("glyph", RiptideKey(st, kGlyphStep, guidA, 21000, 7, detail, "glyph")));
                keys.push_back(std::make_pair("haste", HasteKey(st, guidA, detail)));
                keys.push_back(std::make_pair("crit", RealHeal(st, kCritStep, kHealingSurge, guidA, 1500, true, detail)));

                // Unleash Life's buff: stands after its cast, adds the buff's own points to the modifiers' percent, is spent by the
                // heal it names and not by Healing Rain
                int64 const points = Kept(st, kStageStep, "ulPoints");
                bool const ulHeld = Kept(st, kUlSurgeA, "heldNow") == 1 && Kept(st, kUlRiptideA, "heldNow") == 1 && Kept(st, kUlRainA, "heldNow") == 1;
                bool const surgePct = Kept(st, kUlSurgeB, "pct") == Kept(st, kSurgeStep, "pct") + points;
                bool const surgeBand = RealHeal(st, kUlSurgeB, kHealingSurge, guidA, 1500, false, detail);
                bool const surgeSpent = Kept(st, kUlRiptideA, "held") == 0;
                keys.push_back(std::make_pair("ulSurge", ulHeld && surgePct && surgeBand && surgeSpent));

                bool const ripPct = Kept(st, kUlRiptideB, "pct") == Kept(st, kRiptideStep, "pct") + points &&
                                    Kept(st, kUlRiptideB, "tpct") == Kept(st, kRiptideStep, "tpct") + points;
                bool const ripBand = RiptideBand(st, kUlRiptideB, guidA, Kept(st, kUlRiptideB, "dataPeriod"), 15000, 1, detail, "ulRip");
                bool const ripSpent = Kept(st, kUlRainA, "held") == 0;
                keys.push_back(std::make_pair("ulRip", ripPct && ripBand && ripSpent));

                bool const stands = Kept(st, kStreamStep, "held") == 1;
                std::vector<HealLog> const rain = HealLogsOf(kUlRainB, kHealingRainHeal, guidA);
                keys.push_back(std::make_pair("ulRain", stands && !rain.empty()));
                detail += "; Healing Rain's heals on A in its step " + U(uint32(rain.size())) + ", the buff after it " + (stands ? "held" : "gone");

                // Purification off: the modifiers' percent is 100 against the wave key's 125, the band follows, the cast takes 3000
                bool const purOff = Kept(st, kNoPurStep, "purificationGone") == 1 && Kept(st, kNoPurStep, "pct") == 100 &&
                                 Kept(st, kWaveStep, "pct") == 125 &&
                                 std::llabs(Kept(st, kNoPurStep, "lo") * 5 / 4 - Kept(st, kWaveStep, "lo")) <= 5;
                bool const noPur = purOff && RealHeal(st, kNoPurStep, kHealingWave, guidA, 3000, false, detail);
                keys.push_back(std::make_pair("noPur", noPur));

                // Healing Stream Totem: A in the group within 30 yards of it is healed, B at 35 yards and C outside the group are not
                Player* b = Second();
                Player* c = Outsider();
                uint32 const healedA = uint32(HealsOn(kStreamStep, kHealingStreamHeal, guidA).size());
                uint32 const healedB = b ? uint32(HealsOn(kStreamStep, kHealingStreamHeal, b->GetObjectGuid()).size()) : 99;
                uint32 const healedC = c ? uint32(HealsOn(kStreamStep, kHealingStreamHeal, c->GetObjectGuid()).size()) : 99;
                keys.push_back(std::make_pair("stream", Kept(st, kStreamStep, "totem") == 1 && healedA >= 1 && healedB == 0 && healedC == 0));
                detail += "; the totem's heals in its step: A " + U(healedA) + ", B at 35 yards " + U(healedB) + ", C outside the group " + U(healedC);

                std::string off2;
                uint32 good = 0;
                for (size_t i = 0; i < keys.size(); ++i)
                {
                    if (keys[i].second)
                    {
                        ++good;
                    }
                    else
                    {
                        off2 += (off2.empty() ? "" : "+") + keys[i].first;
                    }
                }
                bool const ok = good == keys.size();
                std::string const line = std::string("kit=") + (ok ? "ok" : "off") + ",keys=" + U(good) + "/" + U(uint32(keys.size())) + ",off=" + (off2.empty() ? "-" : off2);
                return line + (ok ? "(OK: " : "(BUG: ") + "the Restoration heal kit by the client's rule: " + detail + ")";
            }

        private:
            static constexpr uint32 kHealingRainSpell = 73920;
            static constexpr uint32 kHealingRainHeal = 73921;
            static constexpr uint32 kPurification = 16213;
            static constexpr uint32 kDeepHealing = 77226;
            static constexpr uint32 kGlyphOfRiptide = 63273;
            static constexpr uint32 kHasteAura = 44605;
            static constexpr int32 kHastePoints = 4;                   ///< the haste aura's percent, by call
            static constexpr float kFirstYards = 20.0f;
            static constexpr float kSecondYards = 35.0f;
            static constexpr float kSideYards = 10.0f;
            static constexpr uint32 kSteps = 17;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kWaveStep = 1;
            static constexpr uint32 kSurgeStep = 2;
            static constexpr uint32 kGhwStep = 3;
            static constexpr uint32 kRiptideStep = 4;
            static constexpr uint32 kGlyphStep = 5;
            static constexpr uint32 kCritStep = 6;
            static constexpr uint32 kUlSurgeA = 7;
            static constexpr uint32 kUlSurgeB = 8;
            static constexpr uint32 kUlRiptideA = 9;
            static constexpr uint32 kUlRiptideB = 10;
            static constexpr uint32 kUlRainA = 11;
            static constexpr uint32 kUlRainB = 12;
            static constexpr uint32 kStreamStep = 13;
            static constexpr uint32 kNoPurStep = 14;
            static constexpr uint32 kHasteStep = 15;      ///< after every cast-time judge: the haste aura leaves his cast speed a float32 short of 1
            /// How long each step lasts: room for its cast's time and its margin, for Riptide's 15, 21 and 20.2 seconds of ticks, for
            /// Healing Rain's ten seconds.
            static constexpr uint32 kStepMs[kSteps] = { 1500, 3200, 2500, 3200, 16500, 22500, 2500, 1500, 2500, 1500, 3600, 1500, 5000, 4500, 3700, 22000, 1000 };

            bool m_staged = false;
            ObjectGuid m_second;        ///< B, 35 yards ahead, in his group
            ObjectGuid m_outsider;      ///< C, outside his group

            Player* Second() const { return m_second ? sPlayerRegistry.Find(m_second) : NULL; }
            Player* Outsider() const { return m_outsider ? sPlayerRegistry.Find(m_outsider) : NULL; }

            /// B's group left, then his and A's.
            void Leave(Player* p)
            {
                if (Player* b = Second())
                {
                    b->SetGroup(NULL);
                }
                LeaveTheGroup(p);
            }

            /// The mana one call of Player::Regenerate gives him: his regeneration modifier of his combat state (the update field the
            /// call reads) times the mana rate times 2, truncated; 0 under a natural-regeneration stop.
            static int64 RegenTick(Player& p)
            {
                if (p.Auras().HasAuraType(SPELL_AURA_STOP_NATURAL_MANA_REGEN))
                {
                    return 0;
                }
                float const flat = p.GetFloatValue(p.IsInCombat() ? UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER : UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER);
                return int64(uint32(flat * sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_MANA) * 2.0f));
            }

            /// The slack, in points, a heal of about `value` is allowed past its band's ends: 3 and a third of a percent.
            static int64 Slack(int64 value)
            {
                return 3 + value / 300;
            }

            /// Whether `amount` lies in [lo, hi] with the slack; a band of 0 holds nothing.
            static bool InBandOf(int64 amount, int64 lo, int64 hi)
            {
                return lo > 0 && hi >= lo && amount + Slack(lo) >= lo && amount <= hi + Slack(hi);
            }

            /// Keeps in `reads` the client numbers the kit's bands are built from, and whether they are as wanted (`ok`): his healing
            /// power, his whole mastery, Deep Healing's stored amount, Purification and Tidal Focus held, the data's numbers.
            void ReadStage(St const& /*st*/, Player& p, std::map<std::string, int64>& reads)
            {
                SpellEntry const* deep = sSpellStore.LookupEntry(kDeepHealing);
                SpellEffectEntry const* deepEffect = deep ? deep->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                SpellEntry const* unleash = sSpellStore.LookupEntry(kUnleashLifeSpell);
                SpellEffectEntry const* unleashEffect = unleash ? unleash->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                SpellEntry const* purification = sSpellStore.LookupEntry(kPurification);
                SpellEffectEntry const* flat = purification ? purification->GetSpellEffect(EFFECT_INDEX_2) : NULL;
                float const mastery = p.GetFloatValue(PLAYER_MASTERY);
                reads["power"] = int64(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE));
                reads["mastery"] = int64(std::lround(mastery * 1000.0f));
                reads["deepStored"] = AmountOf(&p, kDeepHealing, EFFECT_INDEX_0);
                reads["deepCoefficient"] = deepEffect ? int64(std::lround(deepEffect->EffectBonusCoefficient * 1000.0f)) : -1;
                reads["ulPoints"] = unleashEffect ? int64(unleashEffect->EffectBasePoints) : -1;
                reads["flat"] = flat ? int64(flat->EffectBasePoints) : 0;
                reads["purification"] = Holds(&p, kPurification);
                reads["deep"] = Holds(&p, kDeepHealing);
                reads["createMana"] = int64(p.GetCreateMana());
                bool const whole = mastery > 0.0f && reads["mastery"] % 1000 == 0;
                // Deep Healing's stored amount is three times his whole points: the integer and the float readings agree
                bool const agree = whole && deepEffect && reads["deepStored"] == int64(std::lround(deepEffect->EffectBonusCoefficient * mastery));
                reads["ok"] = reads["power"] >= kSpellPower * 9 / 10 && agree && reads["purification"] == 1 && reads["deep"] == 1 &&
                              reads["ulPoints"] > 0 && reads["flat"] < 0 && reads["createMana"] > 0 ? 1 : 0;
                m_rec.Note("his healing power " + std::to_string(Kept0(reads, "power")) + ", his mastery " + std::to_string(Kept0(reads, "mastery")) +
                           " thousandths of a point (whole: " + (whole ? "yes" : "no") + "), Deep Healing's coefficient " + std::to_string(Kept0(reads, "deepCoefficient")) +
                           " thousandths and stored amount " + std::to_string(Kept0(reads, "deepStored")) + " (the integer and the float readings agree: " +
                           (agree ? "yes" : "no") + "), Unleash Life's own points " + std::to_string(Kept0(reads, "ulPoints")) + ", Purification's flat " +
                           std::to_string(Kept0(reads, "flat")) + ", his base mana " + std::to_string(Kept0(reads, "createMana")));
            }

            /// What `reads` holds under `name`; 0 for none.
            static int64 Kept0(std::map<std::string, int64> const& reads, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = reads.find(name);
                return i == reads.end() ? 0 : i->second;
            }

            /// Keeps in `reads` the band of a heal of `spell`'s effect `eff` on `target` as the engine's rule for a scaled effect gives
            /// it from the client data in the act, under `lo` and `hi` (`prefix` before them) with the modifiers' percent as `<prefix>pct`:
            /// the scaled value and its roll, the spell power term, his healing-done percents, Deep Healing's term at the target's
            /// health, the modifiers of kind `op`. `missingAfter`, when it is 0 or more, is the share of health the target lacks at the
            /// moment of the apply that follows the cast's direct heal: the low edge takes Deep Healing's term at it.
            void KeepBand(std::map<std::string, int64>& reads, Player& p, Unit& target, uint32 spell, SpellEffectIndex eff, SpellModOp op,
                          char const* prefix, float missingAfter)
            {
                std::string const key = prefix;
                reads[key + "lo"] = 0;
                reads[key + "hi"] = 0;
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(eff) : NULL;
                SpellEntry const* deep = sSpellStore.LookupEntry(kDeepHealing);
                SpellEffectEntry const* deepEffect = deep ? deep->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                if (!scaling || !effect || !deepEffect || int32(scaling->Class) <= 0 || scaling->Coefficient[eff] == 0.0f)
                {
                    m_rec.Note("the heal's scaling, effect or Deep Healing are not in the data");
                    return;
                }
                uint32 const level = effect->Effect == SPELL_EFFECT_APPLY_AURA ? target.getLevel() : p.getLevel();
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry((uint32(scaling->Class) - 1) * GT_MAX_LEVEL + level - 1);
                // the cast-time and nerf rules of the engine's scaling do not reach level 85
                if (!gt || uint32(scaling->CastTimeMaxLevel) > level || uint32(scaling->NerfMaxLevel) > level)
                {
                    m_rec.Note("the table row or a level rule of the heal's scaling is not as wanted");
                    return;
                }
                float const scale = gt->value;
                // an aura's scaled base (a tick of Riptide) is the nearest whole number, a heal's its integer part
                // (CW16)
                int32 const scaled = effect->Effect == SPELL_EFFECT_APPLY_AURA ? int32(std::round(scaling->Coefficient[eff] * scale))
                                                                               : int32(scaling->Coefficient[eff] * scale);
                int32 const roll = int32(scaling->Coefficient[eff] * scale * scaling->Variance[eff]);
                int32 const power = p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                int32 const share = int32(float(power) * effect->EffectBonusCoefficient);
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float const maxHealth = float(target.GetMaxHealth());
                float const missing = maxHealth > 0.0f ? std::max(0.0f, 1.0f - float(target.GetHealth()) / maxHealth) : 0.0f;
                float const missingLow = missingAfter >= 0.0f ? std::min(missing, missingAfter) : missing;
                float const deepAmount = deepEffect->EffectBonusCoefficient * p.GetFloatValue(PLAYER_MASTERY);
                float const deepHigh = (100.0f + deepAmount * missing) / 100.0f;
                float const deepLow = (100.0f + deepAmount * missingLow) / 100.0f;
                float const pct = float(ModifiedPercent(p, spell, op));
                int32 const baseLow = scaled + (-roll) / 2;
                int32 const baseHigh = scaled + roll / 2;
                float lo = float(baseLow + share) * (done * deepLow);
                float hi = float(baseHigh + share) * (done * deepHigh);
                lo += lo * (pct - 100.0f) / 100.0f;
                hi += hi * (pct - 100.0f) / 100.0f;
                reads[key + "lo"] = int64(lo);
                reads[key + "hi"] = int64(hi);
                reads[key + "pct"] = int64(pct);
                reads[key + "scaled"] = scaled;
                reads[key + "roll"] = roll;
                reads[key + "share"] = share;
                reads[key + "deep"] = int64(std::lround(deepHigh * 1000.0f));
                m_rec.Note("spell " + U(spell) + " effect " + U(uint32(eff)) + ": scaled " + std::to_string(scaled) + " roll " + std::to_string(roll) +
                           " spell power term " + std::to_string(share) + " (his healing power " + std::to_string(power) + ", coefficient " +
                           std::to_string(int64(std::lround(effect->EffectBonusCoefficient * 1000.0f))) + " thousandths), done percents " +
                           std::to_string(int64(std::lround(done * 1000.0f))) + " thousandths, Deep Healing " + std::to_string(int64(std::lround(deepHigh * 1000.0f))) +
                           " thousandths at the target's " + std::to_string(target.GetHealth()) + " of " + std::to_string(target.GetMaxHealth()) + ", modifiers " +
                           std::to_string(int64(pct)) + " percent; the band " + std::to_string(reads[key + "lo"]) + " to " + std::to_string(reads[key + "hi"]));
            }

            /// Keeps in `reads` what a cast of `spell` should cost him (`costWant`: the spell's percent of his base mana through his
            /// cost modifiers) and take to cast (`castWant`: the SpellScaling cast time at his level plus Purification's flat on Healing
            /// Wave and Greater Healing Wave, times his cast speed).
            void KeepCostAndTime(std::map<std::string, int64>& reads, Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!info)
                {
                    return;
                }
                int32 cost = int32(info->GetManaCostPercentage() * p.GetCreateMana() / 100);
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_COST, cost);
                }
                reads["costWant"] = cost;
                // the cost with no Tidal Focus (the stage's one cost modifier, -2 percent): the judge refuses it
                reads["costNoTidal"] = int64(info->GetManaCostPercentage() * p.GetCreateMana() / 100);
                reads["costPct"] = int64(info->GetManaCostPercentage());
                int64 time = scaling && p.getLevel() >= uint32(scaling->CastTimeMaxLevel) ? int64(scaling->CastTimeMax) : int64(GetSpellCastTime(info));
                if (p.Auras().HasAura(kPurification) && (spell == kHealingWave || spell == kGreaterHealingWave))
                {
                    SpellEntry const* purification = sSpellStore.LookupEntry(kPurification);
                    SpellEffectEntry const* flat = purification ? purification->GetSpellEffect(EFFECT_INDEX_2) : NULL;
                    time += flat ? int64(flat->EffectBasePoints) : 0;
                }
                reads["castWant"] = int64(float(std::max<int64>(time, 0)) * p.GetFloatValue(UNIT_MOD_CAST_SPEED));
            }

            /// A heal of `spell` at `target` cast as the cast handler makes it, his mana full and its cooldown off: its band, its cost
            /// and its casting time kept first.
            void RealCast(Player& p, Player& target, uint32 spell, uint32 k, std::map<std::string, int64>& reads)
            {
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                p.Casting().RemoveSpellCooldown(spell, true);
                reads["tickCast"] = RegenTick(p);
                reads["combatCast"] = p.IsInCombat() ? 1 : 0;
                KeepBand(reads, p, target, spell, EFFECT_INDEX_0, SPELLMOD_DAMAGE, "", -1.0f);
                KeepCostAndTime(reads, p, spell);
                reads["cast"] = int64(CastAsHandler(&p, spell, &target, uint8(k + 1)));
                m_rec.Note("his " + U(spell) + " at A, cast as the handler makes it: cast " + std::to_string(reads["cast"]) + "; the cost to come " +
                           std::to_string(reads["costWant"]) + " (" + std::to_string(reads["costPct"]) + " percent of his base mana), the casting time to come " +
                           std::to_string(reads["castWant"]));
            }

            /// Riptide at A, triggered, with the band of its direct heal and of its tick kept first; the haste and the glyph put on as
            /// the step wants.
            void RiptideAct(Player& p, Player& target, uint32 k, std::map<std::string, int64>& reads)
            {
                // a heal over time sends no log for a tick that finds its target at full health (SpellAuras.cpp), so the ticks the step
                // counts must all find room: A starts these acts at a fifth of his health, before the bands read it
                target.SetHealth(target.GetMaxHealth() / 5);
                m_rec.Note("A set to a fifth of his health for the ticks the step counts: " + std::to_string(int64(target.GetHealth())) + " of " + std::to_string(int64(target.GetMaxHealth())));
                if (k == kGlyphStep || k == kHasteStep)
                {
                    PutAura(&p, kGlyphOfRiptide, &p);
                    reads["glyph"] = Holds(&p, kGlyphOfRiptide);
                    m_rec.Note(std::string("Glyph of Riptide put on him by call: ") + (reads["glyph"] ? "held" : "not held"));
                }
                if (k == kHasteStep)
                {
                    int32 points = kHastePoints;
                    p.CastCustomSpell(&p, kHasteAura, &points, NULL, NULL, true);
                    reads["haste"] = Holds(&p, kHasteAura);
                    reads["glyphHeld"] = Holds(&p, kGlyphOfRiptide);
                    m_rec.Note(std::string("a haste aura (44605) put on him at ") + std::to_string(kHastePoints) + ": " + (reads["haste"] ? "held" : "not held") +
                               ", his cast haste " + std::to_string(int64(std::lround(p.GetFloatValue(UNIT_MOD_CAST_HASTE) * 100000.0f))) + " hundred-thousandths");
                }
                p.Casting().RemoveSpellCooldown(kRiptide, true);
                KeepBand(reads, p, target, kRiptide, EFFECT_INDEX_0, SPELLMOD_DAMAGE, "", -1.0f);
                // each tick takes Deep Healing at the friend's health at that tick, which the direct heal and the ticks before it
                // raise: the first read gives the tick band's high edge (the act's health), the band's highs give the highest health
                // the step's last tick can meet, and the second read takes the low edge from it
                SpellEntry const* info = sSpellStore.LookupEntry(kRiptide);
                SpellEffectEntry const* periodic = info ? info->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                KeepBand(reads, p, target, kRiptide, EFFECT_INDEX_1, SPELLMOD_DOT, "t", -1.0f);
                {
                    double const period = periodic ? double(periodic->EffectAuraPeriod) * double(p.GetFloatValue(UNIT_MOD_CAST_HASTE)) : 0.0;
                    double const unhasted = info ? double(GetSpellDuration(info)) * double(ModifiedPercent(p, kRiptide, SPELLMOD_DURATION)) / 100.0 : 0.0;
                    int64 const periods = period > 0.0 ? int64(std::nearbyint(unhasted / std::nearbyint(period))) : 0;
                    int64 const ticksToCome = k == kUlRiptideB ? 1 : std::max<int64>(periods, 1);
                    float const maxHealth = float(target.GetMaxHealth());
                    // out of combat the friend also regains 1.5% of his maximum health at each
                    // Player::RegenerateHealth call, one every REGEN_TIME_FULL (PlayerRegen.cpp): at most one per
                    // 2 s to the last tick, and one more for the timer's phase
                    int64 const lastTickMs = ticksToCome * int64(std::nearbyint(period));
                    float const regenCalls = float(lastTickMs / REGEN_TIME_FULL + 1);
                    float const regen = target.IsInCombat() ? 0.0f : float(uint32(0.015f * maxHealth));
                    reads["regen"] = int64(regenCalls * regen);
                    float const meets = float(target.GetHealth()) + float(reads["hi"]) +
                                        float(ticksToCome - 1) * float(reads["thi"]) + regenCalls * regen;
                    float const missingAfter = maxHealth > 0.0f ? std::max(0.0f, 1.0f - meets / maxHealth) : 0.0f;
                    KeepBand(reads, p, target, kRiptide, EFFECT_INDEX_1, SPELLMOD_DOT, "t", missingAfter);
                }
                reads["dataPeriod"] = periodic ? int64(periodic->EffectAuraPeriod) : -1;
                reads["dataDuration"] = info ? int64(GetSpellDuration(info)) : -1;
                reads["durationPct"] = ModifiedPercent(p, kRiptide, SPELLMOD_DURATION);
                reads["castHaste"] = int64(std::lround(p.GetFloatValue(UNIT_MOD_CAST_HASTE) * 1000000.0f));
                m_rec.Note("Riptide at A, triggered: the data's period " + std::to_string(reads["dataPeriod"]) + " and duration " + std::to_string(reads["dataDuration"]) +
                           ", the duration modifiers' percent " + std::to_string(reads["durationPct"]) + ", the tick band's regeneration " +
                           std::to_string(reads["regen"]));
                p.CastSpell(&target, kRiptide, true);
            }

            /// The non-critical heal logs of `spell` on A in step k's windows, as one log.
            /// `amount` of those that crit and those that did not are counted apart.
            struct Landed
            {
                uint32 plain = 0;
                uint32 crits = 0;
                int64 first = 0;
                bool firstCrit = false;
            };

            Landed LandedOf(uint32 k, uint32 spell, ObjectGuid const& target) const
            {
                Landed out;
                std::vector<HealLog> const logs = HealLogsOf(k, spell, target);
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    if (i == 0)
                    {
                        out.first = int64(logs[i].heal);
                        out.firstCrit = logs[i].crit;
                    }
                    (logs[i].crit ? out.crits : out.plain) += 1;
                }
                return out;
            }

            /// Key of a real cast: one log of `spell` on A in step k, in its band (twice it for `crit`, and critical; plain otherwise), the
            /// casting time the start packet tells equal to `castTime`, the cost the next act read (see the cost rule above). `detail` takes the
            /// numbers.
            bool RealHeal(St const& st, uint32 k, uint32 spell, ObjectGuid const& target, int64 castTime, bool crit, std::string& detail) const
            {
                Landed const heal = LandedOf(k, spell, target);
                int64 const lo = Kept(st, k, "lo") * (crit ? 2 : 1);
                int64 const hi = Kept(st, k, "hi") * (crit ? 2 : 1);
                bool const one = heal.plain + heal.crits == 1 && heal.firstCrit == crit;
                bool const inBand = one && InBandOf(heal.first, lo, hi);
                CastPath const path = CastPathOf(k);
                int64 const wantTime = Kept(st, k, "castWant");
                bool const timeOk = path.start == spell && path.go == spell && int64(path.castTime) == castTime && wantTime == castTime;
                int64 const want = Kept(st, k, "costWant");
                int64 const fall = Kept(st, k + 1, "deficit");
                int64 const tick = Kept(st, k, "tickCast");
                int64 const noTidal = Kept(st, k, "costNoTidal");
                // the regeneration the next act reads past: n calls of Player::Regenerate (a tick each, no fraction carried between
                // calls) may have returned mana since the cost was paid; the smallest n of 0 to 2 that makes fall + n x tick the cost
                // within 2 points is taken, and that cost must be told apart from the cost with no Tidal Focus
                int64 n = -1;
                for (int64 i = 0; i <= 2 && n < 0; ++i)
                {
                    if (std::llabs(fall + i * tick - want) <= 2)
                    {
                        n = i;
                    }
                }
                int64 const took = n >= 0 ? fall + n * tick : fall;
                bool const sameState = Kept(st, k, "combatCast") == Kept(st, k + 1, "combatRead") && tick == Kept(st, k + 1, "tickRead");
                bool const costOk = want > 0 && fall >= 0 && n >= 0 && sameState && std::llabs(took - noTidal) > 2;
                bool const ok = inBand && timeOk && (crit || costOk);
                detail += std::string(detail.empty() ? "" : "; ") + U(spell) + (crit ? " (crit)" : "") + ": " + (one ? std::to_string(heal.first) : std::string("no single log")) +
                          " against " + std::to_string(lo) + " to " + std::to_string(hi) + ", told " + std::to_string(path.castTime) + " ms (wanted " + std::to_string(castTime) +
                          ", the rule's " + std::to_string(wantTime) + "), the cost: a fall of " + std::to_string(fall) + " and " + std::to_string(n) + " regeneration ticks of " + std::to_string(tick) +
                          " make " + std::to_string(took) + " (wanted " + std::to_string(want) + ", " + std::to_string(Kept(st, k, "costPct")) +
                          " percent of his base mana; with no Tidal Focus it would be " + std::to_string(noTidal) + ")";
                return ok;
            }

            /// The periodic heal logs of Riptide on `target` in step k's windows: each tick's amount.
            std::vector<int64> TicksOf(uint32 k, ObjectGuid const& target) const
            {
                std::vector<int64> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        Trace::PeriodicAuraLog log;
                        if (logs[i]->payload.empty() || !Trace::ReadPeriodicAuraLog(&logs[i]->payload[0], logs[i]->payload.size(), log) ||
                            log.spell != kRiptide || log.target != target.GetRawValue())
                        {
                            continue;
                        }
                        for (size_t e = 0; e < log.entries.size(); ++e)
                        {
                            if (log.entries[e].aura == uint32(SPELL_AURA_PERIODIC_HEAL))
                            {
                                amounts.push_back(int64(log.entries[e].amount));
                            }
                        }
                    }
                }
                return amounts;
            }

            /// Riptide's direct heal on A in step k in its band, and its ticks (`ticks` of them, each in the tick band, none larger than the one before) with
            /// the aura read at the step's read: a period of `period` ms and a duration of `duration` ms.
            bool RiptideBand(St const& st, uint32 k, ObjectGuid const& target, int64 period, int64 duration, uint32 ticks, std::string& detail, char const* name) const
            {
                Landed const heal = LandedOf(k, kRiptide, target);
                std::vector<int64> const tick = TicksOf(k, target);
                bool const direct = heal.plain + heal.crits == 1 && !heal.firstCrit && InBandOf(heal.first, Kept(st, k, "lo"), Kept(st, k, "hi"));
                bool falling = !tick.empty();
                bool inBand = !tick.empty();
                std::string amounts;
                for (size_t i = 0; i < tick.size(); ++i)
                {
                    falling = falling && (i == 0 || tick[i] <= tick[i - 1]);
                    inBand = inBand && InBandOf(tick[i], Kept(st, k, "tlo"), Kept(st, k, "thi"));
                    amounts += (amounts.empty() ? "" : "+") + std::to_string(tick[i]);
                }
                bool const aura = Kept(st, k, "holder") == 1 && Kept(st, k, "period") == period && Kept(st, k, "duration") == duration;
                bool const count = uint32(tick.size()) == ticks;
                detail += std::string(detail.empty() ? "" : "; ") + name + ": the direct heal " + std::to_string(heal.first) + " against " + std::to_string(Kept(st, k, "lo")) + " to " +
                          std::to_string(Kept(st, k, "hi")) + ", " + U(uint32(tick.size())) + " ticks (" + U(ticks) + " wanted) " + (amounts.empty() ? std::string("none") : amounts) +
                          " against " + std::to_string(Kept(st, k, "tlo")) + " to " + std::to_string(Kept(st, k, "thi")) + ", the aura's period " + std::to_string(Kept(st, k, "period")) +
                          " and duration " + std::to_string(Kept(st, k, "duration")) + " (wanted " + std::to_string(period) + " and " + std::to_string(duration) + ")";
                return direct && falling && inBand && aura && count;
            }

            /// Key of Riptide at its plain and its glyphed duration: the data's duration times the modifiers' percent is the wanted
            /// `duration`, and its ticks the duration over the data's period.
            bool RiptideKey(St const& st, uint32 k, ObjectGuid const& target, int64 duration, uint32 ticks, std::string& detail, char const* name) const
            {
                bool const rule = Kept(st, k, "dataDuration") * Kept(st, k, "durationPct") / 100 == duration && duration == int64(ticks) * Kept(st, k, "dataPeriod");
                return RiptideBand(st, k, target, Kept(st, k, "dataPeriod"), duration, ticks, detail, name) && rule;
            }

            /// Key of Riptide under haste: the period is 3000 times his cast haste rounded to even, the duration is that many whole
            /// periods nearest the unhasted 21 000 (the engine's rule for a hasted heal over time), and the ticks are the periods.
            bool HasteKey(St const& st, ObjectGuid const& target, std::string& detail) const
            {
                double const haste = double(Kept(st, kHasteStep, "castHaste")) / 1000000.0;
                int64 const unhasted = Kept(st, kHasteStep, "dataDuration") * Kept(st, kHasteStep, "durationPct") / 100;
                int64 const period = int64(std::nearbyint(double(Kept(st, kHasteStep, "dataPeriod")) * haste));
                int64 const periods = period > 0 ? int64(std::nearbyint(double(unhasted) / double(period))) : 0;
                bool const hasted = Kept(st, kHasteStep, "haste") == 1 && haste > 0.9 && haste < 0.995 && Kept(st, kHasteStep, "glyphHeld") == 1;
                bool const band = RiptideBand(st, kHasteStep, target, period, period * periods, uint32(periods), detail, "haste");
                bool const rule = unhasted == 21000 && period > 0 && period < Kept(st, kHasteStep, "dataPeriod") && periods >= 7;
                detail += "; haste: his cast haste " + std::to_string(int64(std::lround(haste * 100000.0))) + " hundred-thousandths, the period " + std::to_string(period) + " and " +
                          std::to_string(periods) + " periods of the unhasted " + std::to_string(unhasted) + " (the capture's 2886 ms and 20 202 ms are one caster's own haste)";
                return hasted && band && rule;
            }
        };

    }

    void RegisterShamanHealKitScenarios(Runner& r)
    {
        r.Register(new ShamanHealKit());
    }
}
