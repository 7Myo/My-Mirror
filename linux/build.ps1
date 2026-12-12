$ErrorActionPreference = 'Stop'
# Build against the Linux C++/GTK libraries in WSL, rather than a Python payload.
$root = (& wsl.exe wslpath -a $PSScriptRoot).Trim()
if ($LASTEXITCODE -ne 0) { throw 'WSL et les dépendances C++/GTK Linux sont nécessaires.' }
& wsl.exe cmake -S $root -B "$root/build" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'Échec de la configuration Linux.' }
& wsl.exe cmake --build "$root/build" -j2
if ($LASTEXITCODE -ne 0) { throw 'Échec de la compilation Linux.' }
& wsl.exe ctest --test-dir "$root/build" --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Échec des tests Linux.' }
