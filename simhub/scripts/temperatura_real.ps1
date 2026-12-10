# Temperatura exterior real para el DIM Volvo (via SimHub).
# Cada 10 minutos pide la temperatura actual a Open-Meteo (gratis, sin clave) y la guarda en
# C:\SimHubTemp\temperatura.txt. La formula Ncalc.txt la lee con readtextfile() cuando el juego
# no manda temperatura exterior.
# Cambia aqui tu ubicacion (por defecto Salamanca):
$lat = 40.9701
$lon = -5.6635

$carpeta = "C:\SimHubTemp"
$archivo = Join-Path $carpeta "temperatura.txt"
New-Item -ItemType Directory -Force -Path $carpeta | Out-Null

while ($true) {
    try {
        $url = "https://api.open-meteo.com/v1/forecast?latitude=$lat&longitude=$lon&current=temperature_2m"
        $r = Invoke-RestMethod -Uri $url -TimeoutSec 15
        $t = [math]::Round([double]$r.current.temperature_2m)
        Set-Content -Path $archivo -Value $t -NoNewline -Encoding ascii
        Write-Host "$(Get-Date -Format HH:mm) temperatura exterior: $t C"
    } catch {
        Write-Host "$(Get-Date -Format HH:mm) sin conexion, mantengo el ultimo valor"
    }
    Start-Sleep -Seconds 600
}
