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

/**
 * @file PlayerDump.cpp
 * @brief Character dump/restore system for player data migration
 *
 * This file implements the PlayerDump system which allows exporting and
 * importing character data as SQL scripts. Used for:
 * - Character transfers between servers
 * - Character backups
 * - Database maintenance and migration
 *
 * Key features:
 * - Dumps character data to SQL INSERT statements
 * - Handles GUID remapping during restore
 * - Supports multiple related tables (character, inventory, pets, etc.)
 * - Maintains referential integrity
 *
 * Tables handled:
 * - characters, character_action, character_aura, character_homebind
 * - character_inventory, character_pet, character_queststatus
 * - character_reputation, character_skills, character_spell
 * - mail, item_instance, pet_aura, pet_spell, etc.
 *
 * @see PlayerDumpWriter for export functionality
 * @see PlayerDumpReader for import functionality
 */

#include "Platform/Define.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <map>
#include <set>
#include <sstream>
#include "PlayerDump.h"
#include "data/stores/CharacterCache.h"
#include "Database/DatabaseEnv.h"
#include "entities/object/UpdateFields.h"
#include "data/world/ObjectMgr.h"
#include "AccountMgr.h"
#include "social/tickets/GMTicketMgr.h"
#include "persistence/characters/CharacterDumpRepository.h"
#include "persistence/characters/CharacterTransaction.h"
#include "persistence/characters/inventory/VoidStorageRepository.h"

/**
 * @struct DumpTable
 * @brief Definition of a table to include in character dumps
 *
 * Maps table names to their dump type category for proper
 * ordering and handling during dump/restore operations.
 */
struct DumpTable
{
    char const* name;           ///< Database table name
    DumpTableType type;         ///< Category type for processing order

    /// @brief Check if this entry is valid (not end marker)
    bool isValid() const { return name != NULL; }
};

static DumpTable dumpTables[] =
{
    { "characters",                       DTT_CHARACTER  }, // -> guid, must be first for name check
    { "character_account_data",           DTT_CHAR_TABLE },
    { "character_achievement",            DTT_CHAR_TABLE },
    { "character_achievement_progress",   DTT_CHAR_TABLE },
    { "character_action",                 DTT_CHAR_TABLE },
    { "character_archaeology_history",    DTT_CHAR_TABLE },
    { "character_archaeology_project",    DTT_CHAR_TABLE },
    { "character_archaeology_site",       DTT_CHAR_TABLE },
    { "character_aura",                   DTT_CHAR_TABLE },
    { "character_declinedname",           DTT_CHAR_NAME_TABLE },
    { "character_equipmentsets",          DTT_EQSET_TABLE},
    { "character_glyphs",                 DTT_CHAR_TABLE },
    { "character_homebind",               DTT_CHAR_TABLE },
    { "character_inventory",              DTT_INVENTORY  }, // -> item guids
    { "character_item_refund",            DTT_ITEM_REFUND }, //                 <- item guids
    { "character_queststatus",            DTT_CHAR_TABLE },
    { "character_pet",                    DTT_PET        }, // -> pet number
    { "character_pet_declinedname",       DTT_PET_DECL   }, //                  <- pet number
    { "character_reputation",             DTT_CHAR_TABLE },
    { "character_skills",                 DTT_CHAR_TABLE },
    { "character_spell",                  DTT_CHAR_TABLE },
    { "character_spell_cooldown",         DTT_CHAR_TABLE },
    { "character_talent",                 DTT_CHAR_TABLE },
    { "character_ticket",                 DTT_CHAR_TABLE },
    { "character_void_storage",           DTT_VOID_STORAGE },
    { "mail",                             DTT_MAIL       }, // -> mail guids
    { "mail_items",                       DTT_MAIL_ITEM  }, // -> item guids    <- mail guids
    { "pet_aura",                         DTT_PET_TABLE  }, //                  <- pet number
    { "pet_spell",                        DTT_PET_TABLE  }, //                  <- pet number
    { "pet_spell_cooldown",               DTT_PET_TABLE  }, //                  <- pet number
    { "character_gifts",                  DTT_ITEM_GIFT  }, //                  <- item guids
    { "item_instance",                    DTT_ITEM       }, //                  <- item guids
    { "item_loot",                        DTT_ITEM_LOOT  }, //                  <- item guids
    { NULL,                               DTT_CHAR_TABLE }, // end marker
};

// Low level functions
/**
 * @brief Find nth token in a space-separated string
 * @param str String to search
 * @param n Token index (1-based)
 * @param s Output: start position of token
 * @param e Output: end position of token
 * @return true if token found
 *
 * Used to parse space-separated SQL values.
 */
static bool findtoknth(std::string& str, int n, std::string::size_type& s, std::string::size_type& e)
{
    int i; s = e = 0;
    std::string::size_type size = str.size();
    for (i = 1; s < size && i < n; ++s) if (str[s] == ' ')
    {
        ++i;
    }
    if (i < n)
    {
        return false;
    }

    e = str.find(' ', s);

    return e != std::string::npos;
}

/**
 * @brief Get nth token from space-separated string
 * @param str Source string
 * @param n Token index (1-based)
 * @return Token string or empty if not found
 */
std::string gettoknth(std::string& str, int n)
{
    std::string::size_type s = 0, e = 0;
    if (!findtoknth(str, n, s, e))
    {
        return "";
    }

    return str.substr(s, e - s);
}

/**
 * @brief Find nth value in SQL VALUES clause
 * @param str SQL INSERT statement
 * @param n Value index (1-based)
 * @param s Output: start position
 * @param e Output: end position
 * @return true if value found
 *
 * Parses VALUES ('val1', 'val2', ...) to locate specific fields.
 */
bool findnth(std::string& str, int n, std::string::size_type& s, std::string::size_type& e)
{
    s = str.find("VALUES ('") + 9;
    if (s == std::string::npos)
    {
        return false;
    }

    do
    {
        e = str.find("'", s);
        if (e == std::string::npos)
        {
            return false;
        }
    }
    while (str[e - 1] == '\\');

    for (int i = 1; i < n; ++i)
    {
        do
        {
            s = e + 4;
            e = str.find("'", s);
            if (e == std::string::npos)
            {
                return false;
            }
        }
        while (str[e - 1] == '\\');
    }
    return true;
}

/**
 * @brief Extract table name from SQL INSERT statement
 * @param str SQL statement
 * @return Table name or empty string
 *
 * Parses "INSERT INTO `tablename` ..." to extract the table name.
 */
std::string gettablename(std::string& str)
{
    std::string::size_type s = 13;
    std::string::size_type e = str.find('`', s);
    if (e == std::string::npos)
    {
        return "";
    }

    return str.substr(s, e - s);
}

/**
 * @brief Replace nth value in SQL VALUES clause
 * @param str SQL statement to modify
 * @param n Value index to change (1-based)
 * @param with New value string
 * @param insert If true, insert instead of replace
 * @param nonzero If true, skip if current value is "0"
 * @return true if change succeeded
 */
bool changenth(std::string& str, int n, const char* with, bool insert = false, bool nonzero = false)
{
    std::string::size_type s, e;
    if (!findnth(str, n, s, e))
    {
        return false;
    }

    if (nonzero && str.substr(s, e - s) == "0")
    {
        return true;                                         // not an error
    }
    if (!insert)
    {
        str.replace(s, e - s, with);
    }
    else
    {
        str.insert(s, with);
    }

    return true;
}

/**
 * @brief Returns the nth comma-separated field from a dump row string.
 *
 * @param str The source string.
 * @param n The zero-based field index.
 * @return std::string The extracted field, or an empty string if not found.
 */
std::string getnth(std::string& str, int n)
{
    std::string::size_type s, e;
    if (!findnth(str, n, s, e))
    {
        return "";
    }

    return str.substr(s, e - s);
}

/**
 * @brief Replaces the nth tokenized value in a dump row string.
 *
 * @param str The source string.
 * @param n The zero-based token index.
 * @param with The replacement text.
 * @param insert True to insert instead of replace.
 * @param nonzero True to ignore zero-valued tokens.
 * @return true if the token was updated or intentionally skipped.
 */
bool changetoknth(std::string& str, int n, const char* with, bool insert = false, bool nonzero = false)
{
    std::string::size_type s = 0, e = 0;
    if (!findtoknth(str, n, s, e))
    {
        return false;
    }
    if (nonzero && str.substr(s, e - s) == "0")
    {
        return true;                                         // not an error
    }
    if (!insert)
    {
        str.replace(s, e - s, with);
    }
    else
    {
        str.insert(s, with);
    }

    return true;
}

/**
 * @brief Registers or retrieves a remapped guid during dump import.
 *
 * @param oldGuid The original guid from the dump.
 * @param guidMap The old-to-new guid mapping.
 * @param hiGuid The starting guid base.
 * @return uint32 The remapped guid.
 */
uint32 registerNewGuid(uint32 oldGuid, std::map<uint32, uint32>& guidMap, uint32 hiGuid)
{
    std::map<uint32, uint32>::const_iterator itr = guidMap.find(oldGuid);
    if (itr != guidMap.end())
    {
        return itr->second;
    }

    uint32 newguid = hiGuid + guidMap.size();
    guidMap[oldGuid] = newguid;
    return newguid;
}

/**
 * @brief Rewrites the nth field in a dump row as a remapped guid.
 *
 * @param str The source string.
 * @param n The zero-based field index.
 * @param guidMap The old-to-new guid mapping.
 * @param hiGuid The starting guid base.
 * @param nonzero True to ignore zero values.
 * @return true if the field was updated or intentionally skipped.
 */
bool changeGuid(std::string& str, int n, std::map<uint32, uint32>& guidMap, uint32 hiGuid, bool nonzero = false)
{
    char chritem[20];
    uint32 oldGuid = atoi(getnth(str, n).c_str());
    if (nonzero && oldGuid == 0)
    {
        return true;                                         // not an error
    }

    uint32 newGuid = registerNewGuid(oldGuid, guidMap, hiGuid);
    snprintf(chritem, 20, "%u", newGuid);

    return changenth(str, n, chritem, false, nonzero);
}

/**
 * @brief Rewrites the nth token in a dump row as a remapped guid.
 *
 * @param str The source string.
 * @param n The zero-based token index.
 * @param guidMap The old-to-new guid mapping.
 * @param hiGuid The starting guid base.
 * @param nonzero True to ignore zero values.
 * @return true if the token was updated or intentionally skipped.
 */
bool changetokGuid(std::string& str, int n, std::map<uint32, uint32>& guidMap, uint32 hiGuid, bool nonzero = false)
{
    char chritem[20];
    uint32 oldGuid = atoi(gettoknth(str, n).c_str());
    if (nonzero && oldGuid == 0)
    {
        return true;                                         // not an error
    }

    uint32 newGuid = registerNewGuid(oldGuid, guidMap, hiGuid);
    snprintf(chritem, 20, "%u", newGuid);

    return changetoknth(str, n, chritem, false, nonzero);
}

/**
 * @brief Builds an INSERT statement for the current query row.
 *
 * @param tableName The destination table name.
 * @param tableColumnNamesAsChars The serialized column list.
 * @param row The row.
 * @return std::string The generated INSERT statement.
 */
std::string CreateDumpString(char const* tableName, char const* tableColumnNamesAsChars, DumpRow const& row)
{
    if (!tableName)
    {
        return "";
    }

    std::ostringstream ss;
    ss << "INSERT INTO `" << tableName << "` ("<< tableColumnNamesAsChars  <<") VALUES (";
    for (uint32 i = 0; i < row.values.size(); ++i)
    {
        if (i != 0)
        {
            ss << ", ";
        }

        if (!row.values[i])
        {
            ss << "NULL";
        }
        else
        {
            std::string s = *row.values[i];
            CharacterDumpRepository::EscapeString(s);

            ss << "'" << s << "'";
        }
    }
    ss << ");";
    return ss.str();
}

/**
 * @brief Builds a WHERE clause for a single guid field.
 *
 * @param field The guid column name.
 * @param guid The guid value.
 * @return std::string The generated WHERE clause.
 */
std::string PlayerDumpWriter::GenerateWhereStr(char const* field, uint32 guid)
{
    std::ostringstream wherestr;
    wherestr << field << " = '" << guid << "'";
    return wherestr.str();
}

/**
 * @brief Builds a WHERE IN clause for a batch of guid values.
 *
 * @param field The guid column name.
 * @param guids The guid set.
 * @param itr The current iterator position, advanced as text is generated.
 * @return std::string The generated WHERE clause.
 */
std::string PlayerDumpWriter::GenerateWhereStr(char const* field, GUIDs const& guids, GUIDs::const_iterator& itr)
{
    std::ostringstream wherestr;
    wherestr << field << " IN ('";
    for (; itr != guids.end(); ++itr)
    {
        wherestr << *itr;

        if (wherestr.str().size() > MAX_QUERY_LEN - 50)     // near to max query
        {
            ++itr;
            break;
        }

        GUIDs::const_iterator itr2 = itr;
        if (++itr2 != guids.end())
        {
            wherestr << "','";
        }
    }
    wherestr << "')";
    return wherestr.str();
}

/**
 * @brief Stores a guid column of a row into a guid set.
 *
 * @param row The row.
 * @param field The column holding the guid.
 * @param guids The destination guid set.
 */
void StoreGUID(DumpRow const& row, uint32 field, std::set<uint32>& guids)
{
    uint32 guid = row.values[field] ? static_cast<uint32>(std::strtoul(row.values[field]->c_str(), NULL, 10)) : uint32(0);
    if (guid)
    {
        guids.insert(guid);
    }
}

/**
 * @brief Stores a tokenized guid extracted from a text column of a row into a guid set.
 *
 * @param row The row.
 * @param data The column holding the tokenized data.
 * @param field The token index containing the guid.
 * @param guids The destination guid set.
 */
void StoreGUID(DumpRow const& row, uint32 data, uint32 field, std::set<uint32>& guids)
{
    std::string dataStr = row.values[data] ? *row.values[data] : std::string();
    uint32 guid = atoi(gettoknth(dataStr, field).c_str());
    if (guid)
    {
        guids.insert(guid);
    }
}

// Writing - High-level functions
void PlayerDumpWriter::DumpTableContent(std::string& dump, uint32 guid, char const* tableFrom, char const* tableTo, DumpTableType type)
{
    GUIDs const* guids = NULL;
    char const* fieldname = NULL;

    switch (type)
    {
        case DTT_ITEM:      fieldname = "guid";      guids = &items; break;
        case DTT_ITEM_GIFT: fieldname = "item_guid"; guids = &items; break;
        case DTT_ITEM_LOOT: fieldname = "guid";      guids = &items; break;
        case DTT_PET:       fieldname = "owner";                     break;
        case DTT_PET_TABLE: fieldname = "guid";      guids = &pets;  break;
        case DTT_PET_DECL:  fieldname = "id";                        break;
        case DTT_VOID_STORAGE: fieldname = "playerGuid";             break;
        case DTT_ITEM_REFUND: fieldname = "playerGuid";              break;
        case DTT_MAIL:      fieldname = "receiver";                  break;
        case DTT_MAIL_ITEM: fieldname = "mail_id";   guids = &mails; break;
        default:            fieldname = "guid";                      break;
    }

    // for guid set stop if set is empty
    if (guids && guids->empty())
    {
        return;                                              // nothing to do
    }

    // setup for guids case start position
    GUIDs::const_iterator guids_itr;
    if (guids)
    {
        guids_itr = guids->begin();
    }

    do
    {
        std::string wherestr;

        if (guids)                                          // set case, get next guids string
        {
            wherestr = GenerateWhereStr(fieldname, *guids, guids_itr);
        }
        else                                                // not set case, get single guid string
        {
            wherestr = GenerateWhereStr(fieldname, guid);
        }

        // fetch table columns
        std::string tableColumnNamesStr = "";
        std::vector<std::string> columnNames = CharacterDumpRepository::QueryColumnNames(tableFrom);
        if (columnNames.empty())
        {
            return;
        }

        for (std::string const& columnName : columnNames)
        {
            tableColumnNamesStr += "`" + columnName  +"`,";
        }
        // remove last character of tableColumnNamesStr = ","
        tableColumnNamesStr.pop_back();

        // fetch results of the table
        std::vector<DumpRow> rows = CharacterDumpRepository::QueryRows(tableFrom, tableColumnNamesStr, wherestr);
        if (rows.empty())
        {
            return;
        }

        for (DumpRow const& row : rows)
        {
            // collect guids
            switch (type)
            {
                case DTT_INVENTORY:
                    StoreGUID(row, 3, items); break;        // item guid collection (character_inventory.item)
                case DTT_PET:
                    StoreGUID(row, 0, pets);  break;        // pet petnumber collection (character_pet.id)
                case DTT_MAIL:
                    StoreGUID(row, 0, mails); break;        // mail id collection (mail.id)
                case DTT_MAIL_ITEM:
                    StoreGUID(row, 1, items); break;        // item guid collection (mail_items.item_guid)
                default:                       break;
            }

            dump += CreateDumpString(tableTo, tableColumnNamesStr.c_str(), row);
            dump += "\n";
        }
    }
    while (guids && guids_itr != guids->end());             // not set case iterate single time, set case iterate for all guids
}

/**
 * @brief Builds the full text dump for a player character.
 *
 * @param guid The character guid.
 * @return std::string The serialized player dump text.
 */
std::string PlayerDumpWriter::GetDump(uint32 guid)
{
    std::string dump;

    dump += "IMPORTANT NOTE: This sql queries not created for apply directly, use '.pdump load' command in console or client chat instead.\n";
    dump += "IMPORTANT NOTE: NOT APPLY ITS DIRECTLY to character DB or you will DAMAGE and CORRUPT character DB\n";

    // revision check guard
    // Check the revision of character DB which will be the first  line of the whole version/structure set
    std::optional<CharacterDbVersionRow> version = CharacterDumpRepository::QueryVersion();

    if (version)
    {
        dump += "DUMPED_WITH:"+std::to_string(version->version)
        + "." + std::to_string(version->structure) + ".X "
        +" CHAR. DB VERSION ( "
        + version->description + " / "
        + version->comment  +
         ")\n\n"
        ;
    }
    else
    {
        sLog.outError("Character DB not have 'db_version' table");
    }

    for (DumpTable* itr = &dumpTables[0]; itr->isValid(); ++itr)
    {
        DumpTableContent(dump, guid, itr->name, itr->name, itr->type);
    }

    // TODO: Add instance/group..
    // TODO: Add a dump level option to skip some non-important tables

    return dump;
}

/**
 * @brief Writes a player dump to a file.
 *
 * @param file The destination filename.
 * @param guid The character guid.
 * @return DumpReturn The dump operation result.
 */
DumpReturn PlayerDumpWriter::WriteDump(const std::string& file, uint32 guid)
{
    FILE* fout = fopen(file.c_str(), "w");
    if (!fout)
    {
        return DUMP_FILE_OPEN_ERROR;
    }

    std::string dump = GetDump(guid);

    fprintf(fout, "%s\n", dump.c_str());
    fclose(fout);
    return DUMP_SUCCESS;
}

// Reading - High-level functions
#define ROLLBACK(DR) {CharacterTransaction::Rollback(); fclose(fin); return (DR);}

/**
 * @brief Loads a player dump file into an account under a target character name or guid.
 *
 * @param file The source dump filename.
 * @param account The destination account id.
 * @param name The destination character name.
 * @param guid The optional destination guid.
 * @return DumpReturn The import operation result.
 */
DumpReturn PlayerDumpReader::LoadDump(const std::string& file, uint32 account, std::string name, uint32 guid)
{
    bool nameInvalidated = false;                           // set when name changed or will requested changed at next login

    // check character count
    uint32 charcount = sAccountMgr.GetCharactersCount(account);
    if (charcount >= 10)
    {
        return DUMP_TOO_MANY_CHARS;
    }

    FILE* fin = fopen(file.c_str(), "r");
    if (!fin)
    {
        return DUMP_FILE_OPEN_ERROR;
    }

    char newguid[20], chraccount[20], newpetid[20], currpetid[20], lastpetid[20];

    // make sure the same guid doesn't already exist and is safe to use
    bool incHighest = true;
    if (guid != 0 && guid < sObjectMgr.m_CharGuids.GetNextAfterMaxUsed())
    {
        if (CharacterDumpRepository::QueryGuidInUse(guid))
        {
            guid = sObjectMgr.m_CharGuids.GetNextAfterMaxUsed();
        }
        else
        {
            incHighest = false;
        }
    }
    else
    {
        guid = sObjectMgr.m_CharGuids.GetNextAfterMaxUsed();
    }

    // normalize the name if specified and check if it exists
    if (!normalizePlayerName(name))
    {
        name.clear();
    }

    if (ObjectMgr::CheckPlayerName(name, true) == CHAR_NAME_SUCCESS)
    {
        CharacterDumpRepository::EscapeString(name);        // for safe, we use name only for sql quearies anyway
        if (CharacterDumpRepository::QueryNameInUse(name))
        {
            name .clear();                                      // use the one from the dump
        }
    }
    else
    {
        name.clear();
    }

    // name encoded or empty

    snprintf(newguid, 20, "%u", guid);
    snprintf(chraccount, 20, "%u", account);
    snprintf(newpetid, 20, "%u", sObjectMgr.GeneratePetNumber());
    snprintf(lastpetid, 20, "%s", "");

    std::map<uint32, uint32> items;
    std::map<uint32, uint32> mails;
    std::map<uint32, uint32> eqsets;
    char buf[32000] = "";

    // Decoupling D7c: what the `characters` line carries, picked up as it goes past and
    // handed to the character cache once the transaction has committed.
    std::string cachedName;
    uint8 cachedRace = 0;
    uint8 cachedClass = 0;
    uint8 cachedLevel = 0;

    typedef std::map<uint32, uint32> PetIds;                // old->new petid relation
    typedef PetIds::value_type PetIdsPair;
    PetIds petids;

    CharacterTransaction::Begin();
    while (!feof(fin))
    {
        if (!fgets(buf, 32000, fin))
        {
            if (feof(fin))
            {
                break;
            }
            ROLLBACK(DUMP_FILE_BROKEN);
        }

        std::string line; line.assign(buf);

        // skip empty strings
        size_t nw_pos = line.find_first_not_of(" \t\n\r\7");
        if (nw_pos == std::string::npos)
        {
            continue;
        }

        // skip NOTE
        if (line.substr(nw_pos, 15) == "IMPORTANT NOTE:")
        {
            continue;
        }

        // Check db version corresp.
        std::string dbVersionLinePrefix = line.substr(nw_pos, 12);

        if (dbVersionLinePrefix =="DUMPED_WITH:")
        {
            std::optional<CharacterDbVersionRow> version = CharacterDumpRepository::QueryVersion();

            if (version)
            {
                // Only version / structure is needed
                std::string dbversion = std::to_string(version->version) + "." + std::to_string(version->structure)+".X";
                size_t dbversionLen = dbversion.size();

                std::string dbversionInDumpFile = line.substr(nw_pos+12, dbversionLen);

                if (dbversionInDumpFile != dbversion)
                {
                    sLog.outError("LoadPlayerDump: Cannot load player dump - file version is %s, DB needs %s", dbversionInDumpFile.c_str(), dbversion.c_str());
                    ROLLBACK(DUMP_DB_VERSION_MISMATCH);
                }
                else
                {
                    continue;
                }
            }
        }

        // determine table name and load type
        std::string tn = gettablename(line);
        if (tn.empty())
        {
            sLog.outError("LoadPlayerDump: Can't extract table name from line: '%s'!", line.c_str());
            ROLLBACK(DUMP_FILE_BROKEN);
        }

        DumpTableType type = DTT_CHARACTER;                 // Fixed: Using uninitialized memory 'type'
        DumpTable* dTable = &dumpTables[0];
        for (; dTable->isValid(); ++dTable)
        {
            if (tn == dTable->name)
            {
                type = dTable->type;
                break;
            }
        }

        if (!dTable->isValid())
        {
            sLog.outError("LoadPlayerDump: Unknown table: '%s'!", tn.c_str());
            ROLLBACK(DUMP_FILE_BROKEN);
        }

        bool execute_ok = true;                             // false, if need skip soem query

        // change the data to server values
        switch (type)
        {
            case DTT_CHAR_TABLE:
                if (!changenth(line, 1, newguid))           // character_*.guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                // Decoupling D7i, fix round 1: GMTicketMgr::Create now chooses ticket ids
                // itself, so a ticket row written here must raise its counter. (Column 1
                // of `character_ticket` is `ticket_id`, not the owner, so the line above
                // overwrites the ticket id with the new character guid -- a pre-existing
                // defect this PR does not fix; the counter follows whatever lands.)
                if (tn == "character_ticket")
                {
                    sTicketMgr.NoteTicketIdInUse(uint32(atoi(getnth(line, 1).c_str())));
                }
                break;

            case DTT_VOID_STORAGE:                          // itemId, playerGuid, ...
                // A new storage id and the new owner; the creator stays, as an item's does.
                if (!changenth(line, 1, std::to_string(VoidStorageRepository::NextId()).c_str()) ||
                    !changenth(line, 2, newguid))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;

            case DTT_CHAR_NAME_TABLE:
                if (nameInvalidated)                        // ignore declined names if name will changed in some way
                {
                    execute_ok = false;
                    break;
                }

                if (!changenth(line, 1, newguid))           // character_*.guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;

            case DTT_CHARACTER:
            {
                if (!changenth(line, 1, newguid))           // characters.guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                if (!changenth(line, 2, chraccount))        // characters.account update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                if (name.empty())
                {
                    // check if the original name already exists
                    name = getnth(line, 3);                 // characters.name
                    CharacterDumpRepository::EscapeString(name);

                    if (CharacterDumpRepository::QueryNameInUse(name))
                    {

                        if (!changenth(line, 36, "1"))      // characters.at_login set to "rename on login"
                        {
                            ROLLBACK(DUMP_FILE_BROKEN);
                        }

                        nameInvalidated = true;
                    }
                }
                else
                {
                    if (!changenth(line, 3, name.c_str()))  // characters.name update
                    {
                        ROLLBACK(DUMP_FILE_BROKEN);
                    }

                    nameInvalidated = true;
                }

                // Decoupling D7c: this line IS the `characters` row, so it is where the
                // character cache learns about the character -- otherwise every offline
                // lookup would deny it exists until the next restart. Taken from the line
                // rather than read back afterwards, which would have been one more
                // synchronous query inside the tick.
                //
                // Only the head of the row is used: guid, account and name are the three
                // fields this loader already addresses by position and gets right, and
                // race, class and level sit immediately behind them (verified against the
                // live `characters` table: ordinals 1..7 are guid, account, name, race,
                // class, gender, level). `zone` is NOT taken, and deliberately: it is at
                // ordinal 38, on the far side of the one positional assumption in this file
                // that has already drifted -- `at_login` is written at index 36 above while
                // the table puts it at 37 -- so a zone read from there could be some other
                // column's number. It stays 0 until the next start-up reads the row
                // properly, and the only caller of Player::GetZoneIdFromDB is a start-up
                // repair, which runs after that read.
                cachedName  = getnth(line, 3);
                cachedRace  = uint8(atoi(getnth(line, 4).c_str()));
                cachedClass = uint8(atoi(getnth(line, 5).c_str()));
                cachedLevel = uint8(atoi(getnth(line, 7).c_str()));

                break;
            }
            case DTT_INVENTORY:
            {
                if (!changenth(line, 1, newguid))           // character_inventory.guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                if (!changeGuid(line, 2, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed(), true))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // character_inventory.bag update
                }
                if (!changeGuid(line, 4, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // character_inventory.item update
                }
                break;
            }
            case DTT_ITEM:
            {
                // item, owner, data field:item, owner guid
                if (!changeGuid(line, 1, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // item_instance.guid update
                }
                if (!changenth(line, 2, newguid))           // item_instance.owner_guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                std::string vals = getnth(line, 3);         // item_instance.data get
                if (!changetokGuid(vals, OBJECT_FIELD_GUID + 1, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // item_instance.data.OBJECT_FIELD_GUID update
                }
                if (!changetoknth(vals, ITEM_FIELD_OWNER + 1, newguid))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // item_instance.data.ITEM_FIELD_OWNER update
                }
                if (!changenth(line, 3, vals.c_str()))      // item_instance.data update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;
            }
            case DTT_ITEM_REFUND:                           // itemGuid, playerGuid, ...
            {
                if (!changeGuid(line, 1, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()) ||
                    !changenth(line, 2, newguid))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;
            }
            case DTT_ITEM_GIFT:
            {
                if (!changenth(line, 1, newguid))           // character_gifts.guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                if (!changeGuid(line, 2, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // character_gifts.item_guid update
                }
                break;
            }
            case DTT_ITEM_LOOT:
            {
                // item, owner
                if (!changeGuid(line, 1, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // item_loot.guid update
                }
                if (!changenth(line, 2, newguid))           // item_Loot.owner_guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;
            }
            case DTT_PET:
            {
                // store a map of old pet id to new inserted pet id for use by type 5 tables
                snprintf(currpetid, 20, "%s", getnth(line, 1).c_str());
                if (strlen(lastpetid) == 0)
                {
                    snprintf(lastpetid, 20, "%s", currpetid);
                }

                if (strcmp(lastpetid, currpetid) != 0)
                {
                    snprintf(newpetid, 20, "%d", sObjectMgr.GeneratePetNumber());
                    snprintf(lastpetid, 20, "%s", currpetid);
                }

                std::map<uint32, uint32> :: const_iterator petids_iter = petids.find(atoi(currpetid));

                if (petids_iter == petids.end())
                {
                    petids.insert(PetIdsPair(atoi(currpetid), atoi(newpetid)));
                }

                if (!changenth(line, 1, newpetid))          // character_pet.id update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                if (!changenth(line, 3, newguid))           // character_pet.owner update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                break;
            }
            case DTT_PET_TABLE:                             // pet_aura, pet_spell, pet_spell_cooldown
            {
                snprintf(currpetid, 20, "%s", getnth(line, 1).c_str());

                // lookup currpetid and match to new inserted pet id
                std::map<uint32, uint32> :: const_iterator petids_iter = petids.find(atoi(currpetid));
                if (petids_iter == petids.end())            // couldn't find new inserted id
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                snprintf(newpetid, 20, "%d", petids_iter->second);

                if (!changenth(line, 1, newpetid))          // pet_*.guid -> petid in fact
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                break;
            }
            case DTT_PET_DECL:                              // character_pet_declinedname
            {
                snprintf(currpetid, 20, "%s", getnth(line, 1).c_str());

                // lookup currpetid and match to new inserted pet id
                std::map<uint32, uint32> :: const_iterator petids_iter = petids.find(atoi(currpetid));
                if (petids_iter == petids.end())            // couldn't find new inserted id
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                snprintf(newpetid, 20, "%d", petids_iter->second);

                if (!changenth(line, 1, newpetid))          // character_pet_declinedname.id
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                if (!changenth(line, 2, newguid))           // character_pet_declinedname.owner update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }

                break;
            }
            case DTT_MAIL:                                  // mail
            {
                if (!changeGuid(line, 1, mails, sObjectMgr.m_MailIds.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // mail.id update
                }
                if (!changenth(line, 6, newguid))           // mail.receiver update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;
            }
            case DTT_MAIL_ITEM:                             // mail_items
            {
                if (!changeGuid(line, 1, mails, sObjectMgr.m_MailIds.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // mail_items.id
                }
                if (!changeGuid(line, 2, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);              // mail_items.item_guid
                }
                if (!changenth(line, 4, newguid))           // mail_items.receiver
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                break;
            }
            case DTT_EQSET_TABLE:
            {
                if (!changenth(line, 1, newguid))           // character_equipmentsets.guid update
                {
                    ROLLBACK(DUMP_FILE_BROKEN);
                }
                if (!changeGuid(line, 2, eqsets, sObjectMgr.m_EquipmentSetIds.GetNextAfterMaxUsed()))
                {
                    ROLLBACK(DUMP_FILE_BROKEN);             // character_equipmentsets.setguid
                }
                for (int i = 0; i < 19; ++i)                // character_equipmentsets.item0..item18
                    if (!changeGuid(line, 6 + i, items, sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed()))
                    {
                        ROLLBACK(DUMP_FILE_BROKEN);
                    }
                break;
            }
            default:
                sLog.outError("Unknown dump table type: %u", type);
                break;
        }

        if (execute_ok && !CharacterDumpRepository::Execute(line))
        {
            ROLLBACK(DUMP_FILE_BROKEN);
        }
    }

    CharacterTransaction::Commit();

    // Decoupling D7c: the row exists now, so the cache is told about it. Nothing is read
    // back; every field below was taken off the `characters` line as it was written.
    if (!cachedName.empty())
    {
        if (cachedLevel < 1 || cachedLevel > STRONG_MAX_LEVEL ||
            !((1 << (cachedClass - 1)) & CLASSMASK_ALL_PLAYABLE))
        {
            // Loud rather than silent: the only way to get here with a dump the version
            // check accepted is that the head of the `characters` row has moved, which
            // would also have moved what this loader rewrites.
            sLog.outError("LoadPlayerDump: the `characters` row for guid %u reads back as race %u, class %u, level %u -- "
                          "the character cache is taking it as it stands, but those columns look wrong",
                          guid, uint32(cachedRace), uint32(cachedClass), uint32(cachedLevel));
        }

        CharacterCacheEntry cached;
        cached.guid        = ObjectGuid(HIGHGUID_PLAYER, guid);
        cached.accountId   = account;
        cached.name        = cachedName;
        cached.race        = cachedRace;
        cached.playerClass = cachedClass;
        cached.level       = cachedLevel;
        cached.zoneId      = 0;                             // see the DTT_CHARACTER case
        sCharacterCache.Add(cached);
    }

    // FIXME: current code with post-updating guids not safe for future per-map threads
    sObjectMgr.m_ItemGuids.Set(sObjectMgr.m_ItemGuids.GetNextAfterMaxUsed() + items.size());
    sObjectMgr.m_MailIds.Set(sObjectMgr.m_MailIds.GetNextAfterMaxUsed() +  mails.size());
    sObjectMgr.m_EquipmentSetIds.Set(sObjectMgr.m_EquipmentSetIds.GetNextAfterMaxUsed() + eqsets.size());

    if (incHighest)
    {
        sObjectMgr.m_CharGuids.Set(sObjectMgr.m_CharGuids.GetNextAfterMaxUsed() + 1);
    }

    fclose(fin);

    return DUMP_SUCCESS;
}
