$ErrorActionPreference = "Stop"

$outDir = "build"
if (-not (Test-Path $outDir)) {
    New-Item -ItemType Directory -Path $outDir | Out-Null
}

$sources = @(
    "src/main.c",
    "src/transport.c",
    "src/service.c",
    "src/dispatcher.c",
    "src/modules_stub.c"
)

if (Get-Command cl.exe -ErrorAction SilentlyContinue) {
    cl.exe /nologo /W4 /Iinclude @sources /link /OUT:"$outDir\implant.exe" winhttp.lib bcrypt.lib advapi32.lib
} elseif (Get-Command gcc.exe -ErrorAction SilentlyContinue) {
    gcc.exe -Wall -Wextra -Iinclude @sources -o "$outDir\implant.exe" -lwinhttp -lbcrypt -ladvapi32
} else {
    throw "Aucun compilateur C (cl.exe ou gcc.exe) trouvé dans le PATH."
}

Write-Host "[+] Compilation réussie : $outDir\implant.exe"
