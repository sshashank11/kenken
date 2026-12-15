# Native Windows build with the MSYS2 UCRT64 GCC toolchain on PATH.
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $deps = '.deps/windows'
    New-Item -ItemType Directory -Force -Path $deps, 'bin' | Out-Null

    function Expand-KenKenDependency($Name, $Url, $Digest) {
        $file = "$deps/$Name.zip"
        if (!(Test-Path -LiteralPath $file) -or (Get-FileHash $file).Hash -ne $Digest) {
            Invoke-WebRequest -UseBasicParsing -Uri $Url -OutFile $file
        }
        if ((Get-FileHash $file).Hash -ne $Digest) { throw "Invalid checksum for $Name" }
        tar.exe -xf $file -C $deps --strip-components 1
        if ($LASTEXITCODE -ne 0) { throw "Could not extract $Name" }
    }

    Expand-KenKenDependency ray `
        'https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_win64_mingw-w64.zip' `
        'fe8feda1b92fc02826e2d19c631d648fd0563b93b144893fe18140e9fe4fb6fd'
    Expand-KenKenDependency sqlite `
        'https://www.sqlite.org/2025/sqlite-amalgamation-3500400.zip' `
        '1d3049dd0f830a025a53105fc79fd2ab9431aea99e137809d064d8ee8356b032'

    gcc -O1 -c "$deps/sqlite3.c" -o "$deps/sqlite3.o"
    if ($LASTEXITCODE -ne 0) { throw 'SQLite compilation failed' }
    g++ -std=c++20 -pthread -O1 -Wall -Wextra -Wpedantic "-I$deps/include" "-I$deps" `
        main.cpp play/BoardNavigation.cpp play/Terminal.cpp "$deps/sqlite3.o" `
        "$deps/lib/libraylib.a" -static -mwindows -lopengl32 -lgdi32 -lwinmm -o bin/KenKen.exe
    if ($LASTEXITCODE -ne 0) { throw 'Game compilation failed' }
    Write-Output 'Ready to play. Open bin\KenKen.exe.'
} finally {
    Pop-Location
}
