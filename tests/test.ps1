$ErrorActionPreference = "Stop"

$exePath = "build\implant.exe"
if (-not (Test-Path $exePath)) {
    throw "Binaire introuvable : $exePath. Lance d'abord .\build.ps1."
}

Write-Host "[*] Vérification de la présence du binaire..."
$item = Get-Item $exePath
Write-Host "[+] Taille : $($item.Length) octets | Dernière modif : $($item.LastWriteTime)"

# Healthcheck 
try {
    [System.Net.ServicePointManager]::ServerCertificateValidationCallback = { $true }
    $resp = Invoke-WebRequest -Uri "https://127.0.0.1:8443/health" -Method GET -TimeoutSec 2
    Write-Host "[+] Serveur de lab joignable (HTTP $($resp.StatusCode)) : $($resp.Content)"
} catch {
    Write-Host "[!] Serveur de lab non démarré sur https://127.0.0.1:8443 (optionnel pour ce test local)."
}
