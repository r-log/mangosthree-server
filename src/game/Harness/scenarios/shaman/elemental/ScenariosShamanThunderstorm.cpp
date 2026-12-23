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

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanThunderstorm.cpp
 * @brief Thunderstorm (1683): the slow it casts at the enemies it hits, the knock-back, the mana it restores, and the
 * Glyph of Thunderstorm that takes the slow and the knock-back away.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Thunderstorm (51490), its slow (100955), the Glyph of Thunderstorm (62132), the Elemental tree's
        /// primary spells (60188, 62099), Precision (13843) and the overload mastery (77222) the Elemental stage's first
        /// talent teaches, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ThunderstormPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51490: 72 fields, fnv d19018f1
                { 51490, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 550 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 79 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 137 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 98 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 300 }, { "eff2.EffectRadiusIndex_0", 13 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
                // 100955: 26 fields, fnv 87e23d1d
                { 100955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 62132: 49 fields, fnv 40c67036
                { 62132, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1683 `shaman-thunderstorm`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree and
         * Precision (13843, so that Thunderstorm's damage never misses a level 85 Camel), and four Camels: A, B and C at 4, 5
         * and 4.2 yards from him (inside Thunderstorm's 10 yards) and D at 15 (outside). His mana is set to half its maximum
         * before each cast, so that the restore is never held back by a full bar; his Thunderstorm's cooldown is taken off him
         * by call before the second cast, the Camels are put back where they stood by call and the slow taken off them. Each
         * act is his triggered cast. What a cast did is read in the act of the step after it, two seconds on, where the knocked
         * back Camels have landed. Steps:
         *  1. Thunderstorm, no glyph;
         *  2. the first cast read; the Camels put back, the slow taken off, the glyph (62132) put on him with him as its
         *     caster, Thunderstorm again;
         *  3. the second cast read.
         * A cast is read as: the Camels it moved (A, B and C more than three yards from where they stood; D too, apart), the
         * Camels that hold his 100955 (A, B and C; D apart), the damage logs of 51490 (the Camels it hit: a miss is a Camel
         * the count lacks) and the mana the energize log gave, in percent of his maximum.
         *
         * `thunderstorm`: `plain=knocked=<n>,slowed=<n>,mana=<percent>;glyph=knocked=<n>,slowed=<n>,mana=<percent>`. OK at
         * `plain=knocked=3,slowed=3,mana=8;glyph=knocked=0,slowed=0,mana=10`: with no glyph every Camel the damage hit is
         * knocked back and slowed and he gains 8 percent mana, with it none is moved or slowed and he gains 10 (the glyph's
         * second half, +2 on the energize); D stands where it stood and holds no slow in both. The master gives no slow and
         * knocks back with the glyph held: BUG at `plain=knocked=3,slowed=0,mana=8;glyph=knocked=3,slowed=0,mana=10`.
         */
        class ShamanThunderstorm : public ElementalProofScenario
        {
        public:
            ShamanThunderstorm() : ElementalProofScenario("shaman-thunderstorm", 1683, "thunderstorm") {}

        protected:
            std::vector<uint32> Spells() const override { return { kThunderstorm }; }

            float TargetDistance() const override { return 4.0f; }

            /// B 3 yards to the side of A, C 3 yards to the other side and a yard nearer him, D beyond the radius.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 3.0f }, { -1.0f, -3.0f }, { 11.0f, 0.0f } };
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

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ThunderstormPrints().begin(), ThunderstormPrints().end());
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
                    return;
                }
                reads["ran"] = 1;
                if (k == kFirstCast)
                {
                    Begin(st, *p);
                    m_rec.Note("his Thunderstorm cast, triggered, with no glyph: " + std::string(p->Auras().HasAura(kThunderstormGlyph) ? "glyph held" : "no glyph held"));
                    p->CastSpell(p, kThunderstorm, true);
                    return;
                }
                // What the cast of the step before did.
                Read(st, reads, *p, k - 1);
                if (k == kSecondCast)
                {
                    PutBack(st, *p);
                    PutAura(p, kThunderstormGlyph, p);
                    reads["glyph"] = Holds(p, kThunderstormGlyph);
                    Begin(st, *p);
                    m_rec.Note("his Thunderstorm cast again, triggered, with the glyph " + std::string(reads["glyph"] ? "held" : "not held"));
                    p->CastSpell(p, kThunderstorm, true);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kSecondCast, "glyph") != 1)
                {
                    return "BUG(the steps did not all run, or the glyph was not held at the second cast)";
                }
                int64 const hitsPlain = Kept(st, kSecondCast, "hits");
                int64 const hitsGlyph = Kept(st, kRead, "hits");
                int64 const knockedPlain = Kept(st, kSecondCast, "knocked");
                int64 const knockedGlyph = Kept(st, kRead, "knocked");
                int64 const slowedPlain = Kept(st, kSecondCast, "slowed");
                int64 const slowedGlyph = Kept(st, kRead, "slowed");
                int64 const manaPlain = Kept(st, kSecondCast, "mana");
                int64 const manaGlyph = Kept(st, kRead, "mana");
                bool const farStill = Kept(st, kSecondCast, "farMoved") == 0 && Kept(st, kSecondCast, "farSlowed") == 0 &&
                                      Kept(st, kRead, "farMoved") == 0 && Kept(st, kRead, "farSlowed") == 0;
                bool const plainOk = hitsPlain >= 1 && knockedPlain == hitsPlain && slowedPlain == hitsPlain && manaPlain == 8;
                bool const glyphOk = hitsGlyph >= 1 && knockedGlyph == 0 && slowedGlyph == 0 && manaGlyph == 10;
                bool const ok = plainOk && glyphOk && farStill;
                std::string const line = "plain=knocked=" + std::to_string(knockedPlain) + ",slowed=" + std::to_string(slowedPlain) + ",mana=" +
                                         std::to_string(manaPlain) + ";glyph=knocked=" + std::to_string(knockedGlyph) + ",slowed=" +
                                         std::to_string(slowedGlyph) + ",mana=" + std::to_string(manaGlyph);
                std::string const detail =
                    "Thunderstorm (51490) knocks back each enemy within 10 yards that its damage hits and slows it by 40 percent (100955), and "
                    "gives him 8 percent of his mana; with the Glyph of Thunderstorm (62132) it does neither and gives 10. Without the glyph the "
                    "damage hit " + std::to_string(hitsPlain) + " of the 3 Camels in range, of which " + std::to_string(knockedPlain) + " were knocked back "
                    "(moved more than 3 yards) and " + std::to_string(slowedPlain) + " held his slow (wanted each the damage hit: " +
                    (knockedPlain == hitsPlain && slowedPlain == hitsPlain ? "yes" : "no") + ") and he gained " + std::to_string(manaPlain) +
                    " percent (wanted 8); with it the damage hit " + std::to_string(hitsGlyph) + ", " + std::to_string(knockedGlyph) + " were knocked back and " +
                    std::to_string(slowedGlyph) + " slowed (wanted none) and he gained " + std::to_string(manaGlyph) + " percent (wanted 10); the Camel outside "
                    "the radius neither moved nor held the slow in either cast: " + (farStill ? "yes" : "no") +
                    (hitsPlain < 3 || hitsGlyph < 3 ? "; a Camel the damage missed is not counted" : "");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kThunderstorm = 51490;
            static constexpr uint32 kSlow = 100955;                    ///< -40 percent movement speed, 5 s
            static constexpr uint32 kThunderstormGlyph = 62132;
            static constexpr uint32 kNear = 3;                         ///< Camels A, B and C stand inside the radius, D outside
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kFirstCast = 0;
            static constexpr uint32 kSecondCast = 1;
            static constexpr uint32 kRead = 2;
            static constexpr uint32 kSteps = 3;

            /// A place on the ground.
            struct Spot
            {
                float x;
                float y;
                float z;
            };

            /// Where the Camels stand, kept, and his mana, Precision and cooldown made ready for a cast.
            void Begin(St const& st, Player& p)
            {
                m_start.clear();
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    Creature* camel = Get(st.targets[i]);
                    Spot spot = { 0.0f, 0.0f, 0.0f };
                    if (camel)
                    {
                        spot.x = camel->Where().X();
                        spot.y = camel->Where().Y();
                        spot.z = camel->Where().Z();
                    }
                    m_start.push_back(spot);
                    if (camel)
                    {
                        camel->SetHealth(camel->GetMaxHealth());
                    }
                }
                PutPrecision(p);
                HalfMana(p);
                p.Casting().RemoveSpellCooldown(kThunderstorm, true);
            }

            /// Every Camel back at its place, the slow taken off it.
            void PutBack(St const& st, Player& p)
            {
                for (size_t i = 0; i < st.targets.size() && i < m_start.size(); ++i)
                {
                    Creature* camel = Get(st.targets[i]);
                    if (!camel)
                    {
                        continue;
                    }
                    camel->Auras().RemoveAurasDueToSpell(kSlow);
                    camel->NearTeleportTo(m_start[i].x, m_start[i].y, Ground(m_start[i].x, m_start[i].y, P0.z), camel->Where().Facing());
                }
                m_rec.Note("the Camels put back where they stood and the slow taken off them, " + std::string(p.Auras().HasAura(kThunderstormGlyph) ? "" : "no ") + "glyph held");
            }

            /// What the cast of step `cast` did, kept under the names of the step that reads it.
            void Read(St const& st, std::map<std::string, int64>& reads, Player& p, uint32 cast)
            {
                int64 knocked = 0;
                int64 slowed = 0;
                for (uint32 i = 0; i < kNear && i < st.targets.size() && i < m_start.size(); ++i)
                {
                    Creature* camel = Get(st.targets[i]);
                    knocked += camel && Moved(*camel, m_start[i]) ? 1 : 0;
                    slowed += camel && camel->Auras().GetSpellAuraHolder(kSlow, p.GetObjectGuid()) ? 1 : 0;
                }
                Creature* distant = st.targets.size() > kNear ? Get(st.targets[kNear]) : NULL;
                reads["knocked"] = knocked;
                reads["slowed"] = slowed;
                reads["farMoved"] = distant && m_start.size() > kNear && Moved(*distant, m_start[kNear]) ? 1 : 0;
                reads["farSlowed"] = distant && distant->Auras().GetSpellAuraHolder(kSlow, p.GetObjectGuid()) ? 1 : 0;
                reads["hits"] = int64(HitsIn(cast, cast, kThunderstorm));
                std::string const amounts = EnergizeAmounts(cast, kThunderstorm);
                uint32 const gained = amounts.empty() ? 0 : uint32(std::strtoul(amounts.c_str(), NULL, 10));
                uint32 const full = p.GetMaxPower(POWER_MANA);
                reads["mana"] = full ? int64((uint64(gained) * 100 + full / 2) / full) : -1;
                m_rec.Note("Thunderstorm hit " + std::to_string(reads["hits"]) + " Camels; " + std::to_string(knocked) + " of A, B and C moved more than 3 yards, " +
                           std::to_string(slowed) + " hold his slow; the Camel outside the radius " + (reads["farMoved"] ? "moved" : "stood still") + " and " +
                           (reads["farSlowed"] ? "is slowed" : "is not slowed") + "; he gained " + std::to_string(reads["mana"]) + " percent of his mana");
            }

            /// Whether `camel` stands more than three yards from `start`.
            static bool Moved(Creature const& camel, Spot const& start)
            {
                return camel.Where().DistanceTo(Geometry::Vector3(start.x, start.y, start.z)) > 3.0f;
            }

            std::vector<Spot> m_start;                    ///< where each Camel stood at the cast
        };
    }

    void RegisterShamanThunderstormScenarios(Runner& r)
    {
        r.Register(new ShamanThunderstorm());
    }
}
