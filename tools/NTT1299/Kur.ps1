param([switch]$Undo)
$ErrorActionPreference='Stop'
$desktop=[Environment]::GetFolderPath('DesktopDirectory')
$root=Join-Path $desktop 'KO1299'
$game=Join-Path $root 'Oyun'
$server=Join-Path $root 'Sunucu'
$editor=Join-Path $root 'KOEditor'
$settings=Join-Path $env:APPDATA 'KOEditor'
$payload=Join-Path $PSScriptRoot 'Guncelleme'
$backup=Join-Path $root 'OncekiAyarlar'
$oldgame=Join-Path $desktop 'KO1299-Test'
$serverSetting=Join-Path $settings 'sunucu_klasoru.txt'
function Check-Closed {
 $apps=Get-Process -Name KnightOnLine,KOEditor,Ebenezer,Aujard,VersionManager,AIServer,ItemManager -ErrorAction SilentlyContinue
 if($apps){throw ('Once kapatin: '+(($apps | Select-Object -ExpandProperty ProcessName) -join ', '))}
}
function Copy-Folder($from,$to) {
 & robocopy.exe $from $to /E /XJ /R:1 /W:1 /NFL /NDL /NP
 if($LASTEXITCODE -ge 8){throw "Kopyalanamadi: $from"}
}
function Find-Directory($dir,$file) {
 if(!$dir -or !(Test-Path -LiteralPath (Join-Path $dir $file) -PathType Leaf)){
  $dir=(Read-Host "$file bulunan klasorun yolunu yapistirip Enter'a basin").Trim().Trim('"')
 }
 $dir=(Resolve-Path -LiteralPath $dir).Path.TrimEnd('\')
 if(!(Test-Path -LiteralPath (Join-Path $dir $file) -PathType Leaf)){throw "Bulunamadi: $file"}
 if(($root+'\').StartsWith($dir+'\',[StringComparison]::OrdinalIgnoreCase)){throw 'Kaynak, hedefi iceriyor.'}
 return $dir
}
function Run-Database($file) {
 Push-Location $payload
 try {
  & sqlcmd.exe -S '.\SQLEXPRESS' -E -d KN_online -b -x -f 65001 -i $file
  if($LASTEXITCODE){throw 'SQL islemi basarisiz. Yukaridaki hatayi kontrol edin.'}
 } finally { Pop-Location }
}
Check-Closed
Get-Command sqlcmd.exe | Out-Null
if($Undo) {
 if(!(Test-Path -LiteralPath $backup)){throw 'Onceki ayarlar yok.'}
 Write-Host 'Once yeni seviyeleri oyuncu cantalarindan ve depolardan cikarin.'
 if((Read-Host 'V3 SQL kayitlarini kaldirmak icin GERI yazin') -ne 'GERI'){exit 1}
 Run-Database 'Revert.sql'
 foreach($name in 'ayarlar.txt','sunucu_klasoru.txt'){
  $f=Join-Path $backup $name
  if(Test-Path -LiteralPath $f){Copy-Item -LiteralPath $f -Destination $settings -Force}
  elseif(Test-Path -LiteralPath (Join-Path $settings $name)){Remove-Item -LiteralPath (Join-Path $settings $name)}
 }
 Write-Host 'Eski oyun, sunucu ve editor klasorlerinizi kullanin.'
 exit 0
}
if(Test-Path -LiteralPath $root){throw "Hedef zaten var: $root. Eski test kopyasini yeniden adlandirin."}
$oldgame=Find-Directory $oldgame 'Data\NTT\Item_Org_us.tbl'
$oldserver=''
if(Test-Path -LiteralPath $serverSetting){$oldserver=[IO.File]::ReadAllText($serverSetting).Trim()}
$oldserver=Find-Directory $oldserver 'Ebenezer.exe'
foreach($file in 'baslat.cmd','AIServer.exe','Aujard.exe','VersionManager.exe','ItemManager.exe'){
 if(!(Test-Path -LiteralPath (Join-Path $oldserver $file))){throw "Sunucu klasoru eksik: $file"}
}
foreach($file in 'KnightOnLine.exe','KOEditor.exe','Ebenezer.exe','Anvil_us.tbl','Upgrade.sql','Plan.sql','Revert.sql'){
 if(!(Test-Path -LiteralPath (Join-Path $payload $file))){throw "Paket eksik: $file"}
}
Write-Host "Oyun: $oldgame"
Write-Host "Sunucu: $oldserver"
Write-Host "Hedef: $root"
Write-Host 'SQL: .\SQLEXPRESS / KN_online. Veritabani yedeklenip guncellenecek.'
if((Read-Host 'Devam etmek icin E yazip Enter tusuna basin') -ne 'E'){exit 1}
New-Item -Type Directory -Path $game,$server,$editor,$backup -Force | Out-Null
Copy-Folder $oldgame $game
Copy-Folder $oldserver $server
Copy-Item -LiteralPath (Join-Path $payload 'KnightOnLine.exe') -Destination $game -Force
Copy-Item -LiteralPath (Join-Path $payload 'Anvil_us.tbl') -Destination (Join-Path $game 'Data\NTT') -Force
Copy-Item -LiteralPath (Join-Path $payload 'Ebenezer.exe') -Destination $server -Force
Copy-Item -LiteralPath (Join-Path $payload 'KOEditor.exe') -Destination $editor -Force
New-Item -Type Directory -Path $settings -Force | Out-Null
foreach($name in 'ayarlar.txt','sunucu_klasoru.txt'){
 $f=Join-Path $settings $name
 if(Test-Path -LiteralPath $f){Copy-Item -LiteralPath $f -Destination $backup}
}
$cfg=Join-Path $settings 'ayarlar.txt'
$auth='sqllogin=0'
if((Test-Path -LiteralPath $cfg) -and ((Get-Content -LiteralPath $cfg) -contains 'sqllogin=1')){$auth='sqllogin=1'}
foreach($entry in @{'1_Sunucu'='Sunucu\baslat.cmd';'2_Oyun'='Oyun\KnightOnLine.exe';'3_KOEditor'='KOEditor\KOEditor.exe'}.GetEnumerator()){
 $target=Join-Path $root $entry.Value
 $lnk=(New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $root ($entry.Key+'.lnk')))
 $lnk.TargetPath=$target
 $lnk.WorkingDirectory=Split-Path $target
 $lnk.Save()
}
Check-Closed
Run-Database 'Upgrade.sql'
[IO.File]::WriteAllLines($cfg,[string[]]@('server=.\SQLEXPRESS',"client=$game",$auth))
[IO.File]::WriteAllText($serverSetting,$server)
& sqlcmd.exe -S '.\SQLEXPRESS' -E -d KN_online -b -s ';' -W -Q "SET NOCOUNT ON; SELECT a.Num,i.strName,a.Grade,a.NextNum,CONCAT('+item ',a.Num,' 1') AS GM FROM dbo.MYKO_NTT_ANVIL a JOIN dbo.ITEM i ON i.Num=a.Num ORDER BY a.Num" -o (Join-Path $root 'Esyalar.csv')
if($LASTEXITCODE){Write-Warning 'SQL tamamlandi, CSV olusturulamadi.'}
Write-Host "KURULUM TAMAM: $root"
Start-Process explorer.exe -ArgumentList ('"'+$root+'"')
