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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidRebirth.cpp
 * @brief Glyph of Rebirth (2433): the dead rise with all their health.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2433 `druid-glyph-of-rebirth`: a level 85 night elf druid and two friends, level 85 warriors of his group,
         * whom the Camel strikes dead. He holds two Maple Seeds (17034), the reagent, and casts Rebirth (20484, through
         * the cast handler) on the first without Glyph of Rebirth (54733) and on the second with it; each accepts.
         *
         * `bare=<the first one's health in percent>,glyph=<the second one's>`. OK at `bare=20,glyph=100`: Rebirth's 20
         * percent, and the glyph's 100. A guard: the glyph is a plain modifier of the effect the resurrection reads, so
         * both trees answer the same.
         */
        class DruidGlyphOfRebirth : public DruidProofScenario
        {
        public:
            DruidGlyphOfRebirth() : DruidProofScenario("druid-glyph-of-rebirth", 2433, "druidGlyphOfRebirth") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRebirth }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShortMs), Wait(kCastMs), Wait(kShortMs), Wait(kCastMs), Wait(kShortMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 20484: 49 fields, fnv 8defae36
{ 20484, { { "eff0.present", 1 }, { "eff0.Effect", 18 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54733: 49 fields, fnv bf4afb2b
{ 54733, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    KillBoth(st, *p, *camel);
                    return;
                }
                Player* first = m_first ? sPlayerRegistry.Find(m_first) : NULL;
                Player* second = m_second ? sPlayerRegistry.Find(m_second) : NULL;
                if (!first || !second)
                {
                    return;
                }
                if (k == 1 || k == 3)
                {
                    ReadyAgain(*p, kRebirth);
                    CastAsHandler(p, kRebirth, k == 1 ? first : second, uint8(k + 1));
                }
                else if (k == 2)
                {
                    st.seen[k].reads["health"] = Accept(*first);
                    p->CastSpell(p, kGlyph, true);
                    st.seen[k].reads["glyph"] = Holds(p, kGlyph);
                }
                else
                {
                    st.seen[k].reads["health"] = Accept(*second);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "dead") != 1 || Kept(st, 0, "seeds") != 1 ||
                    Kept(st, 2, "glyph") != 1)
                {
                    return "BUG(staging: the steps did not all run, the friends did not die or he has no seed)";
                }
                std::string const value = "bare=" + std::to_string(Kept(st, 2, "health")) +
                                          ",glyph=" + std::to_string(Kept(st, 4, "health"));
                bool const ok = value == "bare=20,glyph=100";
                return value + (ok ? "(OK: " : "(BUG: ") + "Rebirth returns a player with 20 percent health, and "
                       "with Glyph of Rebirth with all of it)";
            }

        private:
            static constexpr uint32 kRebirth = 20484;
            static constexpr uint32 kGlyph = 54733;
            static constexpr uint32 kMapleSeed = 17034;     ///< the reagent of Rebirth
            static constexpr uint32 kShortMs = 1000;
            static constexpr uint32 kCastMs = 3000;         ///< past Rebirth's cast of 2 s
            static constexpr size_t kSteps = 5;

            ObjectGuid m_first;
            ObjectGuid m_second;

            /// The two friends spawned, each dealt all his health as plain damage.
            void KillBoth(St& st, Player& p, Creature& camel)
            {
                Player* first = FriendCaster(CLASS_WARRIOR);
                Player* second = FriendCaster(CLASS_WARRIOR);
                if (!first || !second)
                {
                    m_rec.Note("the friends were not both spawned");
                    return;
                }
                m_first = first->GetObjectGuid();
                m_second = second->GetObjectGuid();
                for (Player* friendPlayer : { first, second })
                {
                    camel.Combat().DealDamage(friendPlayer, friendPlayer->GetHealth(), NULL, DIRECT_DAMAGE,
                                              SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                }
                st.seen[0].reads["seeds"] = GiveItem(&p, kMapleSeed) && GiveItem(&p, kMapleSeed) ? 1 : 0;
                st.seen[0].reads["dead"] = !first->IsAlive() && !second->IsAlive() && p.IsAlive() ? 1 : 0;
            }

            /// The friend accepts the request he holds; his health in percent of his maximum, 0 while he is dead.
            int64 Accept(Player& friendPlayer)
            {
                if (friendPlayer.isRessurectRequested())
                {
                    friendPlayer.ResurectUsingRequestData();
                }
                uint64 const max = friendPlayer.GetMaxHealth();
                int64 const percent = friendPlayer.IsAlive() && max
                                          ? int64((uint64(friendPlayer.GetHealth()) * 100 + max / 2) / max) : 0;
                m_rec.Note("the friend's health in percent " + std::to_string(percent));
                return percent;
            }
        };

        /**
         * S3024 `druid-glyph-of-rebirth-mana`: the health and the mana Rebirth gives with Glyph of Rebirth. A level 85 night
         * elf druid holds the glyph (54733); a friend, a level 85 mage of his group, whom the Camel strikes dead, is
         * resurrected by his Rebirth (20484), triggered (its 2 s cast still runs), and accepts after it.
         *
         * `rebirthglyph`: `rebirthglyph=ally=<the friend's health>/<his mana>`, each in thousandths of the maximum. OK at
         * `ally=1000/200`: the glyph's text names the health alone, the mana stays Rebirth's 20 percent. The base raises the
         * mana too: `ally=1000/1000` (BUG).
         */
        class DruidGlyphOfRebirthMana : public DruidProofScenario
        {
        public:
            DruidGlyphOfRebirthMana() : DruidProofScenario("druid-glyph-of-rebirth-mana", 3024, "rebirthglyph") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { 20484 }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(3000), Wait(1000) };   // past Rebirth's cast of 2 s
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 20484: 49 fields, fnv 8defae36
{ 20484, { { "eff0.present", 1 }, { "eff0.Effect", 18 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54733: 49 fields, fnv bf4afb2b
{ 54733, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    Player* mage = FriendCaster(CLASS_MAGE);
                    if (!mage)
                    {
                        m_rec.Note("the friend was not spawned");
                        return;
                    }
                    m_mage = mage->GetObjectGuid();
                    p->CastSpell(p, 54733, true);
                    st.seen[0].reads["glyph"] = Holds(p, 54733);
                    camel->Combat().DealDamage(mage, mage->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    st.seen[0].reads["dead"] = mage->IsAlive() ? 0 : 1;
                    p->CastSpell(mage, 20484, true);
                    return;
                }
                if (Player* mage = m_mage ? sPlayerRegistry.Find(m_mage) : NULL)
                {
                    if (mage->isRessurectRequested())
                    {
                        mage->ResurectUsingRequestData();
                    }
                    uint64 const health = mage->GetMaxHealth();
                    uint64 const mana = mage->GetMaxPower(POWER_MANA);
                    st.seen[1].reads["health"] = health ? int64((uint64(mage->GetHealth()) * 1000 + health / 2) / health) : -1;
                    st.seen[1].reads["mana"] = mana ? int64((uint64(mage->GetPower(POWER_MANA)) * 1000 + mana / 2) / mana) : -1;
                    m_rec.Note("the friend's health " + std::to_string(st.seen[1].reads["health"]) + " and mana " +
                               std::to_string(st.seen[1].reads["mana"]) + " thousandths");
                }
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2) || Kept(st, 0, "dead") != 1 || Kept(st, 0, "glyph") != 1)
                {
                    return "BUG(staging: the steps did not all run, the friend did not die or he holds no glyph)";
                }
                std::string const value = "rebirthglyph=ally=" + std::to_string(Kept(st, 1, "health")) + "/" +
                                          std::to_string(Kept(st, 1, "mana"));
                bool const ok = value == "rebirthglyph=ally=1000/200";
                return value + (ok ? "(OK: " : "(BUG: ") + "Glyph of Rebirth gives all the health, the mana stays 20 percent)";
            }

        private:
            ObjectGuid m_mage;
        };
    }

    void RegisterDruidRebirthScenarios(Runner& r)
    {
        r.Register(new DruidGlyphOfRebirth());
        r.Register(new DruidGlyphOfRebirthMana());
    }
}
