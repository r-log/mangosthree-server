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
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestSilence.cpp
 * @brief The Shadow priest's Silence scenario, order 1243: Silence's interrupt of a non-player's cast and Phantasm's
 * Fade, which frees him of his snares and roots.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1243 `priest-silence-phantasm`: Silence (15487) silences its target for 5 s, and its text adds "Non-player
         * victim spellcasting is also interrupted for $32747d": the priest casts the interrupt (32747) at a target
         * that is no player. Fade (586) frees him of his snares and roots when he holds Phantasm: its second rank
         * (47570, effect 0 value 100) is certain. On master Fade leaves them; on the branch both are gone.
         * Silence's own aura already ends a cast that a silence prevents (Aura::HandleAuraModSilence), so a Camel's
         * cast of Spark is stopped on master as on the branch, and the interrupt's other effect, a lock of the
         * interrupted spell's school, is Player::ProhibitSpellSchool's, which a creature does not have: the interrupt
         * leaves no state on the Camel, no holder and no packet (a triggered spell with no visual sends no SPELL_GO), so
         * nothing in this scenario can tell the branch from master for it; Silence's rows are the unit test's.
         * Staged: a level 85 human priest, Shadow his primary tree through Darkness (talent 9032) as the first of the
         * fifteen points the tree asks for before its tier of Phantasm and Silence (Darkness 3, Improved Shadow Word: Pain
         * 2, Veiled Shadows 2, Improved Psychic Scream 2, Improved Mind Blast 3, Improved Devouring Plague 2 and
         * Shadowform 1), then Phantasm 2 (47570) and Silence 1 (15487); Fade learned; a Camel ten yards ahead. Precision
         * is put on him before each cast.
         * Steps:
         *  1. a wait: the data read (the rank's chance, 100, Silence's 5 s and the interrupt's 3 s), what he holds;
         *  2. a wait, kLeadMs before the next step, at whose act the Camel casts Spark (32110, 2 s, silence-preventable
         *     and interruptible) at him: whether it is casting is kept;
         *  3. Silence at the Camel, while it casts: whether it casts right after, and the Camel's holder of Silence;
         *  4. a wait at whose act Hamstring (1715, a snare) and Net (47021, a root) are put on him as the GM aura
         *     command puts them: his holders of them and whether he is rooted and slowed are kept;
         *  5. Fade at himself: the same kept right after it acts and at its read;
         *  6. a wait, the same kept once more.
         *
         * `silencePhantasm`: `silence=<the Camel's holder's full duration in ms, -1 for none>,spark=<casting before
         * Silence><casting right after>,go=<SMSG_SPELL_GO of Spark in the windows of steps 2 and 3>,held=<his Hamstring>/
         * <his Net> before Fade,fade=<his Hamstring>/<his Net>/<rooted>/<Fade held> right after it,read=<the same at its
         * read>`. OK when the Camel's Silence holds its full 5000 ms, Spark was cast and is stopped with no SPELL_GO of it,
         * both he held before Fade, and right after Fade and at its read neither he holds, he is no longer rooted and Fade
         * holds. On master Fade leaves both, which is BUG.
         */
        class PriestSilencePhantasm : public PriestShadowControlScenario
        {
        public:
            PriestSilencePhantasm() : PriestShadowControlScenario("priest-silence-phantasm", 1243, "silencePhantasm") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kDarkness, 2 }, { kImprovedPain, 1 }, { kVeiledShadows, 1 }, { kImprovedScream, 1 },
                         { kImprovedMindBlast, 2 }, { kImprovedPlague, 1 }, { kShadowformTalent, 0 }, { kPhantasmTalent, 1 },
                         { kSilenceTalent, 0 } };
            }
            std::vector<uint32> Spells() const override { return { kFade }; }
            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), Wait(kLeadMs), AuraCast(kSilence, kCastMs), Wait(kPutMs), AuraCast(kFade, kCastMs),
                         Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 63626: 26 fields, fnv 59879582
                    { 63626, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 27 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47570: 26 fields, fnv 09413850
                    { 47570, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 15487: 26 fields, fnv 3204750c
                    { 15487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32747: 26 fields, fnv ea673d74
                    { 32747, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 586: 26 fields, fnv 94621339
                    { 586, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 103 }, { "eff0.EffectBasePoints", -90000000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1715: 26 fields, fnv 5ca4e43e
                    { 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 47021: 26 fields, fnv 3c778035
                    { 47021, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32110: 26 fields, fnv 56b50723
                    { 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kFadeCast || k == kEnd)
                    {
                        ReadFreed(reads, p, "read");
                    }
                    return;
                }
                if (k == kSetup)
                {
                    reads["chance"] = DataValue(kPhantasmRank2, EFFECT_INDEX_0);
                    reads["silenceMs"] = SpellDurationMs(kSilence);
                    reads["interruptMs"] = SpellDurationMs(kInterrupt);
                    reads["rank"] = p->Auras().HasAura(kPhantasmRank2) ? 1 : 0;
                    reads["silenceKnown"] = p->HasActiveSpell(kSilence) ? 1 : 0;
                    m_rec.Note("Phantasm's second rank's chance " + Shown(reads["chance"]) + ", held " + Shown(reads["rank"]) +
                               "; Silence " + Shown(reads["silenceMs"]) + " ms, known " + Shown(reads["silenceKnown"]) + "; the interrupt " +
                               Shown(reads["interruptMs"]) + " ms");
                }
                else if (k == kLead)
                {
                    target->CastSpell(p, kSpark, false);
                    reads["casting"] = Casting(target);
                    m_rec.Note("the Camel casts " + U(kSpark) + " at him: it " + (reads["casting"] ? "is casting it" : "casts nothing"));
                }
                else if (k == kSilenceCast)
                {
                    reads["casting"] = Casting(target);
                    SpellAuraHolder* silence = target->Auras().GetSpellAuraHolder(kSilence, p->GetObjectGuid());
                    reads["silence"] = silence ? int64(silence->GetAuraMaxDuration()) : -1;
                    m_rec.Note("right after the Silence: the Camel " + std::string(reads["casting"] ? "still casts " + U(kSpark) : "casts nothing") +
                               "; his " + U(kSilence) + " on the Camel " + (silence ? "for " + Shown(reads["silence"]) + " ms" : std::string("none")));
                }
                else if (k == kPut)
                {
                    PutAura(p, kHamstring);
                    PutAura(p, kNet);
                    ReadFreed(reads, p, "held");
                    m_rec.Note("his " + U(kHamstring) + " and " + U(kNet) + " put on him as the GM aura command puts them: " +
                               HolderOf(p, kHamstring) + " / " + HolderOf(p, kNet));
                }
                else if (k == kFadeCast)
                {
                    ReadFreed(reads, p, "act");
                    m_rec.Note("right after the Fade: his " + U(kHamstring) + " " + HolderOf(p, kHamstring) + ", his " + U(kNet) + " " +
                               HolderOf(p, kNet) + ", rooted " + Shown(reads["actRooted"]) + ", his " + U(kFade) + " " + HolderOf(p, kFade));
                }
                else if (k == kEnd)
                {
                    ReadFreed(reads, p, "end");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 chance = Kept(st, kSetup, "chance");
                const int64 rank = Kept(st, kSetup, "rank");
                const int64 silenceKnown = Kept(st, kSetup, "silenceKnown");
                const int64 silenceMs = Kept(st, kSetup, "silenceMs");
                const int64 before = Kept(st, kLead, "casting");
                const int64 after = Kept(st, kSilenceCast, "casting");
                const int64 held = Kept(st, kSilenceCast, "silence");
                const bool go = Triggered(st.seen[kLead], kSpark) || Triggered(st.seen[kSilenceCast], kSpark);
                const std::string heldText = Shown(Kept(st, kPut, "heldHamstring")) + "/" + Shown(Kept(st, kPut, "heldNet"));
                const std::string actText = Freed(st, kFadeCast, "act");
                const std::string readText = Freed(st, kFadeCast, "read");
                const std::string endText = Freed(st, kEnd, "end");

                const bool ok = chance == 100 && rank == 1 && silenceKnown == 1 && held == silenceMs && silenceMs > 0 &&
                                before == 1 && after == 0 && !go && heldText == "1/1" && actText == "0/0/0/1" &&
                                readText == "0/0/0/1" && endText == "0/0/0/1";
                const std::string value = "silence=" + Shown(held) + ",spark=" + Shown(before) + Shown(after) + ",go=" +
                                          (go ? "1" : "0") + ",held=" + heldText + ",fade=" + actText + ",read=" + readText +
                                          ",end=" + endText;
                const std::string detail =
                    "wanted Phantasm's second rank held with its chance " + Shown(chance) + " at 100, Silence known and " +
                    "held on the Camel for its " + Shown(silenceMs) + " ms, the Camel casting " + U(kSpark) + " before the " +
                    "Silence and nothing right after it with no SMSG_SPELL_GO of it (the stop is Silence's aura's own, as on " +
                    "master; the interrupt " + U(kInterrupt) + " leaves nothing to read), his Hamstring and Net both on him " +
                    "before Fade, and right after Fade, at its read and at the end neither of them, no root on him and " +
                    "his Fade on him";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSilence = 15487;
            static constexpr uint32 kInterrupt = 32747;
            static constexpr uint32 kFade = 586;
            static constexpr uint32 kPhantasmRank2 = 47570;
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kNet = 47021;
            static constexpr uint32 kSpark = 32110;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kLeadMs = 600;
            static constexpr uint32 kCastMs = 2400;
            static constexpr uint32 kPutMs = 900;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kLead = 1;
            static constexpr uint32 kSilenceCast = 2;
            static constexpr uint32 kPut = 3;
            static constexpr uint32 kFadeCast = 4;
            static constexpr uint32 kEnd = 5;
            static constexpr size_t kSteps = kEnd + 1;

            /// 1 when `unit` casts Spark in its generic slot.
            static int64 Casting(Unit* unit)
            {
                Spell const* cast = unit->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast && cast->m_spellInfo->ID == kSpark ? 1 : 0;
            }

            /// The duration of `spell` in the client's data in ms; 0 when the store lacks it.
            static int64 SpellDurationMs(uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info ? int64(GetSpellDuration(info)) : 0;
            }

            /// What he holds of the snare, the root and Fade, kept under `tag`: `<tag>Hamstring`, `<tag>Net` (holders),
            /// `<tag>Rooted` (an aura of root on him) and `<tag>Fade` (his Fade).
            void ReadFreed(std::map<std::string, int64>& reads, Player* p, char const* tag) const
            {
                const std::string prefix = tag;
                reads[prefix + "Hamstring"] = p->Auras().GetSpellAuraHolder(kHamstring) ? 1 : 0;
                reads[prefix + "Net"] = p->Auras().GetSpellAuraHolder(kNet) ? 1 : 0;
                reads[prefix + "Rooted"] = p->Auras().HasAuraType(SPELL_AURA_MOD_ROOT) ? 1 : 0;
                reads[prefix + "Fade"] = p->Auras().GetSpellAuraHolder(kFade) ? 1 : 0;
            }

            /// The reads `ReadFreed` kept for `tag` at step k as `<Hamstring>/<Net>/<rooted>/<Fade>`.
            static std::string Freed(St const& st, uint32 k, char const* tag)
            {
                const std::string prefix = tag;
                return Shown(Kept(st, k, (prefix + "Hamstring").c_str())) + "/" + Shown(Kept(st, k, (prefix + "Net").c_str())) + "/" +
                       Shown(Kept(st, k, (prefix + "Rooted").c_str())) + "/" + Shown(Kept(st, k, (prefix + "Fade").c_str()));
            }
        };
    }

    void RegisterPriestSilenceScenarios(Runner& r)
    {
        r.Register(new PriestSilencePhantasm());
    }
}
