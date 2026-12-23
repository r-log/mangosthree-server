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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinHealKit.cpp
 * @brief The scenario of the paladin's heals (2043): Flash of Light, Holy Light and Divine Light against the client
 * data, and Divine Plea with its glyph.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2043 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Flash of Light (19750), Holy Light (635), Divine Light (82326), Divine Plea (54428),
        /// Glyph of Divine Plea (63223) and the crit aura (23434), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HealKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 19750: 26 fields, fnv aa15475e
{ 19750, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectBonusCoefficient", 1063054737 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82326: 26 fields, fnv 6570111f
{ 82326, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1066636673 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54428: 72 fields, fnv b7571dee
{ 54428, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 21 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 281478197936128 }, { "eff1.EffectSpellClassMask.Flags2", 280064 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 63223: 26 fields, fnv 0e422225
{ 63223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The scaled base of effect `eff` of `spellId` for a caster of `level`, as UnitCombat::CalculateSpellDamage
        /// reckons it: the class table's value with the cast-time and the nerf factors, times the effect's coefficient
        /// (a heal effect keeps the integer part), and the half range of its roll (the base runs from `mid - half` to
        /// `mid + half`).
        struct ScaledBase
        {
            bool ok = false;
            int32 mid = 0;
            int32 half = 0;
            float coefficient = 0.0f;       ///< the effect's spell power coefficient
        };

        ScaledBase ScaledBaseOf(uint32 spellId, SpellEffectIndex eff, uint32 level)
        {
            ScaledBase out;
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            SpellScalingEntry const* scaling = spell ? spell->GetSpellScaling() : NULL;
            SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(eff) : NULL;
            if (!scaling || !effect || !scaling->IsScalableEffect(eff))
            {
                return out;
            }
            uint32 const classRow = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : uint32(scaling->Class - 1);
            GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(classRow * GT_MAX_LEVEL + level - 1);
            if (!gt)
            {
                return out;
            }
            float scale = gt->value;
            if (uint32(scaling->CastTimeMax) > 0 && uint32(scaling->CastTimeMaxLevel) > level)
            {
                scale *= float(scaling->CastTimeMin + float(level - 1) * (scaling->CastTimeMax - scaling->CastTimeMin) /
                               (scaling->CastTimeMaxLevel - 1)) / float(scaling->CastTimeMax);
            }
            if (uint32(scaling->NerfMaxLevel) > level)
            {
                scale *= (1.0f - scaling->NerfFactor) * (level - 1) / (scaling->NerfMaxLevel - 1) + scaling->NerfFactor;
            }
            out.mid = int32(scaling->Coefficient[eff] * scale);
            out.half = int32(scaling->Coefficient[eff] * scale * scaling->Variance[eff]) / 2;
            out.coefficient = effect->EffectBonusCoefficient;
            out.ok = true;
            return out;
        }

        /**
         * S2043 `paladin-heal-kit`: a level 85 human paladin with no talents and no gear at 3000 spell power, taught
         * Flash of Light (19750), Holy Light (635), Divine Light (82326) and Divine Plea (54428), his spell crit taken
         * to none (the crit aura 23434 at -100), a friend (a level 85 mage in his group) and the Camel three yards
         * ahead, he held in combat with it (his mana still regenerates there, a tick every 2 s: Player::RegenerateAll
         * and Regenerate, which is why no cost is read from his mana after the cast). Seven steps, each acting at its
         * start with his mana full unless it says, the friend at half his health and the cast made at him as the cast
         * handler makes it (CastAsHandler):
         *  - 0, 1 and 2 (4 s each): Flash of Light, Holy Light and Divine Light: the heal, the cast time (the
         *    SMSG_SPELL_START's) and the mana the cast cost: his mana at the act (full, kept as `manaBefore`) less the
         *    first SMSG_POWER_UPDATE of his mana below it in the step's windows, which is the cast's own power taken
         *    (Spell::TakePower); a regeneration tick only adds to his mana, up to the full bar, so one before the
         *    cost leaves the bar full (no update below it) and one after it comes later in the trace and is never
         *    read (the earlier read, his mana at the next step's start, took the tick that follows Flash of Light's
         *    1.5 s cast, +468, and read 6792 for 7260);
         *  - 3: Divine Plea at himself, his mana at 10 percent of its maximum: its three ticks of mana, one every 3 s
         *    for 9 s (read from the periodic logs over steps 3 to 5);
         *  - 4: Flash of Light at the friend under Divine Plea: the heal at the percent the spell modifiers of 19750
         *    make of 100 (the aura's -50 on healing spells);
         *  - 5: nothing (Divine Plea's last ticks);
         *  - 6 (9.5 s): the aura taken off him, Glyph of Divine Plea (63223) put on him by call, his mana at 10
         *    percent, Divine Plea cast again: its ticks of mana.
         * A heal is the scaled value of its effect at level 85 (the class 2 table's value times the coefficient of
         * 19750 7.119, of 635 4.274, of 82326 11.397, with the roll the effect's variance gives: `mid - half` to `mid
         * + half`), plus his spell power times the effect's coefficient (0.863, 0.432, 1.153), times his healing-done
         * percents and the percent the spell modifiers of the spell make of 100, read in the act from the client data;
         * a heal is judged in that band with a slack of 1.5 percent and 4 points. The cost is the spell's percent of
         * his base mana (31, 12 and 35: 19750, 635 and 82326's data), to the whole point with a slack of 1 percent of
         * the mana. Divine Plea's tick restores 4 percent of his maximum mana (54428's first effect, three ticks: 12
         * percent over 9 s), 6 with the glyph (63223 adds 2 to the effect: 18 percent over 9 s).
         *
         * `healKit`: `heal=<yes|no>/<..>/<..>,cast=<ms>/<ms>/<ms>,cost=<yes|no>/<..>/<..>,plea=<the percents of his
         * maximum mana of the three ticks>,under=<the modifiers' percent>,glyph=<the percents of the glyph's ticks>`.
         * OK at `heal=yes/yes/yes,cast=1500/3000/3000,cost=yes/yes/yes,plea=4/4/4,under=50,glyph=6/6/6` on both trees:
         * the heals are the data's (generic), Divine Plea is its generic modifiers and ticks, with the glyph's flat 2.
         */
        class PaladinHealKit : public PaladinProofScenario
        {
        public:
            PaladinHealKit() : PaladinProofScenario("paladin-heal-kit", 2043, "healKit") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kFlashOfLight, kHolyLight, kDivineLight, kDivinePlea };
            }

            /// His heals are declared.
            bool Heals() const override { return true; }

            int32 SpellPower() const override { return kSpellPower; }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held") + "; his healing power " +
                           std::to_string(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY)));
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(StepMs(k)));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HealKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                HoldInCombat(*p, *camel);
                if (k <= kDivineLightStep || k == kUnderPleaStep)
                {
                    uint32 const spell = k == kUnderPleaStep ? kFlashOfLight : kHeals[k];
                    ReadyAgain(*p, spell);
                    SetMana(*p, p->GetMaxPower(POWER_MANA));
                    mate->SetHealth(mate->GetMaxHealth() / 2);
                    KeepTerms(*p, spell, reads);
                    reads["manaBefore"] = int64(p->GetPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, spell, mate, uint8(k + 1)));
                }
                else if (k == kPleaStep || k == kGlyphStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kDivinePlea);
                    p->Auras().RemoveAurasDueToSpell(kGlyphOfDivinePlea);
                    if (k == kGlyphStep)
                    {
                        PutAura(p, kGlyphOfDivinePlea, p);
                    }
                    ReadyAgain(*p, kDivinePlea);
                    SetMana(*p, p->GetMaxPower(POWER_MANA) / 10);
                    reads["maxMana"] = int64(p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kDivinePlea, p, uint8(k + 1)));
                    reads["held"] = p->Auras().HasAura(kDivinePlea) ? 1 : 0;
                }
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(Kept(st, k, "cast")) + " (the spell's id), his "
                           "mana " + U(p->GetPower(POWER_MANA)) + " of " + U(p->GetMaxPower(POWER_MANA)));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(his friend was not staged)";
                }
                uint32 const casts[] = { kFlashOfLight, kHolyLight, kDivineLight, kDivinePlea, kFlashOfLight, 0,
                                         kDivinePlea };
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (casts[k] && Kept(st, k, "cast") != int64(casts[k]))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook)";
                    }
                    if (k <= kDivineLightStep && Kept(st, k, "term") != 1)
                    {
                        return "INVALID(the data did not hold the scaled value of step " + U(k) + ")";
                    }
                }
                if (Kept(st, kPleaStep, "held") != 1 || Kept(st, kGlyphStep, "held") != 1)
                {
                    return "INVALID(Divine Plea's holder did not stand after a cast)";
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());
                bool heals[kDivineLightStep + 1];
                int64 casts3[kDivineLightStep + 1];
                bool costs[kDivineLightStep + 1];
                bool all = true;
                std::string amounts;
                std::string paids;
                for (uint32 k = 0; k <= kDivineLightStep; ++k)
                {
                    std::vector<Heal> found = HealsOf(logs, k);
                    heals[k] = found.size() == 1 && found[0].crit == false && InBand(st, k, found[0].amount);
                    casts3[k] = CastPathOf(k).castTime;
                    int64 const wantedCost = Kept(st, k, "base") * kCostPercent[k] / 100;
                    int64 const slack = Kept(st, k, "base") / 100;
                    int64 const paid = PaidIn(st.player.GetRawValue(), k, Kept(st, k, "manaBefore"));
                    costs[k] = paid >= 0 && std::llabs(paid - wantedCost) <= slack;
                    all = all && heals[k] && costs[k] && casts3[k] == int64(kCastMs[k]);
                    amounts += (amounts.empty() ? "" : "/") +
                               (found.empty() ? std::string("none") : std::to_string(found[0].amount));
                    paids += (paids.empty() ? "" : "/") + std::to_string(paid);
                }
                std::vector<Heal> const under = HealsOf(logs, kUnderPleaStep);
                bool const underOk = under.size() == 1 && !under[0].crit &&
                                     InBand(st, kUnderPleaStep, under[0].amount) &&
                                     Kept(st, kUnderPleaStep, "mod") == 50;
                std::vector<int64> plea = PleaPercents(logs, st, kPleaStep, kUnderPleaStep + 1);
                std::vector<int64> glyph = PleaPercents(logs, st, kGlyphStep, kGlyphStep);
                bool const pleaOk = plea == std::vector<int64>({ 4, 4, 4 });
                bool const glyphOk = glyph == std::vector<int64>({ 6, 6, 6 });
                std::string const value =
                    "heal=" + std::string(Word(heals[0])) + "/" + Word(heals[1]) + "/" + Word(heals[2]) + ",cast=" +
                    std::to_string(casts3[0]) + "/" + std::to_string(casts3[1]) + "/" + std::to_string(casts3[2]) +
                    ",cost=" + Word(costs[0]) + "/" + Word(costs[1]) + "/" + Word(costs[2]) + ",plea=" + Slashed(plea) +
                    ",under=" + std::to_string(Kept(st, kUnderPleaStep, "mod")) + ",glyph=" + Slashed(glyph);
                bool const ok = all && underOk && pleaOk && glyphOk;
                std::string const detail =
                    "Flash of Light, Holy Light and Divine Light healed the friend once each in the band of the data's "
                    "scaled value and 3000 spell power times the coefficient (the heals " + amounts + "), at the cast "
                    "times and the mana the data names (the costs paid " + paids + "); Divine Plea restored its percent of his maximum mana in each "
                    "of its three ticks, 4 and 6 with the glyph, and cut a Flash of Light cast under it to the percent "
                    "the modifiers make (" + Word(underOk) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFlashOfLight = 19750;
            static constexpr uint32 kHolyLight = 635;
            static constexpr uint32 kDivineLight = 82326;
            static constexpr uint32 kDivinePlea = 54428;
            static constexpr uint32 kGlyphOfDivinePlea = 63223;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr int32 kSpellPower = 3000;
            static constexpr uint32 kDivineLightStep = 2;
            static constexpr uint32 kPleaStep = 3;
            static constexpr uint32 kUnderPleaStep = 4;
            static constexpr uint32 kGlyphStep = 6;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kHeals[3] = { kFlashOfLight, kHolyLight, kDivineLight };
            /// Each heal's cast time and the percent of the base mana it costs, as the client data names them.
            static constexpr uint32 kCastMs[3] = { 1500, 3000, 3000 };
            static constexpr int64 kCostPercent[3] = { 31, 12, 35 };

            ObjectGuid m_friend;

            /// How long step k lasts: the heals' four seconds (a 3 s cast and its read), Divine Plea's 2.5 s, the
            /// cast under it and the last ticks 4 s each, and the glyph step's 9 s of ticks and a margin.
            static uint32 StepMs(uint32 k)
            {
                return k == kPleaStep ? 2500 : (k == kGlyphStep ? 9500 : 4000);
            }

            /// One heal log of his: the 0-based step whose windows hold it, the heal with what a shield took, and
            /// whether it crit; or one tick of Divine Plea (`power`), with the mana it gave.
            struct Heal
            {
                uint32 step = 0;
                int64 amount = 0;
                bool crit = false;
                bool power = false;
            };

            /// What the act reads of the terms of the heal of `spell`, kept in `reads`: the scaled base (mid and half
            /// roll), the spell power share, the done percents (thousandths), the percent the spell modifiers of the
            /// spell make of 100, and his base mana. `term` is 1 when the data held the scaled value.
            void KeepTerms(Player& p, uint32 spell, std::map<std::string, int64>& reads)
            {
                ScaledBase const base = ScaledBaseOf(spell, EFFECT_INDEX_0, p.getLevel());
                reads["term"] = base.ok ? 1 : 0;
                int32 const power = std::max(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY), 0);
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float modified = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, SPELLMOD_DAMAGE, modified);
                }
                reads["mid"] = base.mid;
                reads["half"] = base.half;
                reads["share"] = int64(int32(float(power) * base.coefficient));
                reads["done"] = int64(std::lround(done * 1000.0f));
                reads["mod"] = int64(std::lround(modified));
                reads["base"] = int64(p.GetCreateMana());
                m_rec.Note("his healing power " + std::to_string(power) + "; the scaled base " +
                           std::to_string(base.mid) + " (a roll of " + std::to_string(base.half) + " either way), his "
                           "done percents " + std::to_string(reads["done"]) + " thousandths, the modifiers' " +
                           std::to_string(reads["mod"]) + " percent, his base mana " + std::to_string(reads["base"]));
            }

            /// Whether `amount`, the heal of step k, lies in the band its terms give: `(mid +- half + the spell power
            /// share) x the done percents x the modifiers' percent`, with a slack of 1.5 percent and 4 points.
            static bool InBand(St const& st, uint32 k, int64 amount)
            {
                double const factor = double(Kept(st, k, "done")) / 1000.0 * double(Kept(st, k, "mod")) / 100.0;
                double const centre = double(Kept(st, k, "mid") + Kept(st, k, "share")) * factor;
                double const reach = double(Kept(st, k, "half")) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(amount) - centre) <= reach;
            }

            /// The mana step k's cast took: `manaBefore` (his mana at the act, the full bar) less the first
            /// SMSG_POWER_UPDATE of his mana below it in step k's windows, in the order they were recorded; -1 for
            /// none. Regeneration only adds to his mana (Player::Regenerate, capped at the bar), so an update below
            /// the full bar can only be the cast's own cost, and a tick before it leaves the bar where it was.
            int64 PaidIn(uint64 self, uint32 k, int64 manaBefore) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    uint64 unit = 0;
                    uint8 type = 0;
                    uint32 value = 0;
                    if (packets[i].opcode == SMSG_POWER_UPDATE && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadPowerUpdate(&packets[i].payload[0], packets[i].payload.size(), unit, type, value) &&
                        unit == self && type == POWER_MANA && int64(value) < manaBefore)
                    {
                        return manaBefore - int64(value);
                    }
                }
                return -1;
            }

            /// The heal logs of step k.
            static std::vector<Heal> HealsOf(std::vector<Heal> const& logs, uint32 k)
            {
                std::vector<Heal> out;
                for (Heal const& log : logs)
                {
                    if (log.step == k && !log.power)
                    {
                        out.push_back(log);
                    }
                }
                return out;
            }

            /// The percents of his maximum mana the ticks of Divine Plea cast at step `cast` gave, in the windows of
            /// the steps from `cast` to `last`: each tick's amount over the maximum mana the cast step read, to the
            /// nearest percent.
            static std::vector<int64> PleaPercents(std::vector<Heal> const& logs, St const& st, uint32 cast,
                                                   uint32 last)
            {
                std::vector<int64> out;
                int64 const maxMana = Kept(st, cast, "maxMana");
                for (Heal const& log : logs)
                {
                    if (log.power && log.step >= cast && log.step <= last && maxMana > 0)
                    {
                        out.push_back(int64(std::llround(double(log.amount) * 100.0 / double(maxMana))));
                    }
                }
                return out;
            }

            /// Every heal log of his Flash of Light, Holy Light and Divine Light and every tick of Divine Plea's power
            /// in the steps' windows, in order.
            std::vector<Heal> HealLogs(uint64 self) const
            {
                std::vector<Heal> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    if (packets[i].payload.empty() || sscanf(packets[i].window.c_str(), "step%u", &number) != 1 ||
                        number == 0)
                    {
                        continue;
                    }
                    Trace::SpellHealLog log;
                    Trace::PeriodicAuraLog periodic;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        (log.spell == kFlashOfLight || log.spell == kHolyLight || log.spell == kDivineLight) &&
                        log.caster == self)
                    {
                        Heal heal;
                        heal.step = number - 1;
                        heal.amount = int64(log.heal) + int64(log.absorb);
                        heal.crit = log.critical != 0;
                        out.push_back(heal);
                    }
                    else if (packets[i].opcode == SMSG_PERIODICAURALOG &&
                             Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), periodic) &&
                             periodic.spell == kDivinePlea && periodic.caster == self)
                    {
                        for (Trace::PeriodicAuraLogEntry const& entry : periodic.entries)
                        {
                            if (entry.aura == SPELL_AURA_OBS_MOD_MANA)
                            {
                                Heal tick;
                                tick.step = number - 1;
                                tick.amount = int64(entry.amount);
                                tick.power = true;
                                out.push_back(tick);
                            }
                        }
                    }
                }
                return out;
            }
        };
    }

    void RegisterPaladinHealKitScenarios(Runner& r)
    {
        r.Register(new PaladinHealKit());
    }
}
