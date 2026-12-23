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
#include "data/world/ObjectMgr.h"
#include "entities/player/inventory/InventoryMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanUtilityKit.cpp
 * @brief The utility kit (1744): Purge, Hex, Bind Elemental, Heroism with its lockout, Spiritwalker's Grace and the Glyph of
 * Unleashed Lightning, Water Walking and Water Breathing with their reagents and glyphs, Ancestral Focus on a delayed cast and
 * Reincarnation with the Glyph of Renewed Life, each judged against the client's rule.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the utility kit casts, holds and puts on the Camel, as prints.py writes them from the client
        /// data: Purge (370), Hex (51514), Bind Elemental (76780), Heroism (32182) with its lockout Exhaustion (57723),
        /// Spiritwalker's Grace (79206), Lightning Bolt (403), Water Walking (546), Water Breathing (131), Reincarnation (20608
        /// the passive, 21169 the cast), the glyphs Unleashed Lightning (101052), Water Walking (58057), Water Breathing (89646)
        /// and Renewed Life (58059), Ancestral Focus (89920), the magic buff the kit puts on the Camel (Power Word:
        /// Fortitude 79105: no resistance effect) and Hit Me (100446).
        std::vector<SpellPrint> const& UtilityKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 370: 26 fields, fnv a50e944d
                { 370, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51514: 72 fields, fnv e2d49f1b
                { 51514, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 13321 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 260 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 754 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 76780: 26 fields, fnv 67da24d9
                { 76780, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32182: 72 fields, fnv 9585b365
                { 32182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
                // 57723: 26 fields, fnv f73d524f
                { 57723, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79206: 26 fields, fnv 038e6603
                { 79206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 330 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 4611844348101790147 }, { "eff0.EffectSpellClassMask.Flags2", 270073984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 546: 26 fields, fnv 8edc8f48
                { 546, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 104 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 131: 26 fields, fnv 1a7cdd6d
                { 131, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 82 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 20608: 26 fields, fnv 33087cbd
                { 20608, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 21169: 26 fields, fnv 27d44ec1
                { 21169, { { "eff0.present", 1 }, { "eff0.Effect", 94 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 101052: 49 fields, fnv 08e402ec
                { 101052, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 330 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 58057: 26 fields, fnv 302a1b3b
                { 58057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 256 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 89646: 26 fields, fnv 915a7393
                { 89646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 256 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 1152921504606846976 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 58059: 26 fields, fnv 50efc3d7
                { 58059, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 256 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 89920: 26 fields, fnv 0ef9161f
                { 89920, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 158329674402243 }, { "eff0.EffectSpellClassMask.Flags2", 1114240 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79105: 26 fields, fnv 11c93ce8
                { 79105, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1744 `shaman-utility-kit`: the plain stage (no talents) at 3000 spell power with his crit at none, a friend in his group
         * 20 yards from him, a Camel 10 yards ahead and a second target, a Burning Treant (creature 53832: type Elemental, level 85 with class-level stats (expansion 3),
         * rank 0, no mechanic immunity, faction 14, no spells and no AI, set at level 85), 5 yards beside the Camel, both with Hit
         * Me (100446) so that no spell of his misses them. He holds an Ankh (17030), a Fish Oil (17058) and a Shiny Fish Scales
         * (17057) in his bags. Thirty-four steps, each acting at its start; what an act did is read in the act of the step after it or at
         * its read, and every cast is made as the cast handler makes it (his client's cast):
         *  0. the stage (1.5 s);
         *  1. a magic buff (Power Word: Fortitude 79105, which holds no resistance effect, so that Purge meets no
         *     resist roll) put on the Camel by call, Purge cast at it (2.5 s);
         *  2. Hex cast at the Camel (3 s: a 1.5 s cast); 3. Hex read, then cast again with its 45 s cooldown running, and taken off (2.5 s);
         *  4. Bind Elemental cast at the Camel, a beast (2.5 s: refused); 5. Bind Elemental at the Burning Treant (2.5 s);
         *  6. Bind read, then Lightning Bolt triggered at the elemental (2.5 s);
         *  7. Heroism (2.5 s); 8. Heroism read on him and on the friend, taken off both, cast again with its cooldown taken off by
         *     call (2.5 s);
         *  9. Lightning Bolt cast while his client's movement word says he moves forward (3.2 s: printed, not judged: #941);
         *  10. Lightning Bolt cast standing (1 s); 11. he is moved a yard inside the cast (3.2 s: the cast is cancelled); 12. he is put back,
         *     Spiritwalker's Grace (2 s); 13-14. the same bolt and move (lands); 15-16. he is put back, the grace off, the Glyph of
         *     Unleashed Lightning (101052) put on him by call, the same bolt and move (lands); 17. he is put back, the glyph taken off (1.5 s);
         *  18. Water Walking cast as his client casts it, with the Fish Oil in his bags; 19. read, the aura taken off, cast again with
         *     no Fish Oil (refused); 20. the Glyph of Water Walking (58057) put on him, cast again (lands); 21. read, the aura and the
         *     glyph taken off (2.5 s each);
         *  22-25. the same for Water Breathing (131), the Shiny Fish Scales and the Glyph of Water Breathing (89646);
         *  26. Lightning Bolt cast (1 s); 27. the Camel's swings at him one second into the cast (3.3 s); 28-29. the same with
         *     Ancestral Focus (89920) taken off him by call;
         *  30. Reincarnation read with the Ankh in his bags; 31. the Ankh taken from his bags, read again; 32. the Glyph of Renewed
         *     Life (58059) put on him, read (1.5 s each); 33. a blow that kills him, the resurrection spell his death set read at once.
         *
         * Nine keys (OK when every one holds):
         *  purge: Purge's effect is a magic dispel and takes the Camel's magic buff off;
         *  hex: Hex turns the Camel into one of the models of the creature its transform names (13321) with the pacify-silence effect for 60 000 ms, and its 45 s
         *    cooldown refuses a second cast (NOT_READY);
         *  bind: Bind Elemental is refused at the Camel (a beast) and stuns the elemental for 50 000 ms (MOD_STUN), the stun gone
         *    after a Lightning Bolt's hit;
         *  heroism: Heroism's 30 percent melee haste and casting speed on him and the friend for 40 000 ms, Exhaustion (57723) on
         *    both for 600 000 ms, and a second Heroism lands on neither;
         *  grace: a Lightning Bolt moved a yard inside its cast is cancelled (no SPELL_GO, no hit), lands with Spiritwalker's Grace and
         *    with the Glyph of Unleashed Lightning;
         *  walking, breathing: the cast with the reagent gives the aura for 600 000 ms and takes the reagent, with none it is
         *    refused (REAGENTS), with the minor glyph it lands with none;
         *  focus: the Camel's swing a second into a Lightning Bolt delays it by 150 ms with Ancestral Focus (500 ms less its 70
         *    percent) and by 500 ms without it;
         *  reincarnation: the resurrection spell is 21169 with the Ankh in his bags, 0 with neither the Ankh nor the glyph, and 21169
         *    with the Glyph of Renewed Life; the one set at his death (PLAYER_SELF_RES_SPELL) is 21169.
         *
         * `utilityKit`: `utilityKit=<ok|off>,keys=<n>/9,off=<the keys that failed, joined by +, or ->`. OK at
         * `utilityKit=ok,keys=9/9,off=-` on both trees (nothing of it is changed by the wave); a key off on the master names a defect.
         */
        class ShamanUtilityKit : public ShamanProofScenario
        {
        public:
            ShamanUtilityKit() : ShamanProofScenario("shaman-utility-kit", 1744, "utilityKit") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kPurge, kHex, kBind, kHeroism, kGrace, kLightningBolt, kWaterWalking, kWaterBreathing, kReincarnationPassive };
            }

            bool TakesDamage() const override { return true; }
            bool Dies() const override { return true; }
            uint32 TargetAura() const override { return kHitMe; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, kElementalBeside } }; }
            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override { return std::make_pair(kElementalEntry, uint32(85)); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), UtilityKitPrints().begin(), UtilityKitPrints().end());
                return prints;
            }

            /// The friend of his group, the three items in his bags.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kFriendYards);
                m_items = GiveItem(&p, kAnkh) && GiveItem(&p, kFishOil) && GiveItem(&p, kFishScales);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + " in his group; the Ankh, the Fish Oil and the Shiny Fish Scales " +
                           (m_items ? "in his bags" : "not all given"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps - 1; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                steps.push_back(Blow(kLethal, SPELL_SCHOOL_MASK_NORMAL, kBlowMs));
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* elemental = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (atRead)
                {
                    ReadAfterAct(k, reads, *p, camel, elemental);
                    return;
                }
                reads["ran"] = 1;
                Player* a = Friend();
                switch (k)
                {
                    case kStageStep:
                        ReadTheStage(*p, a, camel, elemental, reads);
                        break;
                    case kPurgeStep:
                        PutAura(camel, kMagicBuff, camel);
                        reads["before"] = Holds(camel, kMagicBuff);
                        p->Casting().RemoveSpellCooldown(kPurge, true);
                        reads["cast"] = int64(CastAsHandler(p, kPurge, camel, uint8(k + 1)));
                        m_rec.Note("a magic buff put on the Camel (" + std::string(reads["before"] ? "held" : "not held") + "), Purge cast at it");
                        break;
                    case kHexStep:
                        reads["native"] = int64(camel->GetDisplayId());
                        p->Casting().RemoveSpellCooldown(kHex, true);
                        reads["cast"] = int64(CastAsHandler(p, kHex, camel, uint8(k + 1)));
                        break;
                    case kHexReadStep:
                        ReadHex(*camel, reads);
                        reads["cast"] = int64(CastAsHandler(p, kHex, camel, uint8(k + 1)));
                        camel->Auras().RemoveAurasDueToSpell(kHex);
                        m_rec.Note("Hex read, cast again with its cooldown running, taken off the Camel");
                        break;
                    case kBindCamelStep:
                        reads["cast"] = int64(CastAsHandler(p, kBind, camel, uint8(k + 1)));
                        break;
                    case kBindStep:
                        reads["camelHolds"] = Holds(camel, kBind);
                        reads["cast"] = elemental ? int64(CastAsHandler(p, kBind, elemental, uint8(k + 1))) : 0;
                        break;
                    case kBindReadStep:
                        if (elemental)
                        {
                            ReadBind(*elemental, reads);
                            p->CastSpell(elemental, kLightningBolt, true);
                        }
                        m_rec.Note("Bind Elemental read, Lightning Bolt at the elemental, triggered");
                        break;
                    case kHeroismStep:
                        // the stun after the bolt, read now: the bolt (speed 35) lands some 320 ms after its cast, past the step's read
                        reads["bindAfter"] = Holds(elemental, kBind);
                        p->Casting().RemoveSpellCooldown(kHeroism, true);
                        reads["cast"] = int64(CastAsHandler(p, kHeroism, p, uint8(k + 1)));
                        break;
                    case kHeroismReadStep:
                        ReadHeroism(*p, a, reads);
                        p->Auras().RemoveAurasDueToSpell(kHeroism);
                        if (a)
                        {
                            a->Auras().RemoveAurasDueToSpell(kHeroism);
                        }
                        p->Casting().RemoveSpellCooldown(kHeroism, true);
                        reads["cast"] = int64(CastAsHandler(p, kHeroism, p, uint8(k + 1)));
                        m_rec.Note("Heroism read, taken off him and the friend, cast again with its cooldown taken off by call");
                        break;
                    case kMovingStep:
                        // a cast started on the move: the server refuses none of it (#941's fourth row); the result is printed, not judged
                        MoveAndCast(*p, *camel, k, reads);
                        break;
                    case kPlainCastStep:
                    case kGraceCastStep:
                    case kGlyphCastStep:
                        PutBack(*p);
                        if (k == kGlyphCastStep)
                        {
                            p->Auras().RemoveAurasDueToSpell(kGrace);
                            PutAura(p, kUnleashedGlyph, p);
                        }
                        reads["graceHeld"] = Holds(p, kGrace);
                        reads["glyphHeld"] = Holds(p, kUnleashedGlyph);
                        reads["cast"] = int64(CastAsHandler(p, kLightningBolt, camel, uint8(k + 1)));
                        m_rec.Note(std::string("Lightning Bolt cast standing: the grace ") + (reads["graceHeld"] ? "held" : "gone") + ", the glyph " + (reads["glyphHeld"] ? "held" : "gone"));
                        break;
                    case kPlainMoveStep:
                    case kGraceMoveStep:
                    case kGlyphMoveStep:
                        MoveHim(*p, reads);
                        break;
                    case kGraceStep:
                        PutBack(*p);
                        p->Casting().RemoveSpellCooldown(kGrace, true);
                        reads["cast"] = int64(CastAsHandler(p, kGrace, p, uint8(k + 1)));
                        break;
                    case kGlyphOffStep:
                        PutBack(*p);
                        p->Auras().RemoveAurasDueToSpell(kUnleashedGlyph);
                        break;
                    case kWalkingStep:
                        reads["reagent"] = p->GetInventoryMgr().HasItemCount(kFishOil, 1) ? 1 : 0;
                        reads["cast"] = int64(CastAsClient(p, kWaterWalking, p, uint8(k + 1)));
                        break;
                    case kWalkingReadStep:
                        reads["holds"] = Holds(p, kWaterWalking);
                        reads["max"] = AuraMax(*p, kWaterWalking);
                        reads["effect"] = AuraName(*p, kWaterWalking);
                        reads["reagent"] = p->GetInventoryMgr().HasItemCount(kFishOil, 1) ? 1 : 0;
                        p->Auras().RemoveAurasDueToSpell(kWaterWalking);
                        reads["cast"] = int64(CastAsClient(p, kWaterWalking, p, uint8(k + 1)));
                        break;
                    case kWalkingGlyphStep:
                        reads["heldAfterRefusal"] = Holds(p, kWaterWalking);
                        PutAura(p, kWalkingGlyph, p);
                        reads["glyphHeld"] = Holds(p, kWalkingGlyph);
                        reads["cast"] = int64(CastAsClient(p, kWaterWalking, p, uint8(k + 1)));
                        break;
                    case kWalkingEndStep:
                        reads["holds"] = Holds(p, kWaterWalking);
                        reads["reagent"] = p->GetInventoryMgr().HasItemCount(kFishOil, 1) ? 1 : 0;
                        p->Auras().RemoveAurasDueToSpell(kWaterWalking);
                        p->Auras().RemoveAurasDueToSpell(kWalkingGlyph);
                        break;
                    case kBreathingStep:
                        reads["reagent"] = p->GetInventoryMgr().HasItemCount(kFishScales, 1) ? 1 : 0;
                        reads["cast"] = int64(CastAsClient(p, kWaterBreathing, p, uint8(k + 1)));
                        break;
                    case kBreathingReadStep:
                        reads["holds"] = Holds(p, kWaterBreathing);
                        reads["max"] = AuraMax(*p, kWaterBreathing);
                        reads["effect"] = AuraName(*p, kWaterBreathing);
                        reads["reagent"] = p->GetInventoryMgr().HasItemCount(kFishScales, 1) ? 1 : 0;
                        p->Auras().RemoveAurasDueToSpell(kWaterBreathing);
                        reads["cast"] = int64(CastAsClient(p, kWaterBreathing, p, uint8(k + 1)));
                        break;
                    case kBreathingGlyphStep:
                        reads["heldAfterRefusal"] = Holds(p, kWaterBreathing);
                        PutAura(p, kBreathingGlyph, p);
                        reads["glyphHeld"] = Holds(p, kBreathingGlyph);
                        reads["cast"] = int64(CastAsClient(p, kWaterBreathing, p, uint8(k + 1)));
                        break;
                    case kBreathingEndStep:
                        reads["holds"] = Holds(p, kWaterBreathing);
                        reads["reagent"] = p->GetInventoryMgr().HasItemCount(kFishScales, 1) ? 1 : 0;
                        p->Auras().RemoveAurasDueToSpell(kWaterBreathing);
                        p->Auras().RemoveAurasDueToSpell(kBreathingGlyph);
                        break;
                    case kFocusCastStep:
                    case kNoFocusCastStep:
                        FocusCast(*p, *camel, k, reads);
                        break;
                    case kFocusSwingStep:
                    case kNoFocusSwingStep:
                        for (uint32 swing = 0; swing < kFocusSwings; ++swing)
                        {
                            p->SetHealth(p->GetMaxHealth());
                            camel->Combat().AttackerStateUpdate(p);
                        }
                        m_rec.Note(U(kFocusSwings) + " swings of the Camel at him, a second into his cast");
                        break;
                    case kRebornWithStep:
                        reads["spell"] = int64(p->GetResurrectionSpellId());
                        reads["ankh"] = p->GetInventoryMgr().HasItemCount(kAnkh, 1) ? 1 : 0;
                        m_rec.Note("his resurrection spell with the Ankh in his bags: " + std::to_string(reads["spell"]));
                        break;
                    case kRebornNoneStep:
                        p->DestroyItemCount(kAnkh, 100, true);
                        p->Auras().RemoveAurasDueToSpell(kRenewedLifeGlyph);
                        reads["ankh"] = p->GetInventoryMgr().HasItemCount(kAnkh, 1) ? 1 : 0;
                        reads["spell"] = int64(p->GetResurrectionSpellId());
                        m_rec.Note("the Ankh taken from his bags, the glyph off: his resurrection spell " + std::to_string(reads["spell"]));
                        break;
                    case kRebornGlyphStep:
                        PutAura(p, kRenewedLifeGlyph, p);
                        reads["glyphHeld"] = Holds(p, kRenewedLifeGlyph);
                        reads["spell"] = int64(p->GetResurrectionSpellId());
                        m_rec.Note("the Glyph of Renewed Life put on him: his resurrection spell " + std::to_string(reads["spell"]));
                        break;
                    case kDeathStep:
                        reads["dead"] = p->IsAlive() ? 0 : 1;
                        reads["selfRes"] = int64(p->GetUInt32Value(PLAYER_SELF_RES_SPELL));
                        m_rec.Note(std::string("the blow: he is ") + (reads["dead"] ? "dead" : "alive") + ", the resurrection spell his death set " + std::to_string(reads["selfRes"]));
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friend, the elemental, the three items or his spells were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("purge", PurgeKey(st, detail)));
                keys.push_back(std::make_pair("hex", HexKey(st, detail)));
                keys.push_back(std::make_pair("bind", BindKey(st, detail)));
                keys.push_back(std::make_pair("heroism", HeroismKey(st, detail)));
                keys.push_back(std::make_pair("grace", GraceKey(st, detail)));
                keys.push_back(std::make_pair("walking", ReagentKey(st, kWalkingStep, kWaterWalking, kWaterWalkAura, "walking", detail)));
                keys.push_back(std::make_pair("breathing", ReagentKey(st, kBreathingStep, kWaterBreathing, kWaterBreathAura, "breathing", detail)));
                keys.push_back(std::make_pair("focus", FocusKey(st, detail)));
                keys.push_back(std::make_pair("reincarnation", RebornKey(st, detail)));
                return KitLine("utilityKit", keys, detail);
            }

        private:
            static constexpr uint32 kPurge = 370;
            static constexpr uint32 kHex = 51514;
            static constexpr uint32 kBind = 76780;
            static constexpr uint32 kHeroism = 32182;
            static constexpr uint32 kExhaustion = 57723;
            static constexpr uint32 kGrace = 79206;
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kWaterWalking = 546;
            static constexpr uint32 kWaterBreathing = 131;
            static constexpr uint32 kReincarnationPassive = 20608;
            static constexpr uint32 kUnleashedGlyph = 101052;
            static constexpr uint32 kWalkingGlyph = 58057;
            static constexpr uint32 kBreathingGlyph = 89646;
            static constexpr uint32 kRenewedLifeGlyph = 58059;
            static constexpr uint32 kAncestralFocus = 89920;
            static constexpr uint32 kMagicBuff = 79105;                ///< Power Word: Fortitude (no resistance)
            static constexpr uint32 kHitMe = 100446;
            static constexpr uint32 kAnkh = 17030;
            static constexpr uint32 kFishOil = 17058;
            static constexpr uint32 kFishScales = 17057;
            static constexpr uint32 kElementalEntry = 53832;           ///< Burning Treant: type Elemental, level 85 with class-level stats (expansion 3), rank 0, no mechanic immunity, faction 14, no AI, no spells
            static constexpr float kElementalBeside = 5.0f;
            static constexpr float kFriendYards = 20.0f;
            static constexpr uint32 kWaterWalkAura = 104;              ///< SPELL_AURA_WATER_WALK
            static constexpr uint32 kWaterBreathAura = 82;             ///< SPELL_AURA_WATER_BREATHING
            static constexpr uint32 kHexCreature = 13321;               ///< Hex's transform aura names this creature entry (a Small Frog), not a display
            static constexpr uint32 kFocusSwings = 3;
            static constexpr float kMoveYards = 1.0f;
            static constexpr uint32 kLethal = 1000000000;
            static constexpr uint32 kBlowMs = 1000;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kPurgeStep = 1;
            static constexpr uint32 kHexStep = 2;
            static constexpr uint32 kHexReadStep = 3;
            static constexpr uint32 kBindCamelStep = 4;
            static constexpr uint32 kBindStep = 5;
            static constexpr uint32 kBindReadStep = 6;
            static constexpr uint32 kHeroismStep = 7;
            static constexpr uint32 kHeroismReadStep = 8;
            static constexpr uint32 kMovingStep = 9;                   ///< a cast started on the move: printed, not judged (#941)
            static constexpr uint32 kPlainCastStep = 10;               ///< Lightning Bolt cast standing, no grace
            static constexpr uint32 kPlainMoveStep = 11;               ///< he is moved a yard inside the cast
            static constexpr uint32 kGraceStep = 12;                   ///< he is put back, Spiritwalker's Grace cast
            static constexpr uint32 kGraceCastStep = 13;
            static constexpr uint32 kGraceMoveStep = 14;
            static constexpr uint32 kGlyphCastStep = 15;               ///< he is put back, the grace off, the glyph on, the cast
            static constexpr uint32 kGlyphMoveStep = 16;
            static constexpr uint32 kGlyphOffStep = 17;                ///< he is put back, the glyph off
            static constexpr uint32 kWalkingStep = 18;
            static constexpr uint32 kWalkingReadStep = 19;
            static constexpr uint32 kWalkingGlyphStep = 20;
            static constexpr uint32 kWalkingEndStep = 21;
            static constexpr uint32 kBreathingStep = 22;
            static constexpr uint32 kBreathingReadStep = 23;
            static constexpr uint32 kBreathingGlyphStep = 24;
            static constexpr uint32 kBreathingEndStep = 25;
            static constexpr uint32 kFocusCastStep = 26;
            static constexpr uint32 kFocusSwingStep = 27;
            static constexpr uint32 kNoFocusCastStep = 28;
            static constexpr uint32 kNoFocusSwingStep = 29;
            static constexpr uint32 kRebornWithStep = 30;
            static constexpr uint32 kRebornNoneStep = 31;
            static constexpr uint32 kRebornGlyphStep = 32;
            static constexpr uint32 kDeathStep = 33;
            static constexpr uint32 kSteps = 34;
            /// How long each step lasts; the last is the blow's, the framework's own. A cast is a step of 1 s and the step after it (3.2 s) is
            /// the one inside the cast's 2.5 s, where he is moved.
            static constexpr uint32 kStepMs[kSteps - 1] = { 1500, 2500, 3000, 2500, 2500, 2500, 2500, 2500, 2500, 3200, 1000, 3200, 2000, 1000, 3200, 1000, 3200, 1500,
                                                             2500, 2500, 2500, 2500, 2500, 2500, 2500, 2500, 1000, 3300, 1000, 3300, 1500, 1500, 1500 };

            bool m_staged = false;
            bool m_items = false;

            /// What the stage holds: the friend, the second target and its type, the items, the spells, the pushback aura.
            void ReadTheStage(Player& p, Player* a, Creature* camel, Creature* elemental, std::map<std::string, int64>& reads)
            {
                reads["friend"] = a && m_staged && a->GetGroup() == m_group.get() ? 1 : 0;
                reads["elemental"] = elemental && elemental->GetEntry() == kElementalEntry && (elemental->GetCreatureInfo()->CreatureType == CREATURE_TYPE_ELEMENTAL) ? 1 : 0;
                reads["hitMe"] = Holds(camel, kHitMe) && Holds(elemental, kHitMe) ? 1 : 0;
                reads["items"] = m_items ? 1 : 0;
                reads["spells"] = p.HasActiveSpell(kHex) && p.HasActiveSpell(kBind) && p.HasActiveSpell(kHeroism) && p.HasActiveSpell(kGrace) && p.HasActiveSpell(kWaterWalking) &&
                                  p.HasSpell(kReincarnationPassive) ? 1 : 0;
                reads["focusHeld"] = Holds(&p, kAncestralFocus);
                if (!reads["focusHeld"])
                {
                    PutAura(&p, kAncestralFocus, &p);
                }
                reads["focus"] = Holds(&p, kAncestralFocus);
                SpellEntry const* purge = sSpellStore.LookupEntry(kPurge);
                SpellEffectEntry const* effect = purge ? purge->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                reads["purgeData"] = effect && effect->Effect == SPELL_EFFECT_DISPEL && effect->EffectMiscValue_0 == DISPEL_MAGIC ? 1 : 0;
                reads["ok"] = reads["friend"] == 1 && reads["elemental"] == 1 && reads["hitMe"] == 1 && reads["items"] == 1 && reads["spells"] == 1 && reads["focus"] == 1 &&
                              reads["purgeData"] == 1 ? 1 : 0;
                m_rec.Note(std::string("the friend ") + (reads["friend"] ? "in" : "not in") + " his group; the second target " + (reads["elemental"] ? "an elemental" : "not an elemental") +
                           "; Hit Me on both " + (reads["hitMe"] ? "held" : "not held") + "; his spells " + (reads["spells"] ? "known" : "not all known") + "; Ancestral Focus " +
                           (reads["focusHeld"] ? "held" : (reads["focus"] ? "put by call" : "absent")) + "; Purge's effect " + (reads["purgeData"] ? "a magic dispel" : "not a magic dispel"));
            }

            /// What `reads` holds under `name`; 0 for none.
            static int64 Kept0(std::map<std::string, int64> const& reads, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = reads.find(name);
                return i == reads.end() ? 0 : i->second;
            }

            /// The maximum duration of `unit`'s holder of `spell`; -1 for none.
            static int64 AuraMax(Unit& unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit.Auras().GetSpellAuraHolder(spell);
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// The aura type of effect 0 of `unit`'s holder of `spell`; -1 for none.
            static int64 AuraName(Unit& unit, uint32 spell)
            {
                Aura const* aura = unit.Auras().GetAura(spell, EFFECT_INDEX_0);
                return aura ? int64(aura->GetModifier()->m_auraname) : -1;
            }

            /// His client's movement word set to moving forward, as the framework's moving cast sets it.
            void MoveOn(Player& p)
            {
                MovementInfo moving = p.ClientStatus();
                m_word = uint32(moving.GetMovementFlags());
                moving.SetMovementFlags(MovementFlags(m_word | MOVEFLAG_FORWARD));
                p.AcceptClientStatus(moving);
            }

            /// His client's movement word put back as it was.
            void MoveOff(Player& p)
            {
                MovementInfo before = p.ClientStatus();
                before.SetMovementFlags(MovementFlags(m_word));
                p.AcceptClientStatus(before);
            }

            /// He is moved a yard along +y inside a cast, as a move of his own would move him (Map::PlayerRelocation puts his Where() at once; a
            /// staged player is not moved by NearTeleportTo): the place before and after, in hundredths of a yard, and the cast he is in.
            void MoveHim(Player& p, std::map<std::string, int64>& reads)
            {
                m_x = p.Where().X();
                m_y = p.Where().Y();
                m_z = p.Where().Z();
                m_o = p.Where().Facing();
                reads["castBefore"] = p.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) ? 1 : 0;
                p.GetMap()->PlayerRelocation(&p, m_x, m_y + kMoveYards, m_z, m_o);
                reads["moved"] = std::fabs(p.Where().Y() - m_y) > 0.5f * kMoveYards ? 1 : 0;
                m_moved = true;
                m_rec.Note("he is moved from y " + std::to_string(int64(std::lround(m_y * 100.0f))) + " to " + std::to_string(int64(std::lround(p.Where().Y() * 100.0f))) +
                           " hundredths inside his cast (the cast was " + (reads["castBefore"] ? "running" : "not running") + ")");
            }

            /// He is put back where MoveHim found him, and the cast he is left in is printed.
            void PutBack(Player& p)
            {
                if (!m_moved)
                {
                    return;
                }
                m_moved = false;
                p.GetMap()->PlayerRelocation(&p, m_x, m_y, m_z, m_o);
                m_rec.Note(std::string("he is put back at his place; a cast of his is ") + (p.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) ? "still running" : "over"));
            }

            /// How many SMSG_SPELL_GO packets of `spell` (or, for any other opcode, packets of it) step k's windows hold.
            uint32 PacketsIn(uint32 k, uint16 opcode, uint32 spell) const
            {
                uint32 count = 0;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], opcode);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        std::string text;
                        uint32 got = 0;
                        if (opcode != SMSG_SPELL_GO)
                        {
                            ++count;
                        }
                        else if (!seen[i]->payload.empty() && Trace::DecodeSpellCast(true, &seen[i]->payload[0], seen[i]->payload.size(), m_rec.Roles(), text) &&
                                 sscanf(text.c_str(), "spell=%u", &got) == 1 && got == spell)
                        {
                            ++count;
                        }
                    }
                }
                return count;
            }

            /// The Lightning Bolt cast with his movement word forward; the word is put back at the step's read.
            void MoveAndCast(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                MoveOn(p);
                reads["moving"] = p.isMoving() ? 1 : 0;
                reads["graceHeld"] = Holds(&p, kGrace);
                reads["glyphHeld"] = Holds(&p, kUnleashedGlyph);
                reads["cast"] = int64(CastAsHandler(&p, kLightningBolt, &camel, uint8(k + 1)));
                m_rec.Note(std::string("his client's movement word forward: ") + (reads["moving"] ? "moving" : "not moving") + "; the grace " + (reads["graceHeld"] ? "held" : "gone") +
                           ", the glyph " + (reads["glyphHeld"] ? "held" : "gone") + "; Lightning Bolt cast");
            }

            /// Lightning Bolt cast at the Camel with Ancestral Focus held, or taken off him by call at the second.
            void FocusCast(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                if (k == kNoFocusCastStep)
                {
                    p.Auras().RemoveAurasDueToSpell(kAncestralFocus);
                }
                reads["focusHeld"] = Holds(&p, kAncestralFocus);
                reads["cast"] = int64(CastAsHandler(&p, kLightningBolt, &camel, uint8(k + 1)));
                m_rec.Note(std::string("Lightning Bolt cast, Ancestral Focus ") + (reads["focusHeld"] ? "held" : "taken off him"));
            }

            /// Hex on the Camel: its holder, its transform and its display, its pacify-silence, its duration.
            void ReadHex(Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["holds"] = Holds(&camel, kHex);
                reads["max"] = AuraMax(camel, kHex);
                reads["transform"] = AuraName(camel, kHex);
                Aura const* second = camel.Auras().GetAura(kHex, EFFECT_INDEX_1);
                reads["silence"] = second ? int64(second->GetModifier()->m_auraname) : -1;
                reads["display"] = int64(camel.GetDisplayId());
                Aura const* first = camel.Auras().GetAura(kHex, EFFECT_INDEX_0);
                reads["misc"] = first ? int64(first->GetModifier()->m_miscvalue) : -1;
                // the transform names a creature entry; the engine gives the Camel one of that creature's models
                CreatureInfo const* frog = ObjectMgr::GetCreatureTemplate(kHexCreature);
                reads["inModels"] = 0;
                for (size_t i = 0; frog && i < std::size(frog->ModelId); ++i)
                {
                    if (frog->ModelId[i] && int64(frog->ModelId[i]) == reads["display"])
                    {
                        reads["inModels"] = 1;
                    }
                }
                m_rec.Note("Hex on the Camel: " + std::string(reads["holds"] ? "held" : "not held") + " for " + std::to_string(reads["max"]) + " ms, effect 0 type " + std::to_string(reads["transform"]) +
                           " naming creature " + std::to_string(reads["misc"]) + ", effect 1 type " + std::to_string(reads["silence"]) + ", display " + std::to_string(reads["display"]) +
                           " (the Camel's own " + std::to_string(Kept0(reads, "native")) + ")");
            }

            /// Bind Elemental on the elemental: its holder, its stun, its duration.
            void ReadBind(Creature& elemental, std::map<std::string, int64>& reads)
            {
                reads["holds"] = Holds(&elemental, kBind);
                reads["max"] = AuraMax(elemental, kBind);
                reads["effect"] = AuraName(elemental, kBind);
                m_rec.Note("Bind Elemental on the elemental: " + std::string(reads["holds"] ? "held" : "not held") + " for " + std::to_string(reads["max"]) + " ms, effect 0 type " + std::to_string(reads["effect"]));
            }

            /// Heroism on him and on the friend: the holders, the amounts of its haste and its casting speed, the durations, Exhaustion.
            void ReadHeroism(Player& p, Player* a, std::map<std::string, int64>& reads)
            {
                reads["him"] = Holds(&p, kHeroism);
                reads["friend"] = Holds(a, kHeroism);
                reads["himHaste"] = AmountOf(&p, kHeroism, EFFECT_INDEX_0);
                reads["himCast"] = AmountOf(&p, kHeroism, EFFECT_INDEX_2);
                reads["friendHaste"] = AmountOf(a, kHeroism, EFFECT_INDEX_0);
                reads["friendCast"] = AmountOf(a, kHeroism, EFFECT_INDEX_2);
                reads["himMax"] = AuraMax(p, kHeroism);
                reads["friendMax"] = a ? AuraMax(*a, kHeroism) : -1;
                reads["himEx"] = Holds(&p, kExhaustion);
                reads["friendEx"] = Holds(a, kExhaustion);
                reads["himExMax"] = AuraMax(p, kExhaustion);
                reads["friendExMax"] = a ? AuraMax(*a, kExhaustion) : -1;
                m_rec.Note("Heroism on him " + std::to_string(reads["him"]) + " (haste " + std::to_string(reads["himHaste"]) + ", casting " + std::to_string(reads["himCast"]) + ", " + std::to_string(reads["himMax"]) +
                           " ms), on the friend " + std::to_string(reads["friend"]) + " (" + std::to_string(reads["friendHaste"]) + ", " + std::to_string(reads["friendCast"]) + ", " + std::to_string(reads["friendMax"]) +
                           " ms); Exhaustion " + std::to_string(reads["himEx"]) + "/" + std::to_string(reads["friendEx"]) + " for " + std::to_string(reads["himExMax"]) + "/" + std::to_string(reads["friendExMax"]) + " ms");
            }

            /// What a step left, read 0.3 s into it: the Camel's buff after Purge, the elemental's stun after the bolt, the second Heroism, and
            /// the movement word put back.
            void ReadAfterAct(uint32 k, std::map<std::string, int64>& reads, Player& p, Creature* camel, Creature* /*elemental*/)
            {
                reads["read"] = 1;
                if (k == kPurgeStep)
                {
                    reads["after"] = Holds(camel, kMagicBuff);
                }
                if (k == kHeroismReadStep)
                {
                    reads["himAgain"] = Holds(&p, kHeroism);
                    reads["friendAgain"] = Holds(Friend(), kHeroism);
                    reads["himExAgain"] = Holds(&p, kExhaustion);
                    reads["friendExAgain"] = Holds(Friend(), kExhaustion);
                }
                if (k == kMovingStep)
                {
                    MoveOff(p);
                }
            }

            /// Purge: the data's magic dispel, the buff put on the Camel and gone after the cast.
            bool PurgeKey(St const& st, std::string& detail) const
            {
                bool const ok = Kept(st, kStageStep, "purgeData") == 1 && Kept(st, kPurgeStep, "before") == 1 && Kept(st, kPurgeStep, "cast") == int64(kPurge) && Kept(st, kPurgeStep, "after") == 0;
                detail += std::string(detail.empty() ? "" : "; ") + "purge: the Camel's magic buff " + (Kept(st, kPurgeStep, "before") ? "held" : "not held") + " before Purge and " +
                          (Kept(st, kPurgeStep, "after") ? "still held" : "gone") + " after";
                return ok;
            }

            /// Hex: the transform, its display, the pacify-silence, 60 000 ms, the second cast refused with its cooldown running.
            bool HexKey(St const& st, std::string& detail) const
            {
                int32 const again = CastFailedResult(kHexReadStep, kHex);
                bool const ok = Kept(st, kHexStep, "cast") == int64(kHex) && Kept(st, kHexReadStep, "holds") == 1 && Kept(st, kHexReadStep, "max") == 60000 &&
                                Kept(st, kHexReadStep, "transform") == int64(SPELL_AURA_TRANSFORM) && Kept(st, kHexReadStep, "silence") == int64(SPELL_AURA_MOD_PACIFY_SILENCE) &&
                                Kept(st, kHexReadStep, "misc") == int64(kHexCreature) && Kept(st, kHexReadStep, "inModels") == 1 &&
                                Kept(st, kHexReadStep, "display") != Kept(st, kHexStep, "native") && again == int32(SPELL_FAILED_NOT_READY);
                detail += "; hex: held " + std::to_string(Kept(st, kHexReadStep, "holds")) + " for " + std::to_string(Kept(st, kHexReadStep, "max")) + " ms, effect types " +
                          std::to_string(Kept(st, kHexReadStep, "transform")) + "/" + std::to_string(Kept(st, kHexReadStep, "silence")) + ", display " + std::to_string(Kept(st, kHexReadStep, "display")) +
                          " (the Camel's own " + std::to_string(Kept(st, kHexStep, "native")) + "; one of creature " + U(kHexCreature) + "'s models: " +
                          (Kept(st, kHexReadStep, "inModels") ? "yes" : "no") + ", the aura names " + std::to_string(Kept(st, kHexReadStep, "misc")) + "), the second cast refused with result " + std::to_string(again);
                return ok;
            }

            /// Bind Elemental: refused at the Camel, a beast; the stun on the elemental for 50 000 ms, gone after a bolt.
            bool BindKey(St const& st, std::string& detail) const
            {
                int32 const beast = CastFailedResult(kBindCamelStep, kBind);
                bool const ok = beast == int32(SPELL_FAILED_BAD_TARGETS) && Kept(st, kBindStep, "camelHolds") == 0 && Kept(st, kBindStep, "cast") == int64(kBind) && Kept(st, kBindReadStep, "holds") == 1 &&
                                Kept(st, kBindReadStep, "max") == 50000 && Kept(st, kBindReadStep, "effect") == int64(SPELL_AURA_MOD_STUN) && Kept(st, kHeroismStep, "bindAfter") == 0;
                detail += "; bind: refused at the Camel with result " + std::to_string(beast) + ", the stun on the elemental " + std::to_string(Kept(st, kBindReadStep, "holds")) + " for " +
                          std::to_string(Kept(st, kBindReadStep, "max")) + " ms (effect type " + std::to_string(Kept(st, kBindReadStep, "effect")) + "), after the bolt " + std::to_string(Kept(st, kHeroismStep, "bindAfter"));
                return ok;
            }

            /// Heroism: the haste and the casting speed, 40 000 ms, Exhaustion for 600 000 ms on both, a second cast landing on neither.
            bool HeroismKey(St const& st, std::string& detail) const
            {
                uint32 const k = kHeroismReadStep;
                bool const him = Kept(st, k, "him") == 1 && Kept(st, k, "himHaste") == kHaste && Kept(st, k, "himCast") == kHaste && Kept(st, k, "himMax") == 40000 &&
                                 Kept(st, k, "himEx") == 1 && Kept(st, k, "himExMax") == 600000;
                bool const friendOk = Kept(st, k, "friend") == 1 && Kept(st, k, "friendHaste") == kHaste && Kept(st, k, "friendCast") == kHaste && Kept(st, k, "friendMax") == 40000 &&
                                      Kept(st, k, "friendEx") == 1 && Kept(st, k, "friendExMax") == 600000;
                bool const second = Kept(st, k, "himAgain") == 0 && Kept(st, k, "friendAgain") == 0 && Kept(st, k, "himExAgain") == 1 && Kept(st, k, "friendExAgain") == 1;
                detail += "; heroism: on him " + std::string(him ? "as wanted" : "NOT as wanted") + ", on the friend " + (friendOk ? "as wanted" : "NOT as wanted") + ", a second cast landing on him " +
                          std::to_string(Kept(st, k, "himAgain")) + " and on the friend " + std::to_string(Kept(st, k, "friendAgain"));
                return Kept(st, kHeroismStep, "cast") == int64(kHeroism) && him && friendOk && second;
            }

            /// Grace, by the in-cast check (Spell::update cancels a cast once his place differs from where it started, unless he holds an aura 330
            /// naming the spell): a bolt cast standing and moved a yard inside the cast is cancelled (no SPELL_GO, no hit); with Spiritwalker's
            /// Grace and with the Glyph of Unleashed Lightning it lands. The same bolt cast on the move is printed, not judged: Spell::CheckCast
            /// refuses only autorepeat and seated spells, the client refuses the rest (#941's fourth row), so the server's result is -1.
            bool GraceKey(St const& st, std::string& detail) const
            {
                uint32 const failures = PacketsIn(kPlainMoveStep, SMSG_SPELL_FAILURE, 0);
                bool const cancelled = Kept(st, kPlainCastStep, "cast") == int64(kLightningBolt) && Kept(st, kPlainCastStep, "graceHeld") == 0 && Kept(st, kPlainCastStep, "glyphHeld") == 0 &&
                                       Kept(st, kPlainMoveStep, "castBefore") == 1 && Kept(st, kPlainMoveStep, "moved") == 1 && PacketsIn(kPlainMoveStep, SMSG_SPELL_GO, kLightningBolt) == 0 &&
                                       HitLogsOf(kPlainMoveStep, kLightningBolt).empty();
                bool const graceUp = Kept(st, kGraceStep, "cast") == int64(kGrace);
                bool const withGrace = Kept(st, kGraceCastStep, "graceHeld") == 1 && Kept(st, kGraceMoveStep, "castBefore") == 1 && Kept(st, kGraceMoveStep, "moved") == 1 &&
                                       PacketsIn(kGraceMoveStep, SMSG_SPELL_GO, kLightningBolt) == 1 && HitLogsOf(kGraceMoveStep, kLightningBolt).size() == 1;
                bool const withGlyph = Kept(st, kGlyphCastStep, "graceHeld") == 0 && Kept(st, kGlyphCastStep, "glyphHeld") == 1 && Kept(st, kGlyphMoveStep, "castBefore") == 1 &&
                                       Kept(st, kGlyphMoveStep, "moved") == 1 && PacketsIn(kGlyphMoveStep, SMSG_SPELL_GO, kLightningBolt) == 1 &&
                                       HitLogsOf(kGlyphMoveStep, kLightningBolt).size() == 1;
                detail += "; grace: a bolt moved a yard inside its cast is " + std::string(cancelled ? "cancelled" : "NOT cancelled") + " (" + U(failures) + " SMSG_SPELL_FAILURE packets, " +
                          U(uint32(HitLogsOf(kPlainMoveStep, kLightningBolt).size())) + " hits); with Spiritwalker's Grace " + (withGrace ? "lands" : "does NOT land") +
                          "; with the Glyph of Unleashed Lightning " + (withGlyph ? "lands" : "does NOT land") + "; started on the move (#941, not judged) the server's result was " +
                          std::to_string(CastFailedResult(kMovingStep, kLightningBolt)) + " and the bolt " + (HitLogsOf(kMovingStep, kLightningBolt).empty() ? "did not land" : "landed");
                return cancelled && graceUp && withGrace && withGlyph;
            }

            /// Water Walking or Water Breathing: the cast with the reagent gives the aura for 600 000 ms and takes the reagent; with none it is
            /// refused (REAGENTS); with the glyph it lands with none.
            bool ReagentKey(St const& st, uint32 first, uint32 spell, uint32 auraType, char const* name, std::string& detail) const
            {
                bool const given = Kept(st, first, "reagent") == 1 && Kept(st, first, "cast") == int64(spell);
                bool const landed = Kept(st, first + 1, "holds") == 1 && Kept(st, first + 1, "max") == 600000 && Kept(st, first + 1, "effect") == int64(auraType) && Kept(st, first + 1, "reagent") == 0;
                int32 const refused = CastFailedResult(first + 1, spell);
                bool const refusedOk = refused == int32(SPELL_FAILED_REAGENTS) && Kept(st, first + 2, "heldAfterRefusal") == 0;
                bool const glyph = Kept(st, first + 2, "glyphHeld") == 1 && Kept(st, first + 3, "holds") == 1 && Kept(st, first + 3, "reagent") == 0 && CastFailedResult(first + 2, spell) == -1;
                detail += std::string("; ") + name + ": with the reagent the aura " + std::to_string(Kept(st, first + 1, "holds")) + " for " + std::to_string(Kept(st, first + 1, "max")) + " ms (type " +
                          std::to_string(Kept(st, first + 1, "effect")) + "), the reagent left " + std::to_string(Kept(st, first + 1, "reagent")) + "; with none refused with result " + std::to_string(refused) +
                          " (REAGENTS is " + U(uint32(SPELL_FAILED_REAGENTS)) + "); with the glyph " + (glyph ? "lands" : "does NOT land");
                return given && landed && refusedOk && glyph;
            }

            /// Ancestral Focus: the first delay of the pushback is 150 ms with the aura and 500 ms without it.
            bool FocusKey(St const& st, std::string& detail) const
            {
                std::vector<uint32> const with = CastDelays(kFocusSwingStep);
                std::vector<uint32> const without = CastDelays(kNoFocusSwingStep);
                bool const ok = Kept(st, kFocusCastStep, "focusHeld") == 1 && Kept(st, kNoFocusCastStep, "focusHeld") == 0 && !with.empty() && !without.empty() && with[0] == kFocusDelay &&
                                without[0] == kPlainDelay;
                detail += "; focus: the first pushback " + (with.empty() ? std::string("none") : U(with[0])) + " ms with Ancestral Focus (wanted " + U(kFocusDelay) + ") and " +
                          (without.empty() ? std::string("none") : U(without[0])) + " ms without it (wanted " + U(kPlainDelay) + ")";
                return ok;
            }

            /// Reincarnation: 21169 with the Ankh, 0 with neither it nor the glyph, 21169 with the glyph, and the one his death set.
            bool RebornKey(St const& st, std::string& detail) const
            {
                int64 const with = Kept(st, kRebornWithStep, "spell");
                int64 const none = Kept(st, kRebornNoneStep, "spell");
                int64 const glyph = Kept(st, kRebornGlyphStep, "spell");
                int64 const died = Kept(st, kDeathStep, "selfRes");
                bool const ok = Kept(st, kRebornWithStep, "ankh") == 1 && with == 21169 && Kept(st, kRebornNoneStep, "ankh") == 0 && none == 0 && Kept(st, kRebornGlyphStep, "glyphHeld") == 1 &&
                                glyph == 21169 && Kept(st, kDeathStep, "dead") == 1 && died == 21169;
                detail += "; reincarnation: the resurrection spell " + std::to_string(with) + " with the Ankh, " + std::to_string(none) + " with neither, " + std::to_string(glyph) +
                          " with the glyph, and " + std::to_string(died) + " set by his death";
                return ok;
            }

            static constexpr int64 kHaste = 30;                        ///< Heroism's percent: effects 0 and 2
            static constexpr uint32 kFocusDelay = 150;                 ///< 500 ms less Ancestral Focus's 70 percent
            static constexpr uint32 kPlainDelay = 500;
            float m_x = 0.0f, m_y = 0.0f, m_z = 0.0f, m_o = 0.0f;       ///< where MoveHim found him
            bool m_moved = false;
            uint32 m_word = 0;                                         ///< his client's movement word before a moving cast
        };
    }

    void RegisterShamanUtilityKitScenarios(Runner& r)
    {
        r.Register(new ShamanUtilityKit());
    }
}
