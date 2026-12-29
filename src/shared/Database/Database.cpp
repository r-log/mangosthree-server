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

#include <iterator>
#include <functional>
#include <mutex>
#include <cassert>
#include <string>
#include "Common/TimeConstants.h"
#include <algorithm>
#include <vector>
#include "Threading/Threading.h"
#include "Utilities/Errors.h"
#include "DatabaseEnv.h"
#include "Config/Config.h"
#include "Database/SqlOperations.h"
#include "Common/Version.h"
#include "Utilities/Util.h"
#include <ctime>
#include <iostream>
#include <fstream>
#include <memory>
#include <cstdlib>

#define MIN_CONNECTION_POOL_SIZE 1
#define MAX_CONNECTION_POOL_SIZE 16

bool QueryFormatFailed(int res, const char* format)
{
    if (res >= 0 && res < MAX_QUERY_LEN)
    {
        return false;
    }

    if (res < 0)
    {
        sLog.outError("SQL Query could not be formatted (and not executed) for format: %s",
                      format);
    }
    else
    {
        sLog.outError("SQL Query truncated (and not executed): needs %d bytes, buffer is %d, "
                      "for format: %s", res, int(MAX_QUERY_LEN), format);
    }

    return true;
}

struct DBVersion
{
    std::string dbname;
    std::string expected_version;
    std::string expected_structure;
    std::string minimal_expected_content; // Minimal because core can starts with some missing contents
    std::string description;
};

const DBVersion databaseVersions[COUNT_DATABASES] = {
    { "World", Version::GetWorldDBVersion(), Version::GetWorldDBStructure(), Version::GetWorldDBContent(), Version::GetWorldDBUpdateDescription() }, // DATABASE_WORLD
    { "Realmd", Version::GetRealmDBVersion(), Version::GetRealmDBStructure(), Version::GetRealmDBContent(), Version::GetRealmDBUpdateDescription() }, // DATABASE_REALMD
    { "Character", Version::GetCharDBVersion(), Version::GetCharDBStructure(), Version::GetCharDBContent(), Version::GetCharDBUpdateDescription() }, // DATABASE_CHARACTER
};

//////////////////////////////////////////////////////////////////////////
SqlPreparedStatement* SqlConnection::CreateStatement(const std::string& fmt)
{
    return new SqlPlainPreparedStatement(fmt, *this);
}

void SqlConnection::FreePreparedStatements()
{
    SqlConnection::Lock guard(this);

    size_t nStmts = m_holder.size();
    for (size_t i = 0; i < nStmts; ++i)
    {
        delete m_holder[i];
    }

    m_holder.clear();
}

SqlPreparedStatement* SqlConnection::GetStmt(uint32 nIndex)
{
    // resize stmt container
    if (m_holder.size() <= nIndex)
    {
        m_holder.resize(nIndex + 1, NULL);
    }

    SqlPreparedStatement* pStmt = NULL;

    // create stmt if needed
    if (m_holder[nIndex] == NULL)
    {
        // obtain SQL request string
        std::string fmt = m_db.GetStmtString(nIndex);
        MANGOS_ASSERT(fmt.length());
        // allocate SQlPreparedStatement object
        pStmt = CreateStatement(fmt);
        // prepare statement
        if (!pStmt->prepare())
        {
            MANGOS_ASSERT(false && "Unable to prepare SQL statement");
            return NULL;
        }

        // save statement in internal registry
        m_holder[nIndex] = pStmt;
    }
    else
    {
        pStmt = m_holder[nIndex];
    }

    return pStmt;
}

bool SqlConnection::ExecuteStmt(int nIndex, const SqlStmtParameters& id)
{
    if (nIndex == -1)
    {
        return false;
    }

    // get prepared statement object
    SqlPreparedStatement* pStmt = GetStmt(nIndex);
    // bind parameters
    pStmt->bind(id);
    // execute statement
    return pStmt->execute();
}

//////////////////////////////////////////////////////////////////////////
Database::~Database()
{
    StopServer();
}

bool Database::Initialize(const char* infoString, int nConns /*= 1*/)
{
    // Enable logging of SQL commands (usually only GM commands)
    // (See method: PExecuteLog)
    m_logSQL = sConfig.GetBoolDefault("LogSQL", false);
    m_logsDir = sConfig.GetStringDefault("LogsDir", "");
    if (!m_logsDir.empty())
    {
        if ((m_logsDir.at(m_logsDir.length() - 1) != '/') && (m_logsDir.at(m_logsDir.length() - 1) != '\\'))
        {
            m_logsDir.append("/");
        }
    }

    m_pingIntervallms = sConfig.GetIntDefault("MaxPingTime", 30) * (MINUTE * 1000);

    // create DB connections

    // setup connection pool size
    if (nConns < MIN_CONNECTION_POOL_SIZE)
    {
        m_nQueryConnPoolSize = MIN_CONNECTION_POOL_SIZE;
    }
    else if (nConns > MAX_CONNECTION_POOL_SIZE)
    {
        m_nQueryConnPoolSize = MAX_CONNECTION_POOL_SIZE;
    }
    else
    {
        m_nQueryConnPoolSize = nConns;
    }

    // create connection pool for sync requests
    for (int i = 0; i < m_nQueryConnPoolSize; ++i)
    {
        SqlConnection* pConn = CreateConnection();
        if (!pConn->Initialize(infoString))
        {
            delete pConn;
            return false;
        }

        m_pQueryConnections.push_back(pConn);
    }

    // create and initialize connection for async requests
    m_pAsyncConn = CreateConnection();
    if (!m_pAsyncConn->Initialize(infoString))
    {
        return false;
    }

    m_pResultQueue = new SqlResultQueue;

    InitDelayThread();
    return true;
}

void Database::StopServer()
{
    HaltDelayThread();

    delete m_pResultQueue;
    delete m_pAsyncConn;

    m_pResultQueue = NULL;
    m_pAsyncConn = NULL;

    for (size_t i = 0; i < m_pQueryConnections.size(); ++i)
    {
        delete m_pQueryConnections[i];
    }

    m_pQueryConnections.clear();
}

SqlDelayThread* Database::CreateDelayThread()
{
    assert(m_pAsyncConn);
    return new SqlDelayThread(this, m_pAsyncConn);
}

void Database::InitDelayThread()
{
    assert(!m_delayThread);

    // New delay thread for delay execute
    m_threadBody = CreateDelayThread();              // will deleted at m_delayThread delete
    m_TransStorage = new DBTransHelperTSS();
    m_delayThread = new MaNGOS::Thread(m_threadBody);
}

void Database::HaltDelayThread()
{
    if (!m_threadBody || !m_delayThread)
    {
        return;
    }

    m_threadBody->Stop();                                   // Stop event
    m_delayThread->wait();                                  // Wait for flush to DB
    delete m_TransStorage;
    delete m_delayThread;                                   // This also deletes m_threadBody
    m_delayThread = NULL;
    m_threadBody = NULL;
    m_TransStorage=NULL;
}

void Database::ThreadStart()
{
}

void Database::ThreadEnd()
{
}

void Database::ProcessResultQueue()
{
    if (m_pResultQueue)
    {
        m_pResultQueue->Update();
    }
}

size_t Database::GetDelayQueueDepth() const
{
    // The pointee is not const here, and LockedQueue::size() takes its own lock, so this
    // is const in the sense that matters: it changes nothing about the database.
    return m_threadBody ? m_threadBody->QueueDepth() : 0;
}

// ---- test seam (mangos_tests only; NO production caller) ----

void Database::AttachTestConnections(SqlConnection* query, SqlConnection* async, SqlResultQueue* results)
{
    // Whatever a previous attachment left behind goes first, so Attach/Attach is not a leak.
    DetachTestConnections();

    m_pQueryConnections.push_back(query);
    m_nQueryConnPoolSize = 1;
    m_pAsyncConn = async;
    m_pResultQueue = results;

    // What Initialize() -> InitDelayThread() builds, minus the thread. The TSS slot is what
    // Execute()/BeginTransaction() dereference; the body is what AsyncQuery() and
    // DelayQueryHolder() queue onto. Both are ours to delete in Detach; the thread itself is
    // deliberately absent, so nothing runs until ExecuteQueuedForTest() says so.
    m_TransStorage = new DBTransHelperTSS();
    m_threadBody = new SqlDelayThread(this, async);
}

void Database::DetachTestConnections()
{
    // The body first, while the async connection it drains through is still ours to use:
    // ~SqlDelayThread() runs whatever is still queued.
    delete m_threadBody;
    m_threadBody = NULL;

    delete m_TransStorage;
    m_TransStorage = NULL;

    // Handed to us, never owned: the caller destroys all three.
    m_pQueryConnections.clear();
    m_nQueryConnPoolSize = 1;
    m_pAsyncConn = NULL;
    m_pResultQueue = NULL;
}

void Database::ExecuteQueuedForTest()
{
    if (m_threadBody)
    {
        m_threadBody->ProcessRequests();
    }
}

void Database::HaltDelayThreadForTest()
{
    // Exactly what HaltDelayThread() leaves behind, minus the thread it has to stop and join:
    // the worker body and the per-thread transaction slot are gone, the connections and the
    // result queue are untouched. Nothing here can run, so ~SqlDelayThread()'s sweep of the
    // queue is the last thing that does -- as on a real halt.
    delete m_threadBody;
    m_threadBody = NULL;

    delete m_TransStorage;
    m_TransStorage = NULL;
}

void Database::escape_string(std::string& str)
{
    if (str.empty())
    {
        return;
    }

    if (m_pQueryConnections.empty())                        // never Initialize()d: no
    {                                                       // character set to escape for
        return;
    }

    if (TickGuard::Active())
    {
        TickGuard::Violation("escape_string");
    }

    // It DOES matter which connection, and it matters that the lock is held:
    // mysql_real_escape_string reads the connection's character set, and connection
    // zero may be running a query on another thread at the same moment. The old
    // comment said the choice was free -- the sharing was the problem, not the choice.
    std::unique_ptr<char[]> buf(new char[str.size() * 2 + 1]);
    SqlConnection::Lock guard(m_pQueryConnections[0]);
    guard->escape_string(buf.get(), str.c_str(), str.size());
    str = buf.get();
}

SqlConnection* Database::getQueryConnection(const char* sql /*= ""*/)
{
    // The one counted point for the whole pooled-query family: Query and QueryNamed come
    // through here after their D1 null guard and before they take the connection's lock,
    // and PQuery/PQueryNamed only format and call those -- so a PQuery counts once, with
    // its formatted SQL.
    if (TickGuard::Active())
    {
        TickGuard::Violation(sql);
    }

    int nCount = 0;

    if (m_nQueryCounter == long(1 << 31))
    {
        m_nQueryCounter = 0;
    }
    else
    {
        nCount = ++m_nQueryCounter;
    }

    return m_pQueryConnections[nCount % m_nQueryConnPoolSize];
}

void Database::Ping()
{
    if (!m_pAsyncConn || m_pQueryConnections.empty())       // never Initialize()d: nothing to ping
    {
        return;
    }

    if (TickGuard::Active())
    {
        TickGuard::Violation("Ping");
    }

    const char* sql = "SELECT 1";

    {
        SqlConnection::Lock guard(m_pAsyncConn);
        delete guard->Query(sql);
    }

    for (int i = 0; i < m_nQueryConnPoolSize; ++i)
    {
        SqlConnection::Lock guard(m_pQueryConnections[i]);
        delete guard->Query(sql);
    }
}

bool Database::PExecuteLog(const char* format, ...)
{
    if (!format)
    {
        return false;
    }

    va_list ap;
    char szQuery [MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (QueryFormatFailed(res, format))
    {
        return false;
    }

    if (m_logSQL)
    {
        time_t curr;
        time(&curr);                                        // get current time_t value
        const std::tm local = safe_localtime(curr);
        char fName[128];
        snprintf(fName, sizeof(fName), "%04d-%02d-%02d_logSQL.sql",
                 local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);

        FILE* log_file;
        std::string logsDir_fname = m_logsDir + fName;
        log_file = fopen(logsDir_fname.c_str(), "a");
        if (log_file)
        {
            fprintf(log_file, "%s;\n", szQuery);
            fclose(log_file);
        }
        else
        {
            // The file could not be opened
            sLog.outError("SQL-Logging is disabled - Log file for the SQL commands could not be openend: %s", fName);
        }
    }

    return Execute(szQuery);
}

QueryResult* Database::PQuery(const char* format, ...)
{
    if (!format)
    {
        return NULL;
    }

    va_list ap;
    char szQuery [MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (QueryFormatFailed(res, format))
    {
        return NULL;
    }

    return Query(szQuery);
}

QueryNamedResult* Database::PQueryNamed(const char* format, ...)
{
    if (!format)
    {
        return NULL;
    }

    va_list ap;
    char szQuery [MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (QueryFormatFailed(res, format))
    {
        return NULL;
    }

    return QueryNamed(szQuery);
}

bool Database::Execute(const char* sql)
{
    // Not just !m_pAsyncConn: after HaltDelayThread() the connection outlives the transaction
    // slot and the worker, and the shutdown drain can reach this from a callback (D7a fix 1).
    if (!CanDelayWork())
    {
        return false;
    }

    SqlTransaction* pTrans = (*m_TransStorage)->get();
    if (pTrans)
    {
        // add SQL request to trans queue
        pTrans->DelayExecute(new SqlPlainRequest(sql));
    }
    else
    {
        // if async execution is not available
        if (!m_bAllowAsyncTransactions)
        {
            return DirectExecute(sql);
        }

        // Simple sql statement
        m_threadBody->Delay(new SqlPlainRequest(sql));
    }

    return true;
}

bool Database::PExecute(const char* format, ...)
{
    if (!format)
    {
        return false;
    }

    va_list ap;
    char szQuery [MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (QueryFormatFailed(res, format))
    {
        return false;
    }

    return Execute(szQuery);
}

bool Database::DirectPExecute(const char* format, ...)
{
    if (!format)
    {
        return false;
    }

    va_list ap;
    char szQuery [MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (QueryFormatFailed(res, format))
    {
        return false;
    }

    return DirectExecute(szQuery);
}

bool Database::AsyncQuery(std::function<void(QueryResult*)> callback, const char* sql)
{
    if (!sql || !m_pResultQueue)
    {
        return false;
    }

    // Past BeginShutdown() the result queue is drained exactly once more, on the world
    // thread; a callback queued after that pass would never run. Refuse instead.
    if (m_shutdown.load())
    {
        return false;
    }

    return m_threadBody->Delay(new SqlQuery(sql, new MaNGOS::QueryCallback(std::move(callback)), m_pResultQueue));
}

bool Database::AsyncPQuery(std::function<void(QueryResult*)> callback, const char* format, ...)
{
    if (!format)
    {
        return false;
    }

    if (m_shutdown.load())                                  // do not even format it
    {
        return false;
    }

    va_list ap;
    char szQuery[MAX_QUERY_LEN];
    va_start(ap, format);
    int res = vsnprintf(szQuery, MAX_QUERY_LEN, format, ap);
    va_end(ap);

    if (QueryFormatFailed(res, format))
    {
        return false;
    }

    return AsyncQuery(std::move(callback), szQuery);
}

bool Database::DelayQueryHolder(std::function<void(QueryResult*, SqlQueryHolder*)> callback, SqlQueryHolder* holder)
{
    if (!holder || !m_pResultQueue)
    {
        return false;
    }

    if (m_shutdown.load())
    {
        return false;
    }

    return holder->Execute(new MaNGOS::QueryHolderCallback(std::move(callback), holder), m_threadBody, m_pResultQueue);
}

bool Database::BeginTransaction()
{
    if (!CanDelayWork())
    {
        return false;
    }

    // initiate transaction on current thread
    // currently we do not support queued transactions
    (*m_TransStorage)->init();
    return true;
}

bool Database::CommitTransaction()
{
    if (!CanDelayWork())
    {
        return false;
    }

    // check if we have pending transaction
    if (!(*m_TransStorage)->get())
    {
        return false;
    }

    // if async execution is not available
    if (!m_bAllowAsyncTransactions)
    {
        return CommitTransactionDirect();
    }

    // add SqlTransaction to the async queue
    m_threadBody->Delay((*m_TransStorage)->detach());
    return true;
}

void Database::AddTransactionOwner(uint32 owner)
{
    if (CanDelayWork() && (*m_TransStorage)->get())
    {
        (*m_TransStorage)->get()->AddOwner(owner);
    }
}

bool Database::PendingTransactionHasOwner(uint32 owner)
{
    if (!CanDelayWork() || !(*m_TransStorage)->get())
    {
        return false;
    }
    std::vector<uint32> const& owners = (*m_TransStorage)->get()->Owners();
    return std::find(owners.begin(), owners.end(), owner) != owners.end();
}

bool Database::HasPendingTransaction()
{
    return CanDelayWork() && (*m_TransStorage)->get();
}

void Database::AddTransactionUndo(std::function<void()> undo)
{
    if (HasPendingTransaction())
    {
        (*m_TransStorage)->get()->AddUndo(std::move(undo));
    }
}

void Database::ReportFailedTransaction(std::vector<uint32> const& owners, std::vector<std::function<void()>> undos)
{
    LOCK_GUARD guard(m_failedGuard);
    m_failedOwners.insert(owners.begin(), owners.end());
    std::move(undos.begin(), undos.end(), std::back_inserter(m_failedUndos));
}

std::vector<std::function<void()>> Database::TakeFailedTransactionUndos()
{
    LOCK_GUARD guard(m_failedGuard);
    std::vector<std::function<void()>> undos;
    undos.swap(m_failedUndos);
    return undos;
}

std::vector<uint32> Database::TakeFailedTransactionOwners()
{
    LOCK_GUARD guard(m_failedGuard);
    std::vector<uint32> owners(m_failedOwners.begin(), m_failedOwners.end());
    m_failedOwners.clear();
    return owners;
}

bool Database::CommitTransactionDirect()
{
    if (!CanDelayWork())
    {
        return false;
    }

    // check if we have pending transaction
    if (!(*m_TransStorage)->get())
    {
        return false;
    }

    // directly execute SqlTransaction
    SqlTransaction* pTrans = (*m_TransStorage)->detach();
    pTrans->Execute(m_pAsyncConn);
    delete pTrans;

    return true;
}

bool Database::CommitTransactionChecked()
{
    if (!CanDelayWork())
    {
        return false;
    }

    if (!(*m_TransStorage)->get())
    {
        return false;
    }

    // One count for the whole call, after the guards and before every one of the three
    // paths below -- each of which blocks: two execute the transaction on this thread,
    // and the third parks on the future until the delay thread has run it.
    if (TickGuard::Active())
    {
        TickGuard::Violation("CommitTransactionChecked");
    }

    // Async not available (startup, or -t): run it here and return the REAL result.
    // Not CommitTransactionDirect(), which discards that bool. detach() clears the TSS
    // slot so the next BeginTransaction() does not trip the assert in TransHelper::init().
    if (!m_bAllowAsyncTransactions)
    {
        SqlTransaction* pTrans = (*m_TransStorage)->detach();
        bool res = pTrans->Execute(m_pAsyncConn);
        delete pTrans;
        return res;
    }

    // If the delay thread has stopped, enqueuing a blocking transaction onto it would
    // block this caller forever: nothing will drain the queue or fulfil the promise.
    // Checked BEFORE the promise is built -- abandoning a stack-frame promise while a
    // queued op still holds its address is a use-after-free, so a timeout is not an
    // option. The residual race is closed by shutdown ordering: the world thread is torn
    // down before the delay thread, so no world caller is here while it stops.
    if (!m_threadBody->IsRunning())
    {
        SqlTransaction* t = (*m_TransStorage)->detach();
        bool r = t->Execute(m_pAsyncConn);
        delete t;
        return r;
    }

    // Queued like every other write, so ordering holds, then blocked on the result. The
    // promise and future live on THIS parked frame, which is why they outlive the op.
    std::promise<bool> prom;
    std::future<bool> fut = prom.get_future();
    SqlTransaction* pTrans = (*m_TransStorage)->detach();
    m_threadBody->Delay(new SqlTransactionResultSignal(pTrans, &prom));
    return fut.get();
}

bool Database::RollbackTransaction()
{
    if (!CanDelayWork())
    {
        return false;
    }

    if (!(*m_TransStorage)->get())
    {
        return false;
    }

    // remove scheduled transaction
    (*m_TransStorage)->reset();

    return true;
}

void PrintNormalYouHaveDatabaseVersion(std::string current_db_version, std::string current_db_structure, std::string current_db_content, std::string description)
{
    sLog.outString("  [A] You have database Version: %s", current_db_version.c_str());
    sLog.outString("                      Structure: %s", current_db_structure.c_str());
    sLog.outString("                        Content: %s", current_db_content.c_str());
    sLog.outString("                    Description: %s", description.c_str());
}

void PrintErrorYouHaveDatabaseVersion(std::string &current_db_version, std::string current_db_structure, std::string current_db_content, std::string description)
{
    sLog.outErrorDb("  [A] You have database Version: %s", current_db_version.c_str());
    sLog.outErrorDb("                      Structure: %s", current_db_structure.c_str());
    sLog.outErrorDb("                        Content: %s", current_db_content.c_str());
    sLog.outErrorDb("                    Description: %s", description.c_str());
}

void PrintNormalDatabaseVersionReferencedByCore(const DBVersion& core_db_requirements)
{
    sLog.outString("  [B] The core references last database Version: %s", core_db_requirements.expected_version.c_str());
    sLog.outString("                                      Structure: %s", core_db_requirements.expected_structure.c_str());
    sLog.outString("                                        Content: %s", core_db_requirements.minimal_expected_content.c_str());
    sLog.outString("                                    Description: %s", core_db_requirements.description.c_str());
}

void PrintErrorYouNeedDatabaseVersionExpectedByCore(const DBVersion& core_db_requirements)
{
    sLog.outErrorDb("  [B] The core needs database Version: %s", core_db_requirements.expected_version.c_str());
    sLog.outErrorDb("                            Structure: %s", core_db_requirements.expected_structure.c_str());
    sLog.outErrorDb("                              Content: %s", core_db_requirements.minimal_expected_content.c_str());
    sLog.outErrorDb("                          Description: %s", core_db_requirements.description.c_str());
}

bool Database::CheckDatabaseVersion(DatabaseTypes database)
{
    const DBVersion& core_db_requirements = databaseVersions[database];

    // Fetch the database version table information
    QueryResult* result = Query("SELECT `version`, `structure`, `content`, `description` FROM `db_version` ORDER BY `version` DESC, `structure` DESC, `content` DESC LIMIT 1");

    // db_version table does not exist or is empty
    if (!result)
    {
        sLog.outErrorDb("The table `db_version` in your [%s] database is missing or corrupt.", core_db_requirements.dbname.c_str());
        sLog.outErrorDb();
        sLog.outErrorDb("  [A] You have database Version: MaNGOS can not verify your database version or its existence!");
        sLog.outErrorDb();
        PrintErrorYouNeedDatabaseVersionExpectedByCore(core_db_requirements);
        sLog.outErrorDb();
        sLog.outErrorDb("Please verify your database location or your database integrity.");

        // The core loading will no go further :
        return false;
    }

    Field* fields = result->Fetch();
    std::string current_db_version = fields[0].GetCppString();
    std::string current_db_structure = fields[1].GetCppString();
    std::string current_db_content = fields[2].GetCppString();
    std::string description = fields[3].GetCppString();

    delete result;

    // Structure does not match the required version
    if (current_db_version != core_db_requirements.expected_version || current_db_structure != core_db_requirements.expected_structure)
    {
        sLog.outErrorDb("The table `db_version` indicates that your [%s] database does not match the expected structure!", core_db_requirements.dbname.c_str());
        sLog.outErrorDb();
        PrintErrorYouHaveDatabaseVersion(current_db_version, current_db_structure, current_db_content, description);
        sLog.outErrorDb();
        PrintErrorYouNeedDatabaseVersionExpectedByCore(core_db_requirements);
        sLog.outErrorDb();
        sLog.outErrorDb("You must apply all updates after [A] to [B] to use MaNGOS with this database.");
        sLog.outErrorDb("These updates are included in the database/%s/Updates folder.", core_db_requirements.dbname.c_str());
        return false;
    }

    bool db_vs_core_content_version_mismatch = false;

    // DB is not up to date, but structure is correct.
    // The 'content' version in the 'db_version' table can be < from the one required by the core
    // See  enum values for :
    //  WORLD_DB_CONTENT_NR
    //  CHAR_DB_CONTENT_NR
    //  REALMD_DB_CONTENT_NR
    // for more information.
    // Numeric: the column is an INT read back as text, and "10" sorts before "2" as a string.
    if (atoi(current_db_content.c_str()) < atoi(core_db_requirements.minimal_expected_content.c_str()))
    {
        // TODO : Should not display with error color but warning (e.g YELLOW) => Create a sLog.outWarningDb() and sLog.outWarning()
        sLog.outErrorDb("You have not updated the core for few DB [%s] updates!", core_db_requirements.dbname.c_str());
        sLog.outErrorDb("Current DB content is %s, core expects %s", current_db_content.c_str(), core_db_requirements.minimal_expected_content.c_str());
        sLog.outErrorDb("It is recommended to run ALL database updates up to the required core version.");
        sLog.outErrorDb("These updates are included in the database/%s/Updates folder.", core_db_requirements.dbname.c_str());
        sLog.outErrorDb("This is ok for now but should not last long.");
        db_vs_core_content_version_mismatch = true;
    }

    // Do not alert if current_db_content > core_db_requirements.minimal_expected_content it can mislead newcomers !

    // In anys cases if there are differences in content : output a recap of the differences :
    if (db_vs_core_content_version_mismatch)
    {
        // TODO : Should not display with error color but warning (e.g YELLOW) => Create a sLog.outWarningDb() and sLog.outWarning()
        sLog.outErrorDb("The table `db_version` indicates that your [%s] database does not match the expected version!", core_db_requirements.dbname.c_str());
        sLog.outErrorDb();
        PrintErrorYouHaveDatabaseVersion(current_db_version, current_db_structure, current_db_content, description);
        sLog.outErrorDb();
        PrintErrorYouNeedDatabaseVersionExpectedByCore(core_db_requirements);
    }
    else
    {
        if (current_db_version == core_db_requirements.expected_version && current_db_structure == core_db_requirements.expected_structure)
        {
            sLog.outString("The table `db_version` indicates that your [%s] database has the same version as the core requirements.", core_db_requirements.dbname.c_str());
            sLog.outString();
        }
        else
        {
            sLog.outString("The table `db_version` indicates that your [%s] database has a higher version than the one referenced by the core."
                "\nYou have probably applied DB updates, and that's a good thing to keep your server up to date.", core_db_requirements.dbname.c_str());
            sLog.outString();
            PrintNormalYouHaveDatabaseVersion(current_db_version, current_db_structure, current_db_content, description);
            sLog.outString();
            PrintNormalDatabaseVersionReferencedByCore(core_db_requirements);
            sLog.outString();
            sLog.outString("You can run the core without any problem like that.");
            sLog.outString();
        }
    }

    return true;
}

bool Database::ExecuteStmt(const SqlStatementID& id, SqlStmtParameters* params)
{
    // The caller hands ownership over (SqlStatement::Execute() detaches its parameters and
    // every path below passes them to something that frees them), so a refusal has to free
    // them too -- the old !m_pAsyncConn return leaked them.
    if (!CanDelayWork())
    {
        delete params;
        return false;
    }

    SqlTransaction* pTrans = (*m_TransStorage)->get();
    if (pTrans)
    {
        // add SQL request to trans queue
        pTrans->DelayExecute(new SqlPreparedRequest(id.ID(), params));
    }
    else
    {
        // if async execution is not available
        if (!m_bAllowAsyncTransactions)
        {
            return DirectExecuteStmt(id, params);
        }

        // Simple sql statement
        m_threadBody->Delay(new SqlPreparedRequest(id.ID(), params));
    }

    return true;
}

bool Database::DirectExecuteStmt(const SqlStatementID& id, SqlStmtParameters* params)
{
    MANGOS_ASSERT(params);
    // Ownership first, so every return below frees the parameters instead of leaking them.
    std::shared_ptr<SqlStmtParameters> p(params);

    // The D1 null guard this point was missing: getAsyncConnection() may be NULL (never
    // Initialize()d, or already halted) and SqlConnection::Lock would dereference it. The
    // count belongs after it, like every other counted point -- a statement that never
    // reaches a connection never waited on one.
    if (!m_pAsyncConn)
    {
        return false;
    }

    if (TickGuard::Active())
    {
        TickGuard::Violation("DirectExecuteStmt");
    }
    // execute statement
    SqlConnection::Lock _guard(getAsyncConnection());
    return _guard->ExecuteStmt(id.ID(), *params);
}

SqlStatement Database::CreateStatement(SqlStatementID& index, const char* fmt)
{
    int nId = -1;
    // check if statement ID is initialized
    if (!index.initialized())
    {
        // convert to lower register
        std::string szFmt(fmt);
        // count input parameters
        int nParams = std::count(szFmt.begin(), szFmt.end(), '?');
        // find existing or add a new record in registry
        // std::lock_guard is unconditionally holding the mutex once constructed,
        // so the old ACE_Guard::locked() assertion has nothing left to check.
        LOCK_GUARD _guard(m_stmtGuard);
        PreparedStmtRegistry::const_iterator iter = m_stmtRegistry.find(szFmt);
        if (iter == m_stmtRegistry.end())
        {
            nId = ++m_iStmtIndex;
            m_stmtRegistry[szFmt] = nId;
        }
        else
        {
            nId = iter->second;
        }

        // save initialized statement index info
        index.init(nId, nParams);
    }

    return SqlStatement(index, *this);
}

std::string Database::GetStmtString(const int stmtId) const
{
    if (stmtId == -1 || stmtId > m_iStmtIndex)
    {
        return std::string();
    }

    LOCK_GUARD _guard(m_stmtGuard);
    {
        PreparedStmtRegistry::const_iterator iter_last = m_stmtRegistry.end();
        for (PreparedStmtRegistry::const_iterator iter = m_stmtRegistry.begin(); iter != iter_last; ++iter)
        {
            if (iter->second == stmtId)
            {
                return iter->first;
            }
        }
    }
    return std::string();
}

// HELPER CLASSES AND FUNCTIONS
Database::TransHelper::~TransHelper()
{
    reset();
}

SqlTransaction* Database::TransHelper::init()
{
    MANGOS_ASSERT(!m_pTrans);   // if we will get a nested transaction request - we MUST fix code!!!
    m_pTrans = new SqlTransaction;
    return m_pTrans;
}

SqlTransaction* Database::TransHelper::detach()
{
    SqlTransaction* pRes = m_pTrans;
    m_pTrans = NULL;
    return pRes;
}

void Database::TransHelper::reset()
{
    delete m_pTrans;
    m_pTrans = NULL;
}
