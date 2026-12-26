# Sets up Windows' own WinUSB driver for original Xbox controllers, so that
# programs like NetCart Desktop can read their button pressure.
# Start it with install-xbox-driver.bat; README.md explains it.
#
# It fetches wdi-simple.exe (part of libwdi, LGPL-3.0) from one fixed version of
# the Xb2XInput project, checks it, and runs it for the controllers that are
# plugged in. Nothing else on the PC is changed.
#
# SPDX-License-Identifier: MIT
$ErrorActionPreference = 'Stop'

$Url  = 'https://raw.githubusercontent.com/emoose/Xb2XInput/8f4187a23ecd834961151fb68b7a17334820986b/dist/x64/Drivers/wdi-simple.exe'
$Hash = '2BAF73145C8800A3A60A3DD50AC589337F18AC7C31FDC8C70D525CA0FF41CE81'

# Original Xbox controllers all have USB class 0x58, subclass 0x42, whoever made them.
$pads = @(Get-PnpDevice -PresentOnly | Where-Object {
    $_.InstanceId -match '^USB\\VID_[0-9A-F]{4}&PID_[0-9A-F]{4}\\' -and
    @($_.CompatibleID) -match '^USB\\Class_58&SubClass_42' })
if (-not $pads) {
    Write-Host 'No original Xbox controller found. Plug it in with its USB adapter and start this again.'
    exit 1
}

$tool = Join-Path ([IO.Path]::GetTempPath()) ('opx-' + [Guid]::NewGuid())
New-Item -ItemType Directory $tool | Out-Null
$failed = 0
try {
    $exe = Join-Path $tool 'wdi-simple.exe'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest $Url -OutFile $exe -UseBasicParsing
    if ((Get-FileHash $exe -Algorithm SHA256).Hash -ne $Hash) { throw 'The downloaded wdi-simple.exe is not the expected file. Nothing was installed.' }

    $done = @{}
    foreach ($pad in $pads) {
        $null = $pad.InstanceId -match 'VID_([0-9A-F]{4})&PID_([0-9A-F]{4})'
        $vendor = $Matches[1]; $product = $Matches[2]
        if ($done["$vendor $product"]) { continue }
        $done["$vendor $product"] = $true
        Write-Host "Installing WinUSB for the controller $vendor $product. This can take a minute or two."
        & $exe --vid "0x$vendor" --pid "0x$product" --type 0 --name "Xbox Controller ($vendor $product)" --dest (Join-Path $tool 'driver') | Out-Host
        if ($LASTEXITCODE -ne 0) { Write-Host "That did not work (error $LASTEXITCODE)."; $failed++ }
    }
} finally {
    Remove-Item -Recurse -Force $tool -ErrorAction SilentlyContinue
}
if ($failed) { exit 1 }
Write-Host 'Done. Restart the PC, then open "Test controller" in NetCart Desktop.'
