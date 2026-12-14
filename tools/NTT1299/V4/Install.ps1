param([switch]$Undo)
$ErrorActionPreference = 'Stop'
$root = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'KO1299'
if (!(Test-Path -LiteralPath (Join-Path $root 'Oyun\Data\NTT\Anvil_us.tbl'))) {
    $root = (Read-Host 'KO1299 klasorunun tam yolunu girin').Trim().Trim('"')
}
$root = (Resolve-Path -LiteralPath $root).Path
$files = @('Oyun\KnightOnLine.exe','Sunucu\Ebenezer.exe','Oyun\Data\NTT\Anvil_us.tbl')
$update = Join-Path $PSScriptRoot 'Update'
$backup = Join-Path $root 'OncekiAyarlar\BeforeV4'
$running = Get-Process -Name KnightOnLine,KOEditor,Ebenezer,Aujard,VersionManager,AIServer,ItemManager -ErrorAction SilentlyContinue
if ($running) { throw ('Kapatin: ' + (($running | Select-Object -ExpandProperty ProcessName) -join ', ')) }
Get-Command sqlcmd.exe | Out-Null
$source = $update
$sql = 'Apply.sql'
if ($Undo) { $source=$backup; $sql='Undo.sql' }
foreach ($rel in $files) {
    $file = Split-Path $rel -Leaf
    if (!(Test-Path -LiteralPath (Join-Path $root $rel)) -or !(Test-Path -LiteralPath (Join-Path $source $file))) {
        throw "Dosya bulunamadi: $rel"
    }
}
if (!$Undo -and (Test-Path -LiteralPath $backup)) { throw 'V4 yedegi var. Yeniden kurmadan once mevcut kurulumu kontrol edin.' }
Write-Host "Hedef: $root / .\SQLEXPRESS / KN_online"
if ((Read-Host 'Devam etmek icin E yazin') -ne 'E') { exit 1 }
$stage = Join-Path $root ('V4_' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage | Out-Null
foreach ($rel in $files) { Copy-Item -LiteralPath (Join-Path $root $rel) -Destination $stage }
if (!$Undo) {
    New-Item -ItemType Directory -Path $backup -Force | Out-Null
    foreach ($rel in $files) { Copy-Item -LiteralPath (Join-Path $root $rel) -Destination $backup }
}
try {
    foreach ($rel in $files) {
        $file = Split-Path $rel -Leaf
        $dest = Join-Path $root $rel
        $src = Join-Path $source $file
        Copy-Item -LiteralPath $src -Destination $dest -Force
        if ((Get-FileHash -LiteralPath $src).Hash -ne (Get-FileHash -LiteralPath $dest).Hash) { throw "Kopya hatasi: $file" }
    }
    Push-Location -LiteralPath $update
    & sqlcmd.exe -S '.\SQLEXPRESS' -E -d KN_online -b -x -f 65001 -i (Join-Path $update $sql)
    $code=$LASTEXITCODE
    Pop-Location
    if ($code -ne 0) { throw 'SQL islemi tamamlanamadi.' }
} catch {
    foreach ($rel in $files) {
        Copy-Item -LiteralPath (Join-Path $stage (Split-Path $rel -Leaf)) -Destination (Join-Path $root $rel) -Force
    }
    if (!$Undo) { Move-Item -LiteralPath $backup -Destination (Join-Path $stage 'Backup') }
    throw
}
if ($Undo) { Move-Item -LiteralPath $backup -Destination (Join-Path $stage 'BeforeV4') }
else { Remove-Item -LiteralPath $stage -Recurse -Force }
Write-Host 'TAMAMLANDI. KO1299 klasorunden sunucuyu ve oyunu acabilirsiniz.'
