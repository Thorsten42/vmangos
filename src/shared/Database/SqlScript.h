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

#ifndef MANGOS_SQLSCRIPT_H
#define MANGOS_SQLSCRIPT_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

struct SqlScriptStatement
{
    std::string sql;        // without the delimiter and without ordinary comments
    std::size_t line;       // line of the file on which the statement starts
};

// Splits the text of a SQL file into statements the way the mysql command line client does for a script:
// quotes, comments, DELIMITER lines, a leading UTF-8 BOM, and CRLF read as LF (inside strings too).
// Returns false with a message in 'error' if the text cannot be split.
bool SplitSqlScript(std::string const& text, std::vector<SqlScriptStatement>& statements, std::string& error);

// "USE" or "CREATE DATABASE" if the statement is one an update file must not contain (it would leave the
// database the file is meant for), otherwise nullptr.
char const* RefusedSqlStatement(std::string const& sql);

// Update id -> file name, iterated in the order of application.
typedef std::map<std::string, std::string> SqlUpdateFiles;

// Adds a file of an update folder. Files which are not "*.sql" are ignored. Returns false with a message
// in 'error' for a name other than YYYYMMDDHHMMSS_<anything>.sql and for an id which is already taken.
bool AddSqlUpdateFile(SqlUpdateFiles& files, std::string const& name, std::string& error);

#endif
