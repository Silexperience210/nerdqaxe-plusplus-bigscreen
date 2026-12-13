# Flashe le firmware Big Screen sur un NerdQAxe++ (ESP32-S3, ecran 480x320) depuis Windows.
#
# La zone nvs (0x9000) n'est volontairement pas ecrite : le wifi, la pool et l'adresse de
# paiement sont conserves, il n'y a rien a reconfigurer apres le flash.

$ErrorActionPreference = "Stop"

$Ici = Split-Path -Parent $MyInvocation.MyCommand.Path
$Firmware = Join-Path (Split-Path -Parent $Ici) "firmware"

$fichiers = @(
    @{ Off = "0x0";       Fic = "depart-0x0-bootloader.bin" },
    @{ Off = "0x8000";    Fic = "depart-0x8000-partitions.bin" },
    @{ Off = "0x10000";   Fic = "depart-0x10000-application.bin" },
    @{ Off = "0x610000";  Fic = "depart-0x610000-interface-web.bin" },
    @{ Off = "0x1510000"; Fic = "depart-0x1510000-ota.bin" }
)

foreach ($f in $fichiers) {
    $chemin = Join-Path $Firmware $f.Fic
    if (-not (Test-Path $chemin)) { Write-Host "fichier manquant : $chemin" -ForegroundColor Red; exit 1 }
}

# --- esptool
$esptool = $null
foreach ($nom in @("esptool.py", "esptool")) {
    $cmd = Get-Command $nom -ErrorAction SilentlyContinue
    if ($cmd) { $esptool = $cmd.Source; break }
}
if (-not $esptool) {
    Write-Host "esptool introuvable. Installez-le avec :  pip install esptool" -ForegroundColor Red
    exit 1
}

# --- ports serie
$ports = [System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object
if (-not $ports) {
    Write-Host "Aucun port serie trouve." -ForegroundColor Yellow
    Write-Host "  - Branchez le NerdQAxe++ en USB-C."
    Write-Host "  - Si rien n'apparait : maintenez le bouton BOOT au moment de brancher."
    Write-Host "  - Le pilote CP210x / CH34x doit etre installe."
    exit 1
}

$port = $env:PORT
if (-not $port) {
    if ($ports.Count -eq 1) {
        $port = $ports[0]
    } else {
        Write-Host "Plusieurs ports presents :"
        for ($i = 0; $i -lt $ports.Count; $i++) { Write-Host "  $($i+1). $($ports[$i])" }
        $choix = Read-Host "Numero du port du NerdQAxe++"
        $port = $ports[[int]$choix - 1]
    }
}

Write-Host "Port : $port"
Write-Host ""
Write-Host "--- identification de la puce ---"
$ident = & $esptool --chip esp32s3 --port $port chip-id 2>&1 | Out-String
Write-Host $ident

if ($ident -notmatch "esp32-s3") {
    Write-Host ""
    Write-Host "ATTENTION : ce port ne semble pas etre un ESP32-S3." -ForegroundColor Yellow
    Write-Host "Le NerdQAxe++ en utilise un ; une autre carte peut occuper ce port."
    $reponse = Read-Host "Continuer quand meme ? [o/N]"
    if ($reponse -notmatch "^[oOyY]") { Write-Host "annule"; exit 1 }
}

Write-Host ""
Write-Host "--- ecriture ---"
Write-Host "La configuration (wifi, pool, adresse) est preservee : la zone nvs n'est pas touchee."
Write-Host ""

$arguments = @("--chip", "esp32s3", "--baud", "460800", "--port", $port, "write-flash")
foreach ($f in $fichiers) {
    $arguments += $f.Off
    $arguments += (Join-Path $Firmware $f.Fic)
}

& $esptool @arguments

Write-Host ""
Write-Host "Flash termine. Le mineur redemarre : l'ecran doit afficher le logo des Chauffagistes" -ForegroundColor Green
Write-Host "avec le ventilateur qui tourne."
