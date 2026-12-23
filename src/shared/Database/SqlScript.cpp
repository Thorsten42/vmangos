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

#include "SqlScript.h"

#include <algorithm>
#include <cctype>

namespace
{
    bool IsSpace(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }

    bool IsDelimiterCommand(std::string const& text, std::size_t pos)
    {
        char const* word = "delimiter";
        for (; *word; ++word, ++pos)
            if (pos >= text.size() || std::tolower(static_cast<unsigned char>(text[pos])) != *word)
                return false;

        return pos >= text.size() || IsSpace(text[pos]);
    }

    // The next word in lower case, stepping over the markers of executable comments ("/*!40000", "*/").
    std::string NextWord(std::string const& sql, std::size_t& pos)
    {
        while (pos < sql.size())
        {
            if (IsSpace(sql[pos]))
                ++pos;
            else if (sql.compare(pos, 2, "*/") == 0)
                pos += 2;
            else if (sql.compare(pos, 3, "/*!") == 0 || sql.compare(pos, 4, "/*M!") == 0)
            {
                pos = sql.find('!', pos) + 1;
                while (pos < sql.size() && std::isdigit(static_cast<unsigned char>(sql[pos])))
                    ++pos;
            }
            else
                break;
        }

        std::string word;
        while (pos < sql.size() && std::isalpha(static_cast<unsigned char>(sql[pos])))
            word += static_cast<char>(std::tolower(static_cast<unsigned char>(sql[pos++])));

        return word;
    }
}

char const* RefusedSqlStatement(std::string const& sql)
{
    std::size_t pos = 0;
    std::string word = NextWord(sql, pos);
    if (word == "use")
        return "USE";

    if (word != "create")
        return nullptr;

    do
        word = NextWord(sql, pos);
    while (word == "or" || word == "replace" || word == "if" || word == "not" || word == "exists");

    return word == "database" || word == "schema" ? "CREATE DATABASE" : nullptr;
}

bool AddSqlUpdateFile(SqlUpdateFiles& files, std::string const& name, std::string& error)
{
    std::size_t const idLength = 14;

    std::string extension = name.size() < 4 ? std::string() : name.substr(name.size() - 4);
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (extension != ".sql")
        return true;

    if (name.size() <= idLength || name[idLength] != '_' ||
        !std::all_of(name.begin(), name.begin() + idLength, [](unsigned char c) { return std::isdigit(c) != 0; }))
    {
        error = name + ": the name must be YYYYMMDDHHMMSS_<anything>.sql";
        return false;
    }

    auto const inserted = files.emplace(name.substr(0, idLength), name);
    if (!inserted.second)
    {
        error = "two files have the id " + inserted.first->first + ": " + inserted.first->second + " and " + name;
        return false;
    }

    return true;
}

bool SplitSqlScript(std::string const& input, std::vector<SqlScriptStatement>& statements, std::string& error)
{
    std::string text;
    text.reserve(input.size());
    for (std::size_t i = input.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0; i < input.size(); ++i)
    {
        if (input[i] == '\0')
        {
            error = "the file contains a NUL byte (is it UTF-16 or binary?)";
            return false;
        }

        if (input[i] != '\r' || i + 1 >= input.size() || input[i + 1] != '\n')
            text += input[i];
    }

    std::string delimiter = ";";
    std::string current;                    // statement being collected; empty until its first code character
    std::size_t line = 1;
    std::size_t startLine = 1;
    std::size_t i = 0;

    auto flush = [&]()
    {
        while (!current.empty() && IsSpace(current.back()))
            current.pop_back();

        if (!current.empty())
            statements.push_back({ current, startLine });

        current.clear();
    };

    auto append = [&](std::size_t length)
    {
        if (current.empty())
            startLine = line;

        for (std::size_t end = i + length; i < end; ++i)
        {
            if (text[i] == '\n')
                ++line;
            current += text[i];
        }
    };

    while (i < text.size())
    {
        char const c = text[i];
        char const next = i + 1 < text.size() ? text[i + 1] : '\0';

        if (text.compare(i, delimiter.size(), delimiter) == 0)
        {
            flush();
            i += delimiter.size();
        }
        else if (c == '\'' || c == '"' || c == '`')
        {
            std::size_t end = i + 1;
            while (end < text.size() && text[end] != c)
                end += (text[end] == '\\' && c != '`') ? 2 : 1;

            if (end >= text.size())
            {
                error = "unterminated quote starting on line " + std::to_string(line);
                return false;
            }

            append(end + 1 - i);
        }
        else if (c == '#' || (c == '-' && next == '-' && (i + 2 >= text.size() || IsSpace(text[i + 2]))))
        {
            while (i < text.size() && text[i] != '\n')
                ++i;
        }
        else if (c == '/' && next == '*')
        {
            // "/*!", "/*M!" and "/*+" are read by the server, so they are code, not comments.
            if (text.compare(i + 2, 1, "!") == 0 || text.compare(i + 2, 2, "M!") == 0 || text.compare(i + 2, 1, "+") == 0)
            {
                append(2);
                continue;
            }

            std::size_t const end = text.find("*/", i + 2);
            if (end == std::string::npos)
            {
                error = "unterminated comment starting on line " + std::to_string(line);
                return false;
            }

            for (; i < end + 2; ++i)
                if (text[i] == '\n')
                    ++line;

            if (!current.empty())
                current += ' ';
        }
        else if (current.empty() && IsDelimiterCommand(text, i))
        {
            std::size_t pos = i + 9;
            while (pos < text.size() && text[pos] != '\n' && IsSpace(text[pos]))
                ++pos;

            std::size_t end = pos;
            while (end < text.size() && !IsSpace(text[end]))
                ++end;

            if (end == pos)
            {
                error = "DELIMITER without an argument on line " + std::to_string(line);
                return false;
            }

            delimiter = text.substr(pos, end - pos);

            // the rest of the line is ignored
            i = end;
            while (i < text.size() && text[i] != '\n')
                ++i;
        }
        else if (current.empty() && IsSpace(c))
        {
            if (c == '\n')
                ++line;
            ++i;
        }
        else
            append(1);
    }

    flush();
    return true;
}
