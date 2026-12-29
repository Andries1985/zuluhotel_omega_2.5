# Patch 1.1.7: gets a server folder ready for the new POL core (100.3).
#
# Run it once per server, after the pull and with the server shut down:
#   powershell -ExecutionPolicy Bypass -File batchFiles\UpgradeCore-1.1.7.ps1
#
# 1. moves the old maps to before-core-1.1.7\realm (kept for going back)
# 2. builds the five maps again from this server's own mul folder
# 3. deletes the old compiled scripts and compiles everything (ecompile.log)
#
# It never touches data, log, mul or config. It stops at the first error; running it again is safe.

$ErrorActionPreference = 'Stop'
$root   = Split-Path -Parent $PSScriptRoot
$backup = Join-Path $root 'before-core-1.1.7'
Set-Location -LiteralPath $root

function Stop-Upgrade($text) { Write-Host ''; Write-Host "STOPPED: $text" -ForegroundColor Red; exit 1 }

Write-Host "Server folder: $root"

# ---- checks, before anything is changed
foreach ($f in 'pol.exe', 'uoconvert.exe', 'uoconvert.cfg', 'pol.cfg', 'scripts\ecompile.exe', 'scripts\ecompile.cfg') {
	if (-not (Test-Path -LiteralPath (Join-Path $root $f))) { Stop-Upgrade "$f is missing." }
}
$running = Get-Process -Name pol -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -eq (Join-Path $root 'pol.exe') }
if ($running) { Stop-Upgrade 'the server is still running. Shut it down first.' }

$core = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $root 'pol.exe')))
if (-not $core.Contains('100.3.0')) { Stop-Upgrade 'pol.exe is not the new core. Was the pull complete?' }

$mul = 'mul/'
foreach ($line in Get-Content -LiteralPath 'pol.cfg') { if ($line -match '^\s*UoDataFileRoot\s*=\s*(.+?)\s*$') { $mul = $Matches[1] } }
if (-not (Test-Path -LiteralPath $mul)) { Stop-Upgrade "the map files folder '$mul' (UoDataFileRoot in pol.cfg) is missing." }

# ecompile.cfg is not in git and holds full paths: they have to point at this folder
foreach ($line in Get-Content -LiteralPath 'scripts\ecompile.cfg') {
	if ($line -match '^\s*(ModuleDirectory|IncludeDirectory|PolScriptRoot|PackageRoot)\s*=\s*(.+?)\s*$') {
		$name = $Matches[1]
		$path = [IO.Path]::GetFullPath([IO.Path]::Combine($root, $Matches[2]))
		if (-not ($path + '\').StartsWith($root + '\', [StringComparison]::OrdinalIgnoreCase)) { Stop-Upgrade "scripts\ecompile.cfg: $name is '$path', not in this server folder." }
	}
}

# ---- maps
$realms = @(
	@('britannia',     0, 7168, 4096),
	@('britannia_alt', 1, 7168, 4096),
	@('ilshenar',      2, 2304, 1600),
	@('malas',         3, 2560, 2048),
	@('tokuno',        4, 1448, 1448)
)
if (-not (Test-Path -LiteralPath $backup)) { New-Item -ItemType Directory -Path $backup | Out-Null }
if (Test-Path -LiteralPath 'realm') {
	# a second run keeps the first copy: that is the old core's
	if (Test-Path -LiteralPath (Join-Path $backup 'realm')) { Remove-Item -LiteralPath 'realm' -Recurse -Force }
	else { Move-Item -LiteralPath 'realm' -Destination (Join-Path $backup 'realm') }
}
New-Item -ItemType Directory -Path 'realm' | Out-Null

$log = Join-Path $backup 'uoconvert.log'
Set-Content -LiteralPath $log -Value (Get-Date)
foreach ($r in $realms) {
	Write-Host ("Map {0} ..." -f $r[0])
	$steps = @(
		@('map', "realm=$($r[0])", "mapid=$($r[1])", 'usedif=1', "width=$($r[2])", "height=$($r[3])"),
		@('statics', "realm=$($r[0])"),
		@('maptile', "realm=$($r[0])")
	)
	foreach ($step in $steps) {
		& .\uoconvert.exe @step | Add-Content -LiteralPath $log
		if ($LASTEXITCODE -ne 0) { Stop-Upgrade "uoconvert $($step -join ' ') failed. See $log" }
	}
	foreach ($f in 'base.dat', 'maptile.dat', 'realm.cfg', 'solids.dat', 'statics.dat') {
		if (-not (Test-Path -LiteralPath "realm\$($r[0])\$f")) { Stop-Upgrade "realm\$($r[0])\$f was not made. See $log" }
	}
	# settings that were changed by hand in the old realm.cfg
	$old = Join-Path $backup "realm\$($r[0])\realm.cfg"
	if (Test-Path -LiteralPath $old) {
		$new  = Get-Content -LiteralPath "realm\$($r[0])\realm.cfg" | ForEach-Object { $_.Trim() }
		$lost = Get-Content -LiteralPath $old | ForEach-Object { $_.Trim() } | Where-Object { $_ -and $_ -notmatch '^version\b' -and $new -notcontains $_ }
		foreach ($l in $lost) { Write-Host "  CHECK: the old realm.cfg had '$l'" -ForegroundColor Yellow }
	}
}

# ---- scripts
Write-Host 'Deleting old compiled scripts ...'
$count = 0
foreach ($dir in 'scripts', 'pkg', 'devpkg') {
	if (Test-Path -LiteralPath $dir) {
		Get-ChildItem -LiteralPath $dir -Recurse -File |
			Where-Object { $_.Name -match '\.(ecl|lst|dep|dbg|dbg\.txt)$' } |
			ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force; $count++ }
	}
}
Write-Host "  $count files deleted"

Write-Host 'Compiling all scripts ...'
& .\scripts\ecompile.exe -A -b -f | Set-Content -LiteralPath 'ecompile.log'
$code = $LASTEXITCODE
Get-Content -LiteralPath 'ecompile.log' -Tail 8 | ForEach-Object { Write-Host "  $_" }
if ($code -ne 0) { Stop-Upgrade 'some scripts did not compile. See ecompile.log. Do not start the server.' }

$made = @(Get-ChildItem -LiteralPath 'scripts', 'pkg' -Recurse -File -Filter '*.ecl').Count
Write-Host ''
Write-Host "DONE: 5 maps and $made scripts are ready. The server can be started." -ForegroundColor Green
