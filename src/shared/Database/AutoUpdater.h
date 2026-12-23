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

#ifndef MANGOS_AUTOUPDATER_H
#define MANGOS_AUTOUPDATER_H

#include <string>
#include <vector>

class Database;

namespace AutoUpdater
{
    struct Target
    {
        char const* folder;             // sub-folder of Database.AutoUpdate.Path
        Database* database;             // the connected database its files belong to
        std::string connectionInfo;     // "host;port;user;password;database"
    };

    // Applies the SQL files which are not yet recorded in the `migrations` table of their database, holding
    // the named lock "mcm_update:<database>" of each. What is being applied is written to `mcm_update_log`;
    // a file which was started there and not finished stops the server until an operator clears it.
    // sql/setup_databases.* of the database repository follows the same rules.
    // Returns false if the server must not start; the reason has been logged.
    bool ApplyPendingUpdates(std::vector<Target> const& targets);
}

#endif
