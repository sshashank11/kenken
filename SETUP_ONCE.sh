#!/usr/bin/env bash
# Linux course environment. Keep third-party code out of the project sources.
set -euo pipefail
cd "$(dirname "$0")"
if [[ $(uname -s) == Darwin ]]; then
    brew install raylib sqlite
    exit 0
fi
if [[ $(uname -sm) != "Linux x86_64" ]]; then
    echo "Install raylib 5.5 and SQLite development files and use make exe RAYLIB_PREFIX=/path/to/raylib" >&2
    exit 1
fi

deps=.deps/linux
mkdir -p "$deps/lib" "$deps/include"
fetch() {
    local file=$1 url=$2 digest=$3
    if ! echo "$digest  $file" | sha256sum -c --status 2>/dev/null; then
        if command -v curl >/dev/null; then
            curl --fail --location --silent --show-error --retry 3 "$url" -o "$file"
        else
            wget -q "$url" -O "$file"
        fi
        echo "$digest  $file" | sha256sum -c -
    fi
}

fetch "$deps/ray.tar.gz" \
    https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_linux_amd64.tar.gz \
    3d95ef03d5b38dfa55c0a16ca122d382134b078f0e5b270b52fe7eae0549c000
tar -xzf "$deps/ray.tar.gz" -C "$deps" --strip-components=1 \
    raylib-5.5_linux_amd64/{include/raylib.h,lib/libraylib.a,LICENSE}

# Build a local SQLite when the system has only its runtime library.
if [[ ! -f /usr/include/sqlite3.h && ! -f "$deps/lib/libsqlite3.a" ]]; then
    fetch "$deps/sqlite.zip" https://www.sqlite.org/2025/sqlite-amalgamation-3500400.zip \
        1d3049dd0f830a025a53105fc79fd2ab9431aea99e137809d064d8ee8356b032
    python3 -m zipfile -e "$deps/sqlite.zip" "$deps"
    sqlite="$deps/sqlite-amalgamation-3500400"
    cp "$sqlite/sqlite3.h" "$deps/include/"
    cc -O1 -c "$sqlite/sqlite3.c" -o "$deps/sqlite3.o"
    ar rcs "$deps/lib/libsqlite3.a" "$deps/sqlite3.o"
fi

if [[ ! -f "${CXXTEST_ROOT:-tests/.build/cxxtest}/bin/cxxtestgen" ]]; then
    fetch "$deps/tests.tar.gz" \
        https://codeload.github.com/CxxTest/cxxtest/tar.gz/a19f85fdf90f97e16d6e3e7e3d2d68c31cd89e3c \
        e40f8459120bb9fb31db68eb5ccd15fdf6b8e3a1fa3f450e9faf221aafd3f2d5
    mkdir -p tests/.build/cxxtest
    tar -xzf "$deps/tests.tar.gz" -C tests/.build/cxxtest --strip-components=1
fi
echo "Dependencies ready. Run make exe."
