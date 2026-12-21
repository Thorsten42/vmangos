#!/usr/bin/env bash

# Copyright (C) 2026-present  VMaNGOS  https://github.com/vmangos
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; if not, write to the Free Software
# Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: WINDOWS_RUNTIME_DLL_DIR=<vcpkg>/installed/x64-windows/bin $0 <archive-filename>" >&2
  exit 1
fi

archive_filename="$1"
release_dir="$PWD/bin/Release"
dep_dir="${WINDOWS_RUNTIME_DLL_DIR:?set WINDOWS_RUNTIME_DLL_DIR to the bin folder of the installed dependencies}"
archive_path="$PWD/bin/$archive_filename"

if [ ! -d "$release_dir" ]; then
  echo "Could not find release directory at $release_dir." >&2
  exit 1
fi

if [ ! -d "$dep_dir" ]; then
  echo "Could not find dependency directory at $dep_dir." >&2
  exit 1
fi

for pattern in 'libmariadb*.dll' 'libcrypto*.dll' 'libssl*.dll' 'zlib*.dll'; do
  cp -f "$dep_dir"/$pattern "$release_dir/"
done

rm -f "$archive_path"

(
  cd "$PWD/bin"
  7z a -tzip "$archive_filename" Release >/dev/null
)
