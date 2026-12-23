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

#include "spells/classes/warlock/demonology/HandOfGuldan.h"
#include "ai/CreatureAI.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// The meteor: the creature Hand of Gul'dan's 86041 summons (its effect's miscvalue 46157).
    uint32 const METEOR_CREATURE = 46157;

    /// The name the meteor's creature AI is registered under: creature_template 46157's AIName.
    char const* const METEOR_AI = "HandOfGuldanAI";

    /// Curse of Gul'dan: the area aura (APPLY_AREA_AURA_ENEMY, UNIT_CASTER, 4 yards, 15 s) the meteor casts at itself.
    uint32 const CURSE_OF_GULDAN = 86000;

    /// Aura of Foreboding's two ranks, the talent's passive auras (effect 0 DUMMY, 2 and 3 base points).
    uint32 const FOREBODING_RANK_1 = 89604;
    uint32 const FOREBODING_RANK_2 = 89605;

    /// The root and the stun of Aura of Foreboding rank 1 (2 s) and rank 2 (3 s): each an area of the enemies within 4
    /// yards of its caster (SRC_CASTER, UNIT_SRC_AREA_ENEMY).
    uint32 const FOREBODING_ROOT_1 = 93974;
    uint32 const FOREBODING_STUN_1 = 93975;
    uint32 const FOREBODING_ROOT_2 = 93987;
    uint32 const FOREBODING_STUN_2 = 93986;

    /// The talent's text: "stunned for the same duration if they are still within the Curse of Gul'dan aura 6 sec
    /// afterward".
    uint32 const FOREBODING_STUN_DELAY_MS = 6000;

    /// The meteor's AI: Hand of Gul'dan's landing (HandOfGuldan.h). PERMIT_BASE_SPECIAL for creature 46157, PERMIT_BASE_NO
    /// for any other creature (Warlock::MeteorAIPermit).
    class HandOfGuldanAI : public CreatureAI
    {
        public:
            explicit HandOfGuldanAI(Creature* meteor) : CreatureAI(meteor), m_landed(false), m_stun(0), m_stunMs(0) {}

            static int Permissible(Creature const* creature)
            {
                return Warlock::MeteorAIPermit(creature->GetEntry());
            }

            /// The first update of a living meteor lands it (Land); the stun of Aura of Foreboding follows 6 s on; the
            /// meteor's combat state, which its own hostile hits start, is ended at the end of each update.
            void UpdateAI(uint32 const diff) override
            {
                if (!m_creature->IsAlive())
                {
                    return;
                }
                if (!m_landed)
                {
                    m_landed = true;
                    Land();
                }
                else if (m_stun)
                {
                    if (diff >= m_stunMs)
                    {
                        // a cast at itself: the stun's area is the enemies within 4 yards of the meteor now, and the
                        // hit roll of each is the meteor's (it shares the hit of its owner)
                        uint32 const stun = m_stun;
                        m_stun = 0;
                        m_stunMs = 0;
                        m_creature->CastSpell(m_creature, stun, true);
                    }
                    else
                    {
                        m_stunMs -= diff;
                    }
                }
                if (m_creature->IsInCombat())
                {
                    m_creature->Combat().CombatStop();
                }
            }

        private:
            /// Gives the meteor its summoner as its owner and the owner's faction (a wild summon sets neither), then casts
            /// the curse at itself and, for a warlock who holds Aura of Foreboding, the root, and starts the stun's time.
            /// Nothing more for a meteor whose owner is not found.
            void Land()
            {
                ObjectGuid const summoner = m_creature->GetSummonerGuid();
                m_creature->SetOwnerGuid(summoner);
                Unit* owner = m_creature->GetOwner();
                if (!owner)
                {
                    return;
                }
                m_creature->setFaction(owner->getFaction());
                m_creature->CastSpell(m_creature, CURSE_OF_GULDAN, true);

                uint32 root = 0;
                uint32 stun = 0;
                Warlock::ForebodingSpells(Warlock::ForebodingRank(owner->Auras().HasAura(FOREBODING_RANK_1), owner->Auras().HasAura(FOREBODING_RANK_2)),
                                          root, stun);
                if (root)
                {
                    m_creature->CastSpell(m_creature, root, true);
                    m_stun = stun;
                    m_stunMs = FOREBODING_STUN_DELAY_MS;
                }
            }

            bool m_landed;                                  ///< the first update has run
            uint32 m_stun;                                  ///< the stun to cast when the time is up; 0 for none
            uint32 m_stunMs;                                ///< the milliseconds to the stun
    };
}

int Warlock::MeteorAIPermit(uint32 entry)
{
    return entry == METEOR_CREATURE ? PERMIT_BASE_SPECIAL : PERMIT_BASE_NO;
}

void Warlock::ForebodingSpells(uint32 rank, uint32& root, uint32& stun)
{
    root = 0;
    stun = 0;
    if (rank == 1)
    {
        root = FOREBODING_ROOT_1;
        stun = FOREBODING_STUN_1;
    }
    else if (rank == 2)
    {
        root = FOREBODING_ROOT_2;
        stun = FOREBODING_STUN_2;
    }
}

uint32 Warlock::ForebodingRank(bool holdsRank1, bool holdsRank2)
{
    if (holdsRank2)
    {
        return 2;
    }
    return holdsRank1 ? 1 : 0;
}

uint32 Warlock::RegisterHandOfGuldan(SpellHandlerRegistry& /*registry*/)
{
    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    if (!ais.HasItem(METEOR_AI))
    {
        (new CreatureAIFactory<HandOfGuldanAI>(METEOR_AI))->RegisterSelf();
    }
    return 0;
}
