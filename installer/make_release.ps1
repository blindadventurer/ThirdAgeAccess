# Builds the installer release\ThirdAgeAccess-Setup-<Version>.exe and release\ThirdAgeAccess-<Version>.zip.
#   powershell -ExecutionPolicy Bypass -File installer\make_release.ps1 -Version 0.1.0
# The stage folder (release\stage\root) is the install folder as setup.exe lays it out:
#   pcsx2\            the official PCSX2 2.8.2 (downloads\pcsx2-v2.8.2-windows-x64-Qt.7z, GPL-3.0) without its
#                     updater and with only the Russian and English translations, plus portable.txt, our
#                     inis\PCSX2.ini (the player's tested settings without window places and BIOS name),
#                     our xinput1_3.dll (the mod's pad), host\pcsx2_host.exe (starts PCSX2 and runs the mod)
#   pcsx2\access\     access.dll (new build, no dev.on: the dev server stays off), prism.dll, third-party\, maps\
#                     (mod\maps without the player's walked trails)
#   README.txt, LICENSE.txt, licences\
# Never in it: a BIOS (Sony's; setup.exe copies the player's own), a disc image, memory cards, savestates.
param(
    [Parameter(Mandatory = $true)][string]$Version
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$release = "$root\release"
$stage = "$release\stage\root"
$work = "$root\build\setup"
$7z = "$env:ProgramFiles\7-Zip\7z.exe"

# 1. The mod, built fresh (the port kit's g++, as tools\deploy.py does).
& python -I "$root\tools\deploy.py" --build-only
if ($LASTEXITCODE -ne 0) { throw "mod build failed" }

# 2. The stage.
if (Test-Path "$release\stage") { Remove-Item -Recurse -Force "$release\stage" }
New-Item -ItemType Directory -Force $stage | Out-Null
& $7z x -y "-o$stage\pcsx2" "$root\downloads\pcsx2-v2.8.2-windows-x64-Qt.7z" | Out-Null
if ($LASTEXITCODE -ne 0) { throw "PCSX2 unpack failed" }
Remove-Item -Force "$stage\pcsx2\updater.exe"
Get-ChildItem "$stage\pcsx2\translations" -File | Where-Object { $_.Name -notmatch '_(ru|en)' } | Remove-Item -Force
Set-Content -Path "$stage\pcsx2\portable.txt" -Value '' -NoNewline

# PCSX2.ini: the player's tested file (pcsx2\inis) minus what belongs to one computer.
New-Item -ItemType Directory -Force "$stage\pcsx2\inis", "$stage\pcsx2\bios", "$stage\pcsx2\memcards" | Out-Null
$ini = Get-Content -Encoding UTF8 "$root\pcsx2\inis\PCSX2.ini"
$out = foreach ($line in $ini) {
    if ($line -match '^(MainWindowGeometry|MainWindowState|HeaderState) =') { continue }
    if ($line -cmatch '^BIOS = ') { 'BIOS = '; continue }  # [Filenames]; [Folders] has "Bios = bios"
    if ($line -match '= Keyboard/Insert$') { continue }  # Insert is NVDA's key
    $line
}
[IO.File]::WriteAllLines("$stage\pcsx2\inis\PCSX2.ini", $out, (New-Object Text.UTF8Encoding $false))
foreach ($l in $out) { if ($l -match '[A-Za-z]:\\' -or $l -match 'Users') { throw "personal path left in PCSX2.ini: $l" } }

Copy-Item "$root\tools\pcsx2_host\xinput1_3.dll" "$stage\pcsx2\xinput1_3.dll"
New-Item -ItemType Directory -Force "$stage\pcsx2\host", "$stage\pcsx2\access\maps", "$stage\pcsx2\access\third-party\prism" | Out-Null
Copy-Item "$root\tools\pcsx2_host\pcsx2_host.exe" "$stage\pcsx2\host\pcsx2_host.exe"
Copy-Item "$root\mod\build\access.dll" "$stage\pcsx2\access\access.dll"
Copy-Item "$root\pcsx2\access\prism.dll" "$stage\pcsx2\access\prism.dll"
Copy-Item "$root\pcsx2\access\third-party\prism\*" "$stage\pcsx2\access\third-party\prism\"
Get-ChildItem "$root\mod\maps" -File | Where-Object { $_.Name -notmatch 'walked|before' } |
    Copy-Item -Destination "$stage\pcsx2\access\maps\"

Copy-Item "$PSScriptRoot\README.txt" "$stage\README.txt"
Copy-Item "$root\LICENSE" "$stage\LICENSE.txt"
New-Item -ItemType Directory -Force "$stage\licences" | Out-Null
Copy-Item "$stage\pcsx2\docs\GPL.html" "$stage\licences\PCSX2-GPL-3.0.html"
Copy-Item "$stage\pcsx2\docs\ThirdPartyLicenses.html" "$stage\licences\PCSX2-third-party.html"
Copy-Item "$root\pcsx2\access\third-party\prism\mpl-2.0.txt" "$stage\licences\Prism-MPL-2.0.txt"

# 3. The installer: every stage file as a resource, the manifest "<id>\t<relative path>".
New-Item -ItemType Directory -Force $work | Out-Null
$lines = @()
$rc = @('#include <winver.h>', '')
$id = 101
foreach ($f in Get-ChildItem $stage -Recurse -File) {
    $rel = $f.FullName.Substring($stage.Length + 1)
    if ($f.Length -eq 0) { $lines += "0`t$rel"; continue }  # rc leaves out empty resources: id 0 = an empty file
    $lines += "$id`t$rel"
    $rc += "$id RCDATA `"$($f.FullName.Replace('\', '/'))`""
    $id++
}
[IO.File]::WriteAllText("$work\files.txt", ($lines -join "`n"), (New-Object Text.UTF8Encoding $false))
$rc += "FILES RCDATA `"$($work.Replace('\', '/'))/files.txt`""
$nums = ($Version -split '[^0-9]+' | Where-Object { $_ -ne '' } | Select-Object -First 3)
while ($nums.Count -lt 3) { $nums += '0' }
$v = ($nums -join ',') + ',0'
$rc += @(
    '', "VS_VERSION_INFO VERSIONINFO FILEVERSION $v PRODUCTVERSION $v",
    'BEGIN', ' BLOCK "StringFileInfo"', ' BEGIN', '  BLOCK "040904B0"', '  BEGIN',
    '   VALUE "FileDescription", "Third Age Access setup"',
    '   VALUE "ProductName", "Third Age Access"',
    "   VALUE `"FileVersion`", `"$Version`"",
    "   VALUE `"ProductVersion`", `"$Version`"",
    '   VALUE "LegalCopyright", "MIT licence, Third Age Access contributors; PCSX2 GPL-3.0"',
    "   VALUE `"OriginalFilename`", `"ThirdAgeAccess-Setup-$Version.exe`"",
    '  END', ' END', ' BLOCK "VarFileInfo"', ' BEGIN', '  VALUE "Translation", 0x409, 1200', ' END', 'END')
[IO.File]::WriteAllText("$work\setup.rc", ($rc -join "`r`n"), (New-Object Text.ASCIIEncoding))
foreach ($l in $lines) { if ($l -match '[^\x20-\x7e\t]') { throw "non-ASCII path in the stage: $l" } }

$setVersion = (Get-Content -Raw "$PSScriptRoot\setup.cpp") -match "#define MOD_VERSION L`"$([regex]::Escape($Version))`""
if (-not $setVersion) { throw "MOD_VERSION in setup.cpp is not $Version" }

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio C++ build tools not found' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars32.bat'
$env:PATH = "$(Split-Path $vswhere);$env:PATH"  # vcvars32.bat looks for vswhere.exe itself
$level = 'asInvoker'  # no administrator needed: HKCU and a user folder
$setup = "$release\ThirdAgeAccess-Setup-$Version.exe"
$cmd = "`"$vcvars`" >nul && rc /nologo /fo `"$work\setup.res`" `"$work\setup.rc`" && " +
       "cl /nologo /std:c++17 /O2 /MT /EHsc /utf-8 /W3 `"$PSScriptRoot\setup.cpp`" `"$work\setup.res`" " +
       "/Fo`"$work\\`" /Fe`"$setup`" /link /SUBSYSTEM:WINDOWS /LARGEADDRESSAWARE " +
       "user32.lib shell32.lib ole32.lib advapi32.lib " +
       "/MANIFEST:EMBED /MANIFESTUAC:`"level='$level' uiAccess='false'`""
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "setup build failed ($LASTEXITCODE)" }
Write-Host "Built $setup ($($id - 101) files inside)"

# 4. The zip for sharing: the installer and the README.
$zip = "$release\ThirdAgeAccess-$Version.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Copy-Item "$PSScriptRoot\README.txt" "$release\README.txt"
& "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $release "ThirdAgeAccess-Setup-$Version.exe" README.txt
if ($LASTEXITCODE -ne 0) { throw "packing failed ($LASTEXITCODE)" }
Write-Host "Release $zip"
Write-Host "SHA-256 $((Get-FileHash $zip -Algorithm SHA256).Hash)"
