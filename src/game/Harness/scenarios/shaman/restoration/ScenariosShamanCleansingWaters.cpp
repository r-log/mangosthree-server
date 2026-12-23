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
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanCleansingWaters.cpp
 * @brief Cleansing Waters (1733): a Cleanse Spirit that removes something heals its target, once in 6 seconds.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Cleansing Waters (86962 rank 2, 86959 rank 1), its heals (86958, 86961), Cleanse Spirit (51886),
        /// Improved Cleanse Spirit (77130), Curse of Weakness (702) and Slow (31589), as prints.py writes them from the client
        /// data.
        std::vector<SpellPrint> const& CleansingWatersPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 86962: 49 fields, fnv 5a0ddb6c
                { 86962, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 34359738368 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86959: 49 fields, fnv 884a734a
                { 86959, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 34359738368 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86958: 26 fields, fnv 78c0d0d1
                { 86958, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1049649742 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86961: 26 fields, fnv ee697d06
                { 86961, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1041261134 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51886: 49 fields, fnv 92d0af8b
                { 51886, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 38 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77130: 26 fields, fnv 218baab6
                { 77130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 702: 26 fields, fnv 8231c667
                { 702, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 31589: 72 fields, fnv b6a65259
                { 31589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 218 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1733 `shaman-cleansing-waters`: the Restoration stage, Cleansing Waters rank 2 (86962) and Improved Cleanse Spirit
         * (77130) put on him by call with himself as their caster, and a level 85 human mage friend in his group, 10 yards from
         * him. Cleanse Spirit (51886) is cast at the friend as a triggered cast (as 1671 casts it), with his crit taken to none
         * (SetCrit) and the friend at half health. Five steps, each acting at its start:
         *  0. the stage (1.5 s): the two auras put on him, the client numbers read;
         *  1. A (1 s): a curse (702) on the friend, the heal's cooldown (86958) and Cleanse Spirit's taken off him by call, the cast;
         *  2. B (2 s): a curse again, the cast, with nothing taken off him: the dispel happens one second after A's, inside the
         *     heal's 6 seconds, so the heal's own cooldown refuses the second heal;
         *  3. C (2 s): 86958's cooldown taken off by call, the Magic debuff (31589) on the friend and no curse, the cast: with
         *     Improved Cleanse Spirit the second dispel effect removes it, and that removal counts too;
         *  4. D (1.5 s): 86958's cooldown taken off by call, nothing on the friend, the cast: nothing to remove.
         * The cast is instant and its heal lands in its act; each step's heal logs of 86958 are read from its own windows.
         *
         * The heal's band is built from the client rule and read in the act: the scaled value V of effect 0 (the class 7 scaling
         * value at his level times the coefficient 2.79, the SpellScaling rule) and its variance: for a scaled effect the engine
         * (and the 4.x client) ignores the effect's base points (479) and die (41) and takes `V + irand(-r, r) / 2` with
         * `r = V x variance` (`UnitCombat::CalculateSpellDamage`), so the band's base part runs from `V - r / 2` to `V + r / 2`; the
         * base and the die are read only to refuse a band that lies at the bare base. His spell power share is the effect's
         * coefficient (0.282) times his Nature healing power, read in the act. Then Deep Healing (77226, a stage holder; its mask
         * names Cleansing Waters' class bit 0x20000) multiplies the sum by `1 + c x M x (1 - h / H) / 100` for the friend's health
         * h of H, read in the act (the coefficient c from 77226's effect 0, his mastery M), as the float: SH29's engine makes the
         * term a float and the box runs on the wave's head, so the float is the box's rule; on SH28's tree alone the engine still
         * truncates the term to an integer (`int32(c x M)`, `StatSystem.cpp`), which puts this band's low edge about 0.3 percent
         * above the lowest heal that tree can give. Every healing-done percent aura of
         * his and the modifiers that name 86958 fold in too (Purification's mask is Healing Wave's, so it is out). His crit is
         * taken to none, so no crit scales the heal. Two points of tolerance. A want equal to the bare base is refused.
         *
         * `cleansingWaters`: `heal=<heals logged at A, B and C>/3,cooldown=<refused|->,empty=<heals logged at D>`. `refused` when
         * B's curse went (the dispel happened), no heal was logged and 86958's cooldown stood after the cast. OK at
         * `heal=2/3,cooldown=refused,empty=0` with A's and C's heals each one log inside the band. The master has no Cleansing
         * Waters handler: BUG at `heal=0/3,cooldown=-,empty=0`. A step that finds the debuffs not on the friend before a cast, or
         * its dispel not done after it, reads BUG (staging).
         */
        class ShamanCleansingWaters : public RestorationProofScenario
        {
        public:
            ShamanCleansingWaters() : RestorationProofScenario("shaman-cleansing-waters", 1733, "cleansingWaters") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCleanseSpirit }; }

            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStageMs), Wait(kFirstMs), Wait(kStepMs), Wait(kStepMs), Wait(kLastMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), CleansingWatersPrints().begin(), CleansingWatersPrints().end());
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
                Player* friendPlayer = Friend();
                reads["friend"] = friendPlayer ? 1 : 0;
                if (!friendPlayer)
                {
                    m_rec.Note("the friend was not spawned");
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kRankTwo, p);
                    PutAura(p, kImprovement, p);
                    reads["rank"] = Holds(p, kRankTwo);
                    reads["improved"] = Holds(p, kImprovement);
                    reads["scaled"] = ScaledValue(*p, kHeal);
                    SpellEntry const* heal = sSpellStore.LookupEntry(kHeal);
                    SpellEffectEntry const* effect = heal ? heal->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    SpellScalingEntry const* scaling = heal ? heal->GetSpellScaling() : NULL;
                    reads["base"] = effect ? int64(effect->EffectBasePoints) : -1;
                    reads["die"] = effect ? int64(effect->EffectDieSides) : -1;
                    reads["spCoefficient"] = effect ? int64(std::lround(effect->EffectBonusCoefficient * 1000.0f)) : -1;
                    reads["variance"] = scaling ? int64(std::lround(scaling->Variance[0] * 1000.0f)) : -1;
                    SpellEntry const* mastery = sSpellStore.LookupEntry(kDeepHealing);
                    SpellEffectEntry const* masteryEffect = mastery ? mastery->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                    reads["masteryCoefficient"] = masteryEffect ? int64(std::lround(masteryEffect->EffectBonusCoefficient * 1000.0f)) : -1;
                    m_rec.Note("Cleansing Waters rank 2 and Improved Cleanse Spirit put on him by call: " + std::string(Kept(st, 0, "rank") == 1 ? "held" : "not held") +
                               " and " + (Kept(st, 0, "improved") == 1 ? "held" : "not held") + "; the heal's scaled value " + std::to_string(Kept(st, 0, "scaled")) +
                               ", base " + std::to_string(Kept(st, 0, "base")) + ", die " + std::to_string(Kept(st, 0, "die")) + ", variance (thousandths) " +
                               std::to_string(Kept(st, 0, "variance")) + ", spell power coefficient (thousandths) " + std::to_string(Kept(st, 0, "spCoefficient")) +
                               ", the mastery's coefficient (thousandths) " + std::to_string(Kept(st, 0, "masteryCoefficient")));
                    return;
                }
                // the debuffs this step's cast finds on the friend: a curse at A and B, the Magic debuff at C, nothing at D
                friendPlayer->Auras().RemoveAurasDueToSpell(kCurse);
                friendPlayer->Auras().RemoveAurasDueToSpell(kMagic);
                if (k == kStepA || k == kStepB)
                {
                    PutAura(friendPlayer, kCurse, p);
                }
                if (k == kStepC)
                {
                    PutAura(friendPlayer, kMagic, p);
                }
                HalveHealth(friendPlayer);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(kCleanseSpirit, true);
                if (k != kStepB)
                {
                    p->Casting().RemoveSpellCooldown(kHeal, true);
                }
                SetCrit(*p, false);
                // what the heal is reckoned from, read in the act that heals
                reads["power"] = int64(p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE));
                reads["mastery"] = int64(std::lround(p->GetFloatValue(PLAYER_MASTERY) * 1000.0f));
                reads["health"] = int64(friendPlayer->GetHealth());
                reads["maxHealth"] = int64(friendPlayer->GetMaxHealth());
                reads["donePermille"] = int64(std::lround(DonePercent(*p) * 1000.0));
                reads["curseBefore"] = Holds(friendPlayer, kCurse);
                reads["magicBefore"] = Holds(friendPlayer, kMagic);
                reads["cdBefore"] = p->HasSpellCooldown(kHeal) ? 1 : 0;
                m_rec.Note("on the friend before the cast: the curse " + std::string(Kept(st, k, "curseBefore") ? "held" : "not held") + ", the Magic debuff " +
                           (Kept(st, k, "magicBefore") ? "held" : "not held") + "; his healing power " + std::to_string(Kept(st, k, "power")) +
                           ", the heal's cooldown " + (Kept(st, k, "cdBefore") ? "stands" : "is clear") + "; he casts Cleanse Spirit at the friend, triggered");
                p->CastSpell(friendPlayer, kCleanseSpirit, true);
                reads["curseNow"] = Holds(friendPlayer, kCurse);
                reads["magicNow"] = Holds(friendPlayer, kMagic);
                reads["cdHeld"] = p->HasSpellCooldown(kHeal) ? 1 : 0;
                m_rec.Note("after the cast: the curse " + std::string(Kept(st, k, "curseNow") ? "is on" : "is gone") + ", the Magic debuff " +
                           (Kept(st, k, "magicNow") ? "is on" : "is gone") + ", the heal's cooldown " + (Kept(st, k, "cdHeld") ? "stands" : "is clear"));
            }

            std::string Own(St const& st) const override
            {
                bool staged = AllStepsRan(st, kSteps) && Kept(st, 0, "friend") == 1 && Kept(st, 0, "rank") == 1 && Kept(st, 0, "improved") == 1 &&
                              Kept(st, 0, "scaled") > 0 && Kept(st, 0, "base") >= 0 && Kept(st, 0, "die") >= 0 && Kept(st, 0, "variance") >= 0 &&
                              Kept(st, 0, "spCoefficient") > 0 && Kept(st, 0, "masteryCoefficient") > 0;
                for (uint32 k = kStepA; staged && k <= kStepD; ++k)
                {
                    staged = Kept(st, k, "mastery") > 0 && Kept(st, k, "maxHealth") > 0;
                }
                // each cast finds what it is to dispel on the friend and dispels it: the curse at A and B, the Magic debuff alone at C
                staged = staged && Kept(st, kStepA, "curseBefore") == 1 && Kept(st, kStepA, "curseNow") == 0 &&
                         Kept(st, kStepB, "curseBefore") == 1 && Kept(st, kStepB, "curseNow") == 0 &&
                         Kept(st, kStepC, "magicBefore") == 1 && Kept(st, kStepC, "curseBefore") == 0 && Kept(st, kStepC, "magicNow") == 0 &&
                         Kept(st, kStepD, "curseBefore") == 0 && Kept(st, kStepD, "magicBefore") == 0;
                if (!staged)
                {
                    return "BUG(staging: the steps did not all run, the friend or the two auras were not staged, or a cast did not find or dispel what it was to)";
                }
                ObjectGuid const friendGuid = m_friend;
                std::vector<HealLog> const healA = HealLogsOf(kStepA, kHeal, friendGuid);
                std::vector<HealLog> const healB = HealLogsOf(kStepB, kHeal, friendGuid);
                std::vector<HealLog> const healC = HealLogsOf(kStepC, kHeal, friendGuid);
                std::vector<HealLog> const healD = HealLogsOf(kStepD, kHeal, friendGuid);
                std::string detail;
                bool const inBandA = InBand(st, kStepA, healA, detail);
                bool const inBandC = InBand(st, kStepC, healC, detail);
                uint32 const logged = uint32(healA.size() + healB.size() + healC.size());
                bool const refused = healB.empty() && Kept(st, kStepB, "cdHeld") == 1;
                std::string const value = "heal=" + U(logged) + "/3,cooldown=" + (refused ? "refused" : "-") + ",empty=" + U(uint32(healD.size()));
                bool const ok = healA.size() == 1 && inBandA && refused && healC.size() == 1 && inBandC && healD.empty();
                return value + (ok ? "(OK: " : "(BUG: ") +
                       std::string("a Cleanse Spirit that removes a curse heals its target for the rank's heal (86958) within the band, a second one a second later "
                                   "is refused by the heal's own 6 second cooldown, one that removes the Magic debuff through Improved Cleanse Spirit heals, and one "
                                   "that has nothing to remove does not: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCleanseSpirit = 51886;
            static constexpr uint32 kRankTwo = 86962;
            static constexpr uint32 kHeal = 86958;
            static constexpr uint32 kImprovement = 77130;
            static constexpr uint32 kCurse = 702;
            static constexpr uint32 kMagic = 31589;
            static constexpr uint32 kDeepHealing = 77226;
            static constexpr uint32 kStageMs = 1500;
            static constexpr uint32 kFirstMs = 1000;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kLastMs = 1500;
            static constexpr uint32 kStepA = 1;
            static constexpr uint32 kStepB = 2;
            static constexpr uint32 kStepC = 3;
            static constexpr uint32 kStepD = 4;
            static constexpr uint32 kSteps = 5;
            static constexpr float kFriendYards = 10.0f;
            static constexpr int64 kTolerance = 2;                       ///< points either side of the band

            /// The product of the healing-done percent auras on `p` and the percent the damage modifiers that name the heal make of
            /// 100: what a heal takes beside Deep Healing (none but the stage's, read to prove it).
            static double DonePercent(Player& p)
            {
                double done = 1.0;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0 + (*i)->GetModifier()->m_amount) / 100.0;
                }
                return done * double(ModifiedPercent(p, kHeal, SPELLMOD_DAMAGE)) / 100.0;
            }

            /// Whether the one heal log in `heals` (step k's) lies in the band the client rule gives for step k; `detail` takes the
            /// amount and the band.
            bool InBand(St const& st, uint32 k, std::vector<HealLog> const& heals, std::string& detail) const
            {
                if (heals.size() != 1)
                {
                    detail += "step " + U(k) + ": " + U(uint32(heals.size())) + " heal logs (one wanted); ";
                    return false;
                }
                double const scaled = double(Kept(st, 0, "scaled"));
                double const base = double(Kept(st, 0, "base"));
                double const die = double(Kept(st, 0, "die"));
                double const variance = double(Kept(st, 0, "variance")) / 1000.0;
                // the engine's scaled rule: the scaled value, its variance halved either side; no base and no die
                double const baseLow = scaled - double(int64(scaled * variance)) / 2.0;
                double const baseHigh = scaled + double(int64(scaled * variance)) / 2.0;
                double const share = double(Kept(st, 0, "spCoefficient")) / 1000.0 * double(Kept(st, k, "power"));
                double const missing = 1.0 - double(Kept(st, k, "health")) / double(Kept(st, k, "maxHealth"));
                double const deep = 1.0 + double(Kept(st, 0, "masteryCoefficient")) / 1000.0 * (double(Kept(st, k, "mastery")) / 1000.0) * missing / 100.0;
                double const done = double(Kept(st, k, "donePermille")) / 1000.0;
                int64 const low = int64((baseLow + share) * deep * done) - kTolerance;
                int64 const high = int64((baseHigh + share) * deep * done) + kTolerance;
                int64 const amount = int64(heals[0].heal);
                // a want equal to the bare base is refused: the band must lie above it
                bool const aboveBase = low > int64(base + die);
                bool const inside = amount >= low && amount <= high;
                detail += "step " + U(k) + ": the heal " + std::to_string(amount) + " (overheal " + std::to_string(int64(heals[0].overheal)) + ", " +
                          (heals[0].crit ? "a crit" : "no crit") + ") against the band " + std::to_string(low) + " to " + std::to_string(high) + " (scaled " +
                          std::to_string(int64(scaled)) + ", his healing power " + std::to_string(Kept(st, k, "power")) + ", Deep Healing " +
                          std::to_string(int64(std::lround(deep * 1000.0))) + " thousandths at the friend's " + std::to_string(Kept(st, k, "health")) + " of " +
                          std::to_string(Kept(st, k, "maxHealth")) + ", the other done percents " + std::to_string(Kept(st, k, "donePermille")) + " thousandths); ";
                return inside && aboveBase && !heals[0].crit;
            }
        };
    }

    void RegisterShamanCleansingWatersScenarios(Runner& r)
    {
        r.Register(new ShamanCleansingWaters());
    }
}
