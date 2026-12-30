# fucks up other arons to prevent weird shit from happening when i update aron
param([string[]]$Roots, [string]$Backup, [switch]$Yes)
$ErrorActionPreference = 'Stop'
$me = (Resolve-Path $PSScriptRoot).Path.TrimEnd('\','/')
if (-not $Backup) { $Backup = Join-Path $env:LOCALAPPDATA 'ARON-old-versions' }
if (-not $Roots) {
    $Roots = @([Environment]::GetFolderPath('Desktop'), [Environment]::GetFolderPath('MyDocuments'),
               (Join-Path $env:USERPROFILE 'Downloads'))
    $Roots += @([Environment]::GetEnvironmentVariable('Path','User') -split ';')
}
$sep = [IO.Path]::DirectorySeparatorChar
$old = @($Roots | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | ForEach-Object {
    Get-ChildItem -LiteralPath $_ -Recurse -Depth 4 -File -Filter 'aron.h' -ErrorAction SilentlyContinue
} | ForEach-Object { $_.DirectoryName } | Sort-Object -Unique | Where-Object {
    $d = $_
    ((Test-Path -LiteralPath (Join-Path $d 'aronc.exe')) -or (Test-Path -LiteralPath (Join-Path $d 'aronc.c'))) -and
    $d -ne $me -and
    -not $me.StartsWith("$d$sep", [StringComparison]::OrdinalIgnoreCase) -and
    -not $d.StartsWith("$me$sep", [StringComparison]::OrdinalIgnoreCase) -and
    -not $d.StartsWith($Backup, [StringComparison]::OrdinalIgnoreCase) -and
    -not (Test-Path -LiteralPath (Join-Path $d '.git'))
})
if (-not $old) { return }
Write-Host 'Other ARON versions found:'
$old | ForEach-Object { Write-Host "  $_" }
if (-not $Yes) {
    $a = Read-Host "Move their program files to $Backup ? Your own scripts stay. (y/n)"
    if ($a -ne 'y') { return }
}
Get-Process aronc -ErrorAction SilentlyContinue | Where-Object { $_.Path -and ($old -contains (Split-Path $_.Path)) } | Stop-Process -Force
$names = 'aronc.exe','aronc.c','aron.h','aron.bat','aron-open.bat','RUN.bat','INSTALL.bat','UNINSTALL.bat',
         'install.ps1','cleanup.ps1','docs.htm','COMPILER-LICENSE.txt','COPYING.MinGW-w64-runtime.txt','w64devkit'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$i = 0
foreach ($d in $old) {
    $i++
    $dest = Join-Path $Backup "$stamp-$i"
    New-Item -ItemType Directory -Force $dest | Out-Null
    Set-Content (Join-Path $dest 'came-from.txt') $d
    foreach ($n in $names) {
        $p = Join-Path $d $n
        if (Test-Path -LiteralPath $p) {
            try { Move-Item -LiteralPath $p -Destination $dest } catch { Write-Warning "could not move $p : $_" }
        }
    }
}
Write-Host 'Old versions moved.'
