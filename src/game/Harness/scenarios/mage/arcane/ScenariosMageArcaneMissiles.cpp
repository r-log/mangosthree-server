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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/object/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageArcaneMissiles.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/ArcaneMissiles.cpp`: MageArcaneMissiles (1100),
 * MageArcaneChannelTarget (1109).
 */

namespace Harness
{
    // ---- the Arcane mage scenarios (1100-1199) ----

    /**
     * S1100 `mage-arcane-missiles`: Arcane Missiles (5143) on a staged Arcane mage. The spell asks for Arcane Missiles
     * Aurastate (79808) on its caster, which the mage holds exactly while Arcane Missiles! (79683) is on him; its cast
     * uses Arcane Missiles! up, and neither the cast nor its missiles (7268) roll Offensive State (79684). Staged with
     * Improved Counterspell (11255, rank 1 of 2, an Arcane talent that touches neither spell), so the stage learns the
     * Arcane tree's spells; Arcane Missiles learned. Once staged, his Offensive State is taken off and cast again at
     * kOffensiveStatePoints, so the end of each harmful cast of his that its proc accepts would cast Arcane Missiles!.
     * Before each cast at the Camel he takes Precision (13843, +6% spell hit), so no missile misses a level-85 Camel,
     * and the crit aura at -100, so none crits. Steps, kShortMs apart unless named:
     *  1. Arcane Missiles at the Camel without Arcane Missiles!: refused; then he selects the Camel, as a client does
     *     before it casts at it;
     *  2. Arcane Missiles! cast by him at himself, triggered;
     *  3. Arcane Missiles at the Camel, kCastEveryMs before the next step: three missiles, 0.75 s apart over 2.25 s;
     *  4. a wait, at whose start he learns Improved Arcane Missiles 2 (83515) and Missile Barrage 2 (54486) through
     *     Player::learnSpell, as the stage learns its spells;
     *  5. Arcane Missiles! again;
     *  6. Arcane Missiles at the Camel, kCastEveryMs before the next step: five missiles, 0.5 s apart over 2.5 s;
     *  7. a wait;
     *  8. Arcane Missiles! again;
     *  9. its cancel, as the client's right-click does;
     * 10. Arcane Missiles! again, kExpiryWaitMs before the next step, past its 20 s;
     * 11. a wait.
     * A cast's read is kReadMs after it, inside the channel: what the cast left on him, and the channel's period and
     * length as its holder on him holds them. Every read notes whether 79683 and 79808 stand on him.
     *
     * `missiles`: `first=<the result of step 1's cast>,run1=<step 3's 7268 amounts, joined by +>@<period>/<length>,
     * run2=<the same for step 6>,atCast=<79683 and 79808 at the reads of steps 3 and 6>,after=<the same at steps 4 and
     * 7>,proc=<the steps among 3 and 6 whose windows hold a cast of 79683>,buff=<79683 and 79808 at the reads of steps 2,
     * 5, 8 and 10>,cancel=<at step 9>,expiry=<at step 11>,client=<by step, the SMSG_AURA_UPDATE packets that put 79808
     * in a slot of his (on) and that clear that slot (off)>`; each pair is `<79683><79808>`, 1 held and 0 not. A cast
     * that was refused reads `refused:<its result>` in place of its run. OK at CASTER_AURASTATE, three equal amounts at
     * 750/2250, five of that amount at 500/2500, 00 at both casts and after both, no proc, 11 at each buff, 00 at the
     * cancel and the expiry, and the aurastate on and off the client at steps 2 and 3, 5 and 6, 8 and 9, and on and off
     * at step 10.
     */
    class MageArcaneMissiles : public MageProcScenario
    {
    public:
        MageArcaneMissiles() : MageProcScenario("mage-arcane-missiles", 1100, "missiles") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kArcaneMissiles }; }
        std::vector<uint32> SpellsLearnedLater() const override { return { kImprovedArcaneMissiles, kMissileBarrage }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 Watched() const override { return kAurastate; }
        bool NotesBeforeStep() const override { return true; }

        void AfterStage(Player& p) override
        {
            p.Auras().RemoveAurasDueToSpell(kOffensiveState);
            int32 points = kOffensiveStatePoints;
            p.CastCustomSpell(&p, kOffensiveState, &points, NULL, NULL, true);
            Aura const* offensiveState = p.Auras().GetAura(kOffensiveState, EFFECT_INDEX_0);
            m_rec.Note("his " + U(kOffensiveState) + " taken off and cast again at " + U(uint32(kOffensiveStatePoints)) + ": " +
                       (offensiveState ? "its effect 0 holds " + std::to_string(offensiveState->GetModifier()->m_amount)
                                       : std::string("not on him")));
        }

        std::vector<Step> Steps() const override
        {
            Step refused = AuraCast(kArcaneMissiles, kShortMs);
            refused.refusal = true;
            return { refused, SelfAura(kBuff, kShortMs), AuraCast(kArcaneMissiles, 0), Wait(kShortMs), SelfAura(kBuff, kShortMs),
                     AuraCast(kArcaneMissiles, 0), Wait(kShortMs), SelfAura(kBuff, kShortMs), SelfRemoval(kBuff, kShortMs),
                     SelfAura(kBuff, kExpiryWaitMs), Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 83515: 26 fields, fnv 03bdeeb0
                { 83515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 54486: 49 fields, fnv eae84c61
                { 54486, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -1250 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
        {
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead)
            {
                if (k == 0)
                {
                    p->SetSelectionGuid(target->GetObjectGuid());
                    m_rec.Note("he selects the Camel, as a client does before it casts at it");
                }
                if (k == kLearnStep)
                {
                    std::string known;
                    for (uint32 spell : SpellsLearnedLater())
                    {
                        p->learnSpell(spell, false);
                        known += (known.empty() ? "" : ", ") + U(spell) + (p->HasSpell(spell) ? " known, " : " unknown, ") +
                                 (p->Auras().HasAura(spell) ? "its aura on him" : "no aura");
                    }
                    m_rec.Note("he learns " + known);
                }
                return;
            }
            reads["buff"] = p->Auras().HasAura(kBuff) ? 1 : 0;
            reads["aurastate"] = p->Auras().HasAura(kAurastate) ? 1 : 0;
            int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
            const bool channel = PeriodicOf(p, kArcaneMissiles, period, timer, duration, maxDuration);
            if (channel)
            {
                reads["period"] = period;
                reads["length"] = maxDuration;
            }
            m_rec.Note("at the read: " + U(kBuff) + " " + HolderOf(p, kBuff) + ", " + U(kAurastate) + " " + HolderOf(p, kAurastate) +
                       (channel ? "; the channel on him: period " + std::to_string(period) + ", next tick in " + std::to_string(timer) +
                                      ", duration " + std::to_string(duration) + "/" + std::to_string(maxDuration)
                                : std::string("; no channel on him")));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string first = CastResultName(CastFailedResult(0, kArcaneMissiles));
            std::string firstAmount;
            const std::string run1 = Run(st, kFirstCast, kFirstMissiles, kFirstPeriod, kFirstLength, firstAmount);
            const bool run1Ok = !firstAmount.empty();
            const std::string run2 = Run(st, kSecondCast, kSecondMissiles, kSecondPeriod, kSecondLength, firstAmount);
            const bool run2Ok = run1Ok && !firstAmount.empty();
            const std::string atCast = Pair(st, kFirstCast) + "+" + Pair(st, kSecondCast);
            const std::string after = Pair(st, kFirstCast + 1) + "+" + Pair(st, kSecondCast + 1);
            std::string proc;
            for (uint32 k : { kFirstCast, kSecondCast })
            {
                if (Triggered(st.seen[k], kBuff))
                {
                    proc += (proc.empty() ? "" : "+") + U(k + 1);
                }
            }
            std::string buff;
            for (uint32 k : { 1u, 4u, 7u, 9u })
            {
                buff += (buff.empty() ? "" : "+") + Pair(st, k);
            }
            const std::string cancel = Pair(st, kCancelStep);
            const std::string expiry = Pair(st, kExpiryRead);
            const std::string client = AurastateOnClient(st);

            const std::string value = "first=" + first + ",run1=" + run1 + ",run2=" + run2 + ",atCast=" + atCast + ",after=" + after +
                                      ",proc=" + (proc.empty() ? std::string("none") : proc) + ",buff=" + buff + ",cancel=" + cancel +
                                      ",expiry=" + expiry + ",client=" + client;
            const bool ok = first == "CASTER_AURASTATE" && run1Ok && run2Ok && atCast == "00+00" && after == "00+00" && proc.empty() &&
                            buff == "11+11+11+11" && cancel == "00" && expiry == "00" &&
                            client == "2:on,3:off,5:on,6:off,8:on,9:off,10:on+off";
            return (ok ? "OK(" : "BUG(") + value + "; each pair is 79683 then 79808 on him, 1 held; a run is its 7268 amounts @ the " +
                   "channel's period/length at the read)";
        }

    private:
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissile = 7268;
        static constexpr uint32 kBuff = 79683;
        static constexpr uint32 kAurastate = 79808;
        static constexpr uint32 kOffensiveState = 79684;
        static constexpr uint32 kImprovedArcaneMissiles = 83515;
        static constexpr uint32 kMissileBarrage = 54486;
        static constexpr uint32 kPrecision = 13843;
        static constexpr int32 kOffensiveStatePoints = 100;
        static constexpr uint32 kReadMs = 400;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kExpiryWaitMs = 20500;
        static constexpr uint32 kFirstCast = 2;
        static constexpr uint32 kLearnStep = 3;
        static constexpr uint32 kSecondCast = 5;
        static constexpr uint32 kCancelStep = 8;
        static constexpr uint32 kExpiryRead = 10;
        static constexpr size_t kSteps = 11;
        static constexpr size_t kFirstMissiles = 3;
        static constexpr size_t kSecondMissiles = 5;
        static constexpr int64 kFirstPeriod = 750;
        static constexpr int64 kFirstLength = 2250;
        static constexpr int64 kSecondPeriod = 500;
        static constexpr int64 kSecondLength = 2500;

        /// A read ReadOwn kept for step k; -1 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -1 : i->second;
        }

        /// The pair of step k's read: 79683 then 79808 on him, `1` held and `0` not; `-` for a read that was not made.
        static std::string Pair(St const& st, uint32 k)
        {
            const int64 buff = Kept(st, k, "buff");
            const int64 aurastate = Kept(st, k, "aurastate");
            if (buff < 0 || aurastate < 0)
            {
                return "-";
            }
            return U(uint64(buff)) + U(uint64(aurastate));
        }

        /// Step k's cast of Arcane Missiles: `refused:<result>` when a CAST_FAILED of it came, else its 7268 amounts
        /// joined by `+` (`none` for none), `@`, the channel's period and length at the read. `amount` is set to the
        /// one amount of the run when the cast went, its channel had `period` and `length` and it dealt `missiles`
        /// equal amounts that are no crit, equal to `amount` when that was set already; it is cleared otherwise.
        std::string Run(St const& st, uint32 k, size_t missiles, int64 period, int64 length, std::string& amount) const
        {
            const int32 result = CastFailedResult(k, kArcaneMissiles);
            if (result >= 0)
            {
                amount.clear();
                return "refused:" + CastResultName(result);
            }
            const std::vector<std::string> hits = HitAmounts(k, kMissile);
            std::string text;
            bool equal = !hits.empty() && hits[0].find('c') == std::string::npos;
            for (size_t i = 0; i < hits.size(); ++i)
            {
                text += (i ? "+" : "") + hits[i];
                equal = equal && hits[i] == hits[0];
            }
            const int64 readPeriod = Kept(st, k, "period");
            const int64 readLength = Kept(st, k, "length");
            text = (text.empty() ? std::string("none") : text) + "@" + std::to_string(readPeriod) + "/" + std::to_string(readLength);
            const bool ok = st.seen[k].goSeen && equal && hits.size() == missiles && readPeriod == period && readLength == length &&
                            (amount.empty() || hits[0] == amount);
            amount = ok ? hits[0] : std::string();
            return text;
        }

        /// By step, in the order the windows opened, the SMSG_AURA_UPDATE packets sent to him that put 79808 in a slot
        /// (`on`) and that clear the slot it was last put in (`off`), joined by `+` within a step: `<step>:<events>`,
        /// comma-separated, `none` when there were none.
        std::string AurastateOnClient(St const& st) const
        {
            Trace::Roles const& roles = m_rec.Roles();
            int32 slot = -1;
            std::string out;
            for (uint32 k = 0; k < st.steps.size(); ++k)
            {
                std::string events;
                for (std::string const& window : StepWindows(k))
                {
                    std::vector<Recorder::Seen const*> updates = m_rec.SeenIn(window, SMSG_AURA_UPDATE);
                    for (size_t i = 0; i < updates.size(); ++i)
                    {
                        std::string text;
                        uint32 updateSlot = 0, spell = 0;
                        if (updates[i]->payload.empty() ||
                            !Trace::DecodeAuraUpdate(&updates[i]->payload[0], updates[i]->payload.size(), roles, text) ||
                            sscanf(text.c_str(), "target=self slot=%u spell=%u", &updateSlot, &spell) != 2)
                        {
                            continue;
                        }
                        if (spell == kAurastate)
                        {
                            slot = int32(updateSlot);
                            events += (events.empty() ? "" : "+") + std::string("on");
                        }
                        else if (spell == 0 && int32(updateSlot) == slot)
                        {
                            slot = -1;
                            events += (events.empty() ? "" : "+") + std::string("off");
                        }
                    }
                }
                if (!events.empty())
                {
                    out += (out.empty() ? "" : ",") + U(k + 1) + ":" + events;
                }
            }
            return out.empty() ? std::string("none") : out;
        }
    };

    /**
     * S1109 `mage-arcane-missiles-channel-target`: Arcane Missiles (5143) on a staged Arcane mage with two Camels, A and
     * B, in a line across his front. Each missile (7268) aims at implicit target 77, the unit the channel started on
     * (his channel object), not at his selection. Staged with Improved Counterspell (11255, rank 1 of 2, an Arcane
     * talent that touches neither spell), so the stage learns the Arcane tree's spells; Arcane Missiles learned. Before
     * each cast at a Camel he takes Precision (13843, +6% spell hit), so no missile misses a level-85 Camel, and the crit
     * aura at -100, so none crits. Steps:
     *  1. Arcane Missiles! (79683) cast by him at himself, triggered; then he selects Camel A, as a client does before
     *     it casts at it;
     *  2. Arcane Missiles at Camel A as the client sends it (CastAsClient), kCastEveryMs before the next step, read
     *     kReadMs after it, between the channel's first missile and its second; at the read he selects Camel B;
     *  3. Arcane Missiles! again; then he clears his selection;
     *  4. Arcane Missiles at Camel A as the client sends it, the cast packet alone naming the Camel, as a focus macro's
     *     cast does;
     *  5. a wait.
     *
     * `channel`: `switch=<the Camels step 2's missiles were launched at before its read>|<from its read on>,
     * selected=<his selection right after step 2's cast>><at its read, after the switch>,cleared=<step 4's missiles, as
     * for step 2>,clearedSelected=<his selection right after step 4's cast>`. A missile's Camel is the one its
     * SMSG_SPELL_GO names in its hit list: `A`, `B`, or `-` for neither; missiles are joined by `+`, `none` for none. A
     * selection is `A`, `B`, `none` or `other`. OK at `switch=A|A+A,selected=A>B,cleared=A|A+A,clearedSelected=none`.
     */
    class MageArcaneChannelTarget : public MageProcScenario
    {
    public:
        MageArcaneChannelTarget() : MageProcScenario("mage-arcane-missiles-channel-target", 1109, "channel") {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kArcaneMissiles }; }
        uint32 CasterAura() const override { return kPrecision; }
        int32 NonCritAuraPoints() const override { return -100; }
        uint32 CastReadMs() const override { return kReadMs; }
        uint32 TargetCount() const override { return 2; }

        std::vector<Step> Steps() const override
        {
            Step switched = AuraCastAt(kArcaneMissiles, kCamelA, 0);
            switched.asClient = true;
            Step cleared = AuraCastAt(kArcaneMissiles, kCamelA, 0);
            cleared.asClient = true;
            return { SelfAura(kBuff, kShortMs), switched, SelfAura(kBuff, kShortMs), cleared, Wait(kShortMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 5143: 72 fields, fnv e5fc61f3
                { 5143, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 23 }, { "eff1.EffectAuraPeriod", 750 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 7268 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 7268: 26 fields, fnv ac6e503b
                { 7268, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1049515524 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1050253722 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 23434: 26 fields, fnv 6bb46cc2
                { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (st.targets.size() <= kCamelB)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead && k == kSelectStep)
            {
                p->SetSelectionGuid(st.targets[kCamelA]);
                m_rec.Note("he selects Camel A, as a client does before it casts at it");
            }
            else if (atRead && k == kSwitchCast)
            {
                p->SetSelectionGuid(st.targets[kCamelB]);
                m_rec.Note("he selects Camel B, between the channel's first missile and its second");
            }
            else if (!atRead && k == kClearStep)
            {
                p->SetSelectionGuid(ObjectGuid());
                m_rec.Note("he clears his selection, so the next cast names its Camel in the cast packet alone");
            }
            if (k == kSwitchCast || k == kClearCast)
            {
                const int64 selected = Selected(st, p);
                reads[atRead ? "selectedAtRead" : "selectedAtCast"] = selected;
                m_rec.Note(std::string(atRead ? "at the read" : "right after the cast") + ": his selection " + SelectionName(selected));
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            const std::string switched = Launches(st, kSwitchCast, false) + "|" + Launches(st, kSwitchCast, true);
            const std::string selected = SelectionName(Kept(st, kSwitchCast, "selectedAtCast")) + ">" +
                                         SelectionName(Kept(st, kSwitchCast, "selectedAtRead"));
            const std::string cleared = Launches(st, kClearCast, false) + "|" + Launches(st, kClearCast, true);
            const std::string clearedSelected = SelectionName(Kept(st, kClearCast, "selectedAtCast"));
            const std::string value = "switch=" + switched + ",selected=" + selected + ",cleared=" + cleared +
                                      ",clearedSelected=" + clearedSelected;
            const bool ok = switched == "A|A+A" && selected == "A>B" && cleared == "A|A+A" && clearedSelected == "none";
            return (ok ? "OK(" : "BUG(") + value + "; a run is the Camels its 7268 missiles were launched at, before " +
                   "the cast's read | from it on)";
        }

    private:
        static constexpr uint32 kArcaneMissiles = 5143;
        static constexpr uint32 kMissile = 7268;
        static constexpr uint32 kBuff = 79683;
        static constexpr uint32 kPrecision = 13843;
        static constexpr uint32 kReadMs = 1000;
        static constexpr uint32 kShortMs = 1000;
        static constexpr uint32 kCamelA = 0;
        static constexpr uint32 kCamelB = 1;
        static constexpr uint32 kSelectStep = 0;
        static constexpr uint32 kSwitchCast = 1;
        static constexpr uint32 kClearStep = 2;
        static constexpr uint32 kClearCast = 3;
        static constexpr size_t kSteps = 5;

        /// A read ReadOwn kept for step k; -2 when it kept none of that name.
        static int64 Kept(St const& st, uint32 k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? -2 : i->second;
        }

        /// His selection as a Camel's index plus one: 1 for Camel A, 2 for Camel B, 0 for none, -1 for another unit.
        static int64 Selected(St const& st, Player const* p)
        {
            const ObjectGuid selection = p->GetSelectionGuid();
            for (uint32 camel = 0; camel < st.targets.size(); ++camel)
            {
                if (st.targets[camel] == selection)
                {
                    return int64(camel) + 1;
                }
            }
            return selection.IsEmpty() ? 0 : -1;
        }

        /// A selection Selected read: `A`, `B`, `none`, `other`, or `-` when it was not read.
        static std::string SelectionName(int64 selected)
        {
            switch (selected)
            {
                case 0:     return "none";
                case 1:     return "A";
                case 2:     return "B";
                case -1:    return "other";
                default:    return "-";
            }
        }

        /// The Camels step k's missiles (7268) were launched at, in order, each as its SMSG_SPELL_GO names it in its
        /// hit list: `A`, `B`, or `-` for neither, joined by `+`; `none` for none. `fromRead` reads the step's windows
        /// from its read on, else those before it.
        std::string Launches(St const& st, uint32 k, bool fromRead) const
        {
            const std::string missile = "spell=" + U(kMissile) + " ";
            const std::vector<std::string> windows = StepWindows(k);
            const size_t first = fromRead ? 2 : 0;
            const size_t last = fromRead ? windows.size() : 2;
            std::string out;
            for (size_t w = first; w < last; ++w)
            {
                std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(windows[w], SMSG_SPELL_GO);
                for (size_t i = 0; i < gos.size(); ++i)
                {
                    std::string atA, atB;
                    if (gos[i]->payload.empty() ||
                        !Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), RolesAt(st, kCamelA), atA) ||
                        atA.compare(0, missile.size(), missile) != 0)
                    {
                        continue;
                    }
                    Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), RolesAt(st, kCamelB), atB);
                    const char* camel = atA.find(" hit=[target]") != std::string::npos ? "A" :
                                        atB.find(" hit=[target]") != std::string::npos ? "B" : "-";
                    out += (out.empty() ? "" : "+") + std::string(camel);
                }
            }
            return out.empty() ? std::string("none") : out;
        }
    };

    void RegisterMageArcaneMissilesScenarios(Runner& r)
    {
        r.Register(new MageArcaneMissiles());
        r.Register(new MageArcaneChannelTarget());
    }
}
