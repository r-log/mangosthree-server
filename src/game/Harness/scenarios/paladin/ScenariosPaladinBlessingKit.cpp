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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinBlessingKit.cpp
 * @brief The scenario of the paladin's blessings as a kit (2033): Blessing of Kings and of Might at a friend in his
 * group (the raid auras, on him and the friend) and at a unit outside it (the single-target auras), his Might taking
 * the place of his Kings on one target, and a friend paladin's Kings standing beside his Might.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2033 casts or reads beyond the base prints (the seals, the auras and what
        /// they trigger): Blessing of Kings (20217) with its single-target aura 79062 and its raid aura 79063, and
        /// Blessing of Might (19740) with 79101 and 79102, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& BlessingKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20217: 26 fields, fnv eff840ba
{ 20217, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 79062 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79062: 49 fields, fnv 37719b99
{ 79062, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", -1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79063: 49 fields, fnv 65d8253b
{ 79063, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", -1 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19740: 26 fields, fnv 25710dd6
{ 19740, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 79101 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79101: 72 fields, fnv b58156ab
{ 79101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 167 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 85 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 79102: 72 fields, fnv 288e6a54
{ 79102, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 167 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 85 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2033 `paladin-blessing-kit`: a level 85 human paladin with no talents, a friend (a paladin of level 85 in
         * his group), a stranger (a priest of level 85 outside the group) and the Camel three yards ahead. Six steps
         * 1 s apart; each step reads what the cast of the step before it left, then makes its own cast (the casts are
         * triggered, his cooldown of the blessing taken off first; a blessing's dummy casts the raid aura at himself
         * for a target in his group and the single-target aura at the target otherwise):
         *  - 0: Blessing of Kings (20217) at the friend;
         *  - 1: the Kings auras (79062, 79063) each of him and the friend holds, read and taken off; Blessing of Might
         *    (19740) at the friend;
         *  - 2: the Might auras (79101, 79102) each holds, read and taken off; Kings at the stranger;
         *  - 3: the blessing auras the stranger holds, read; Might at the stranger, his Kings left on him;
         *  - 4: the blessing auras the stranger holds, read (one blessing for each paladin: Might took the place of
         *    Kings); the friend casts Kings at the stranger;
         *  - 5: the blessing auras the stranger holds, read (his Might and the friend's Kings: another paladin's
         *    blessing stands beside).
         *
         * `blessingKit`: `kingsGroup=<him>/<friend>,mightGroup=<him>/<friend>,kingsOut=<stranger>,mightOut=<stranger>,
         * beside=<stranger>`: each the blessing auras of its family the unit holds, joined by `+`, `-` for none. OK at
         * `kingsGroup=79063/79063,mightGroup=79102/79102,kingsOut=79062,mightOut=79101,beside=79062+79101` on both
         * trees: the raid auras on both of the group, the single-target auras on the stranger, Might alone after Might
         * (no Kings left) and the friend's Kings beside it.
         */
        class PaladinBlessingKit : public PaladinProofScenario
        {
        public:
            PaladinBlessingKit() : PaladinProofScenario("paladin-blessing-kit", 2033, "blessingKit") {}

        protected:
            void AfterStage(Player& /*p*/) override
            {
                m_friend = ObjectGuid();
                m_stranger = ObjectGuid();
                m_kingsGroup.clear();
                m_mightGroup.clear();
                m_kingsOut.clear();
                m_mightOut.clear();
                m_beside.clear();
                if (Player* mate = FriendCaster(CLASS_PALADIN, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
                if (Player* other = Stranger(CLASS_PRIEST))
                {
                    m_stranger = other->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BlessingKitPrints(); }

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
                if (!p || !camel)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                Player* other = m_stranger ? sPlayerRegistry.Find(m_stranger) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["staged"] = mate && other && PartyMembers(*p) == 2 && !other->GetGroup() ? 1 : 0;
                if (!mate || !other)
                {
                    return;
                }
                std::vector<uint32> const kings = { kKingsSingle, kKingsRaid };
                std::vector<uint32> const might = { kMightSingle, kMightRaid };
                std::vector<uint32> const all = { kKingsSingle, kMightSingle, kKingsRaid, kMightRaid };
                switch (k)
                {
                    case kKingsGroupStep:
                        Bless(*p, kBlessingOfKings, *mate);
                        break;
                    case kMightGroupStep:
                        m_kingsGroup = HeldOf(p, kings) + "/" + HeldOf(mate, kings);
                        TakeOff(*p, *mate, kKingsRaid);
                        Bless(*p, kBlessingOfMight, *mate);
                        break;
                    case kKingsOutStep:
                        m_mightGroup = HeldOf(p, might) + "/" + HeldOf(mate, might);
                        TakeOff(*p, *mate, kMightRaid);
                        Bless(*p, kBlessingOfKings, *other);
                        break;
                    case kMightOutStep:
                        m_kingsOut = HeldOf(other, all);
                        Bless(*p, kBlessingOfMight, *other);
                        break;
                    case kFriendStep:
                        m_mightOut = HeldOf(other, all);
                        Bless(*mate, kBlessingOfKings, *other);
                        break;
                    default:
                        m_beside = HeldOf(other, all);
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": he holds " + HeldOf(p, all) + ", the friend " + HeldOf(mate, all) +
                           ", the stranger " + HeldOf(other, all));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kKingsGroupStep, "staged") != 1)
                {
                    return "INVALID(the friend or the stranger was not staged as the line needs: the friend in his "
                           "group, the stranger outside it)";
                }
                std::string const value = "kingsGroup=" + m_kingsGroup + ",mightGroup=" + m_mightGroup +
                                          ",kingsOut=" + m_kingsOut + ",mightOut=" + m_mightOut +
                                          ",beside=" + m_beside;
                bool const ok = value == kWanted;
                std::string const detail =
                    "a blessing cast at a friend of his group is the raid aura on him and the friend, one at a unit "
                    "outside it the single-target aura on the unit; one blessing for each paladin (his Might took the "
                    "place of his Kings), and another paladin's blessing stands beside it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A player of `classId` and level 85 (that level's stats: InitStatsForLevel) a few yards to his other
            /// side, in no group; NULL when the spawn failed.
            Player* Stranger(uint8 classId)
            {
                float const y = P0.y - kFriendSide;
                Player* other = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), classId);
                if (!other)
                {
                    return NULL;
                }
                other->SetLevel(kFriendLevel);
                other->InitStatsForLevel(true);
                return other;
            }

            /// `caster` casts `blessing` at `target`, triggered, his cooldown of it taken off first (it is stored on
            /// the wall clock, which the stepped clock never runs out).
            static void Bless(Player& caster, uint32 blessing, Unit& target)
            {
                caster.Casting().RemoveSpellCooldown(blessing, true);
                caster.CastSpell(&target, blessing, true);
            }

            /// The raid aura `aura` taken off both of the group.
            static void TakeOff(Player& p, Player& mate, uint32 aura)
            {
                p.Auras().RemoveAurasDueToSpell(aura);
                mate.Auras().RemoveAurasDueToSpell(aura);
            }

            /// The aura ids of `spells` that `unit` holds, joined by `+`; `-` for none.
            static std::string HeldOf(Unit const* unit, std::vector<uint32> const& spells)
            {
                std::string text;
                for (uint32 spell : spells)
                {
                    if (unit && unit->Auras().HasAura(spell))
                    {
                        text += (text.empty() ? "" : "+") + U(spell);
                    }
                }
                return text.empty() ? "-" : text;
            }

            static constexpr uint32 kBlessingOfKings = 20217;
            static constexpr uint32 kKingsSingle = 79062;
            static constexpr uint32 kKingsRaid = 79063;
            static constexpr uint32 kBlessingOfMight = 19740;
            static constexpr uint32 kMightSingle = 79101;
            static constexpr uint32 kMightRaid = 79102;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kKingsGroupStep = 0;
            static constexpr uint32 kMightGroupStep = 1;
            static constexpr uint32 kKingsOutStep = 2;
            static constexpr uint32 kMightOutStep = 3;
            static constexpr uint32 kFriendStep = 4;
            static constexpr size_t kSteps = 6;

            /// The value the line reads on both trees.
            static constexpr char const* kWanted =
                "kingsGroup=79063/79063,mightGroup=79102/79102,kingsOut=79062,mightOut=79101,beside=79062+79101";

            ObjectGuid m_friend;
            ObjectGuid m_stranger;
            std::string m_kingsGroup;
            std::string m_mightGroup;
            std::string m_kingsOut;
            std::string m_mightOut;
            std::string m_beside;
        };
    }

    void RegisterPaladinBlessingKitScenarios(Runner& r)
    {
        r.Register(new PaladinBlessingKit());
    }
}
