/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "AutoUpdater.h"

#include "Config/Config.h"
#include "DatabaseEnv.h"
#include "IO/Filesystem/FileSystem.h"
#include "Log.h"
#include "SqlScript.h"
#include "Util.h"

#include <openssl/sha.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <sys/stat.h>

namespace
{
    uint32 const LOCK_TIMEOUT_SECONDS = 600;
    std::size_t const STATEMENT_EXCERPT_LENGTH = 200;

    typedef MySQLConnection::ScriptRows Rows;

    struct UpdateFile
    {
        std::string name;
        std::string path;
        std::string text;
        std::string sha256;
        std::vector<SqlScriptStatement> statements;     // filled for pending files only
    };

    struct Folder
    {
        AutoUpdater::Target const* target;
        std::map<std::string, UpdateFile> files;        // by id, in the order of application
        std::vector<std::string> pending;
        std::shared_ptr<MySQLConnection> session;       // holds the named lock
    };

    bool Fail(std::string const& message)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Database auto-update failed: %s", message.c_str());
        sLog.Out(LOG_DBERROR, LOG_LVL_MINIMAL, "Database auto-update failed: %s", message.c_str());
        return false;
    }

    bool IsFolder(std::string const& path)
    {
        struct stat info;
        return ::stat(path.c_str(), &info) == 0 && (info.st_mode & S_IFMT) == S_IFDIR;
    }

    std::string Sha256(std::string const& data)
    {
        unsigned char digest[SHA256_DIGEST_LENGTH];
        SHA256(reinterpret_cast<unsigned char const*>(data.data()), data.size(), digest);

        std::string hex;
        for (unsigned char byte : digest)
        {
            hex += "0123456789abcdef"[byte >> 4];
            hex += "0123456789abcdef"[byte & 15];
        }

        return hex;
    }

    // Lists and reads every file of a folder.
    bool ReadFolder(std::string const& path, Folder& folder)
    {
        if (!IsFolder(path))
            return true;

        SqlUpdateFiles names;
        std::string error;
        for (std::string const& name : IO::Filesystem::GetAllFilesInFolder(path, IO::Filesystem::OutputFilePath::JustFileName))
            if (!AddSqlUpdateFile(names, name, error))
                return Fail(path + ": " + error);

        for (auto const& entry : names)
        {
            UpdateFile& file = folder.files[entry.first];
            file.name = entry.second;
            file.path = path + "/" + entry.second;

            std::ifstream stream(file.path, std::ios::binary);
            if (!stream)
                return Fail(file.path + ": cannot open the file");

            file.text.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
            if (stream.bad())
                return Fail(file.path + ": cannot read the file");

            file.sha256 = Sha256(file.text);
        }

        return true;
    }

    // Each call gives a fresh session, so that nothing a file sets (SET, temporary tables) reaches the next one.
    std::unique_ptr<MySQLConnection> Connect(AutoUpdater::Target const& target)
    {
        std::unique_ptr<MySQLConnection> connection(new MySQLConnection(*target.database, true));
        std::string error;
        if (!connection->Initialize(target.connectionInfo) || !connection->ExecuteScriptStatement("SET NAMES utf8mb4", error))
            return nullptr;

        return connection;
    }

    std::string Quote(MySQLConnection& connection, std::string const& value)
    {
        std::string escaped(value.size() * 2 + 1, '\0');
        escaped.resize(connection.escape_string(&escaped[0], value.data(), value.size()));
        return "'" + escaped + "'";
    }

    // Qualified with the database name, so that the statements are unambiguous in messages too.
    std::string Table(MySQLConnection const& connection, char const* table)
    {
        std::string name;
        for (char c : connection.DatabaseName())
        {
            name += c;
            if (c == '`')
                name += c;
        }

        return "`" + name + "`.`" + table + "`";
    }

    bool Lock(Folder& folder)
    {
        std::string const& database = folder.session->DatabaseName();
        std::string const name = "mcm_update:" + database;
        std::string error;
        Rows rows;
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Database auto-update: taking the update lock of database %s (waits up to %u seconds)...",
            database.c_str(), LOCK_TIMEOUT_SECONDS);

        // LEFT(): the server limits lock names to 64 characters.
        if (!folder.session->ExecuteScriptStatement("SELECT GET_LOCK(LEFT(" + Quote(*folder.session, name) + ", 64), " +
                std::to_string(LOCK_TIMEOUT_SECONDS) + ")", error, &rows))
            return Fail(database + ": cannot take the update lock: " + error);

        if (rows.empty() || rows[0][0] != "1")
            return Fail(database + ": another server or setup_databases still holds the update lock \"" + name +
                "\" after " + std::to_string(LOCK_TIMEOUT_SECONDS) + " seconds. Start again when it has finished.");

        return true;
    }

    // What an operator has to do about a file which was started and not finished.
    std::string HowToClear(MySQLConnection const& session, std::string const& id)
    {
        std::string const log = Table(session, "mcm_update_log");
        std::string const migrations = Table(session, "migrations");
        std::string const where = " WHERE `id` = '" + id + "';";

        return " The database may be PARTLY UPDATED (schema changes commit immediately, non-transactional tables cannot be rolled back)"
            " and nothing is retried. Restore the backup or undo what did run, then clear it with: DELETE FROM " + log + where +
            " DELETE FROM " + migrations + where + " (the file is then applied again from its start)."
            " If you completed the file by hand instead: UPDATE " + log + " SET `finished_at` = NOW()" + where +
            " INSERT IGNORE INTO " + migrations + " (`id`) VALUES ('" + id + "');";
    }

    // Reads what the database says about the folder and finds the pending files.
    bool Inspect(Folder& folder)
    {
        MySQLConnection& session = *folder.session;
        std::string const& database = session.DatabaseName();
        std::string const log = Table(session, "mcm_update_log");
        std::string error;

        Rows logged, applied;
        if (!session.ExecuteScriptStatement("CREATE TABLE IF NOT EXISTS " + log + " ("
                "`id` varchar(14) NOT NULL, `file_name` varchar(255) NOT NULL, `sha256` char(64) NOT NULL, "
                "`started_at` datetime NOT NULL, `finished_at` datetime DEFAULT NULL, `error` text, "
                "PRIMARY KEY (`id`)) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4", error) ||
            !session.ExecuteScriptStatement("SELECT `id`, `file_name`, `sha256`, `finished_at`, `error` FROM " + log + " ORDER BY `id`", error, &logged) ||
            !session.ExecuteScriptStatement("SELECT `id` FROM " + Table(session, "migrations"), error, &applied))
            return Fail(database + ": cannot read the applied updates: " + error);

        std::map<std::string, std::string> hashes;
        for (auto const& row : logged)
        {
            if (row[3].empty())
                return Fail("database " + database + ": update file " + row[1] + " was started and not finished. " +
                    (row[4].empty() ? std::string("No error was recorded (the process was stopped while it ran).") : "Error: " + row[4] + ".") +
                    HowToClear(session, row[0]));

            hashes[row[0]] = row[2];
        }

        std::map<std::string, bool> isApplied;
        for (auto const& row : applied)
            isApplied[row[0]] = true;

        for (auto const& entry : folder.files)
        {
            if (!isApplied.count(entry.first))
                folder.pending.push_back(entry.first);
            else if (hashes.count(entry.first) && hashes[entry.first] != entry.second.sha256)
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Database auto-update: WARNING: %s has changed since it was applied to %s; it is not applied again.",
                    entry.second.path.c_str(), database.c_str());
        }

        return true;
    }

    bool Split(Folder& folder)
    {
        for (std::string const& id : folder.pending)
        {
            UpdateFile& file = folder.files[id];
            std::string error;
            if (!SplitSqlScript(file.text, file.statements, error))
                return Fail(file.path + ": " + error);

            for (SqlScriptStatement const& statement : file.statements)
                if (char const* refused = RefusedSqlStatement(statement.sql))
                    return Fail(file.path + ", line " + std::to_string(statement.line) + ": " + refused + " is not allowed in an update file.");
        }

        return true;
    }

    std::string Describe(SqlScriptStatement const& statement, std::string const& error)
    {
        std::string excerpt = statement.sql.substr(0, STATEMENT_EXCERPT_LENGTH);
        std::replace(excerpt.begin(), excerpt.end(), '\n', ' ');
        if (statement.sql.size() > STATEMENT_EXCERPT_LENGTH)
            excerpt += "...";

        return "statement on line " + std::to_string(statement.line) + " (" + excerpt + "): " + error;
    }

    bool ApplyFile(Folder& folder, std::string const& id)
    {
        UpdateFile const& file = folder.files[id];
        MySQLConnection& session = *folder.session;
        std::string const& database = session.DatabaseName();
        std::string const log = Table(session, "mcm_update_log");
        std::string const where = " WHERE `id` = '" + id + "'";

        std::unique_ptr<MySQLConnection> connection = Connect(*folder.target);
        if (!connection)
            return Fail(file.path + ": cannot connect to the database");

        // Committed on its own before the file starts, so that it outlives whatever happens to the file.
        std::string error;
        if (!session.ExecuteScriptStatement("REPLACE INTO " + log + " (`id`, `file_name`, `sha256`, `started_at`) VALUES ('" + id + "', " +
                Quote(session, file.name) + ", '" + file.sha256 + "', NOW())", error))
            return Fail(file.path + ": cannot write " + log + ": " + error);

        std::string failure;
        if (!connection->ExecuteScriptStatement("START TRANSACTION", error))
            failure = error;

        for (SqlScriptStatement const& statement : file.statements)
            if (failure.empty() && !connection->ExecuteScriptStatement(statement.sql, error))
                failure = Describe(statement, error);

        // "UNLOCK TABLES": a file may leave a LOCK TABLES open, which would forbid writing the record.
        if (failure.empty() &&
            (!connection->ExecuteScriptStatement("UNLOCK TABLES", error) ||
             !connection->ExecuteScriptStatement("INSERT IGNORE INTO " + Table(session, "migrations") + " (`id`) VALUES ('" + id + "')", error) ||
             !connection->ExecuteScriptStatement("UPDATE " + log + " SET `finished_at` = NOW()" + where, error) ||
             !connection->ExecuteScriptStatement("COMMIT", error)))
            failure = "cannot record or commit the update: " + error;

        if (failure.empty())
            return true;

        connection->ExecuteScriptStatement("ROLLBACK", error);
        connection.reset();

        session.ExecuteScriptStatement("UPDATE " + log + " SET `finished_at` = NULL, `error` = " + Quote(session, failure) + where, error);
        return Fail("database " + database + ", file " + file.path + ", " + failure + "." + HowToClear(session, id));
    }

    bool Run(std::string const& root, std::vector<AutoUpdater::Target> const& targets)
    {
        // Everything which can be checked is checked before anything is applied: first the files...
        std::vector<Folder> folders(targets.size());
        for (std::size_t i = 0; i < targets.size(); ++i)
        {
            folders[i].target = &targets[i];
            if (!ReadFolder(root + "/" + targets[i].folder, folders[i]))
                return false;
        }

        // ...then, with all locks held (always taken in this order), the state of the databases.
        std::map<std::string, std::shared_ptr<MySQLConnection>> sessions;
        for (Folder& folder : folders)
        {
            // Two folders may share one database; it is locked once.
            Tokens const info = StrSplit(folder.target->connectionInfo, ";");
            std::string const key = info.size() < 5 ? folder.target->connectionInfo : info[0] + ";" + info[1] + ";" + info[4];

            std::shared_ptr<MySQLConnection>& session = sessions[key];
            if (session)
            {
                folder.session = session;
                continue;
            }

            session = Connect(*folder.target);
            if (!session)
                return Fail(std::string(folder.target->folder) + ": cannot connect to the database");

            folder.session = session;

            // The session idles while a long file runs on another one; it must not be dropped.
            std::string error;
            session->ExecuteScriptStatement("SET SESSION wait_timeout = 86400", error);
            if (!Lock(folder))
                return false;
        }

        for (Folder& folder : folders)
            if (!Inspect(folder))
                return false;

        for (Folder& folder : folders)
            if (!Split(folder))
                return false;

        for (Folder& folder : folders)
        {
            for (std::string const& id : folder.pending)
            {
                sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Database auto-update: applying %s to %s",
                    folder.files[id].path.c_str(), folder.session->DatabaseName().c_str());
                if (!ApplyFile(folder, id))
                    return false;
            }

            sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Database auto-update [%s]: %u applied, %u already applied.",
                folder.target->folder, uint32(folder.pending.size()), uint32(folder.files.size() - folder.pending.size()));
        }

        return true;    // the sessions close here, which releases the locks
    }
}

bool AutoUpdater::ApplyPendingUpdates(std::vector<Target> const& targets)
{
    std::string root = sConfig.GetStringDefault("Database.AutoUpdate.Path", "");
    if (!sConfig.GetBoolDefault("Database.AutoUpdate.Enabled", true) || root.empty())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_MINIMAL, "Database auto-update is off (Database.AutoUpdate.Enabled = 0 or no Database.AutoUpdate.Path).");
        return true;
    }

    while (root.size() > 1 && (root.back() == '/' || root.back() == '\\') && root[root.size() - 2] != ':')
        root.pop_back();

    if (!IsFolder(root))
        return Fail("the folder \"" + root + "\" (Database.AutoUpdate.Path) does not exist.");

    return Run(root, targets);
}
