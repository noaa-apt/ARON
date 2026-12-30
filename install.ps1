param([switch]$Remove)
$ErrorActionPreference = 'Stop'
$dir = $env:ARONDIR.TrimEnd('\')
$key = Get-Item 'HKCU:\Environment'
$old = $key.GetValue('Path', '', 'DoNotExpandEnvironmentNames')
$parts = @($old -split ';' | Where-Object { $_ -and $_ -ne $dir -and -not (Test-Path (Join-Path ([Environment]::ExpandEnvironmentVariables($_)) 'aronc.exe')) })
if (-not $Remove) { $parts += $dir }
Set-ItemProperty 'HKCU:\Environment' -Name Path -Value ($parts -join ';') -Type ExpandString
[Environment]::SetEnvironmentVariable('ARON_REFRESH', '1', 'User')
[Environment]::SetEnvironmentVariable('ARON_REFRESH', $null, 'User')

$ext  = 'HKCU:\Software\Classes\.aron'
$type = 'HKCU:\Software\Classes\ARON.Script'
if ($Remove) {
    Remove-Item $ext, $type -Recurse -Force -ErrorAction SilentlyContinue
    Write-Host 'ARON removed.'
} else {
    New-Item $ext -Force | Out-Null
    Set-Item $ext 'ARON.Script'
    New-Item "$type\shell\open\command" -Force | Out-Null
    Set-Item "$type\shell\open\command" "cmd.exe /c `"`"$dir\aron-open.bat`" `"%1`" %*`""
    Write-Host 'ARON installed. Open a NEW Command Prompt to use it.'
}
