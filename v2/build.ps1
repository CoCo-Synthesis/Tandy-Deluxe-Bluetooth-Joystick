param([string]$ArduinoCli="C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe",
      [string]$Libraries="C:\Arduino\libraries",
      [string]$NimBLE="")
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
if(!(Test-Path $ArduinoCli)){$ArduinoCli=(Get-Command arduino-cli).Source}
$board='esp32:esp32:dfrobot_firebeetle2_esp32c6:PartitionScheme=min_spiffs,CDCOnBoot=cdc'
if(!$NimBLE){
  $NimBLE="$Libraries\NimBLE-Arduino"
  if(!(Test-Path "$NimBLE\library.properties") -or
     !(Select-String -Quiet -Path "$NimBLE\library.properties" -Pattern '^version=2\.5\.1$')){
    $NimBLE="$PSScriptRoot\build\deps\NimBLE_Arduino-2.5.1"
    $zip="$HOME\AppData\Local\Arduino15\staging\libraries\NimBLE_Arduino-2.5.1.zip"
    if(!(Test-Path $NimBLE) -and (Test-Path $zip)){
      if((Get-FileHash $zip).Hash -ne '8FB09B1CDE59F4CA5E6172D620C379968DB959A883209289A9315B03EEC27FE2'){throw 'Unexpected NimBLE archive'}
      Expand-Archive -LiteralPath $zip -DestinationPath "$PSScriptRoot\build\deps"
    }
  }
}
$gamepad="$Libraries\ESP32-BLE-Gamepad"
if(!(Test-Path "$NimBLE\library.properties") -or
   !(Select-String -Quiet -Path "$NimBLE\library.properties" -Pattern '^version=2\.5\.1$')){
  throw 'Install NimBLE-Arduino 2.5.1 and pass its folder with -NimBLE'
}
& $ArduinoCli compile --fqbn $board --library $gamepad --library $NimBLE --build-path "$PSScriptRoot\build\work" --output-dir "$PSScriptRoot\build" .\Deluxe
if($LASTEXITCODE){throw "Arduino build failed ($LASTEXITCODE)"}
$image=Get-Item .\build\Deluxe.ino.bin
if($image.Length -gt 1966080){throw "Application exceeds OTA slot"}
$app=[IO.File]::ReadAllBytes($image.FullName)
if(![Text.Encoding]::ASCII.GetString($app).Contains('CoCoSynthesis-TDJ-C6-OTA-v2')){throw 'Missing firmware family marker'}
$merged=[IO.File]::ReadAllBytes("$PSScriptRoot\build\Deluxe.ino.merged.bin")
if($merged.Length -ne 4MB){throw 'Expected 4 MB installation image'}
foreach($offset in 0,0x10000){
  if($merged[$offset] -ne 0xe9 -or [BitConverter]::ToUInt16($merged,($offset+12)) -ne 13){
    throw "Expected ESP32-C6 image at offset $offset"
  }
}
$sha=[Security.Cryptography.SHA256]::Create()
try {
  $installed=[BitConverter]::ToString($sha.ComputeHash($merged,0x10000,$app.Length))
  if($installed -ne [BitConverter]::ToString($sha.ComputeHash($app))){throw 'Installed and OTA applications differ'}
} finally { $sha.Dispose() }
# Check the actual partition entries in the merged image, including OTA subtypes.
foreach($slot in 0,1){
  $entry=0x8000+32*(2+$slot)
  if([BitConverter]::ToUInt16($merged,$entry) -ne 0x50aa -or $merged[$entry+2] -ne 0 -or
     $merged[$entry+3] -ne (16+$slot) -or
     [BitConverter]::ToUInt32($merged,($entry+4)) -ne (0x10000+$slot*1966080) -or
     [BitConverter]::ToUInt32($merged,($entry+8)) -ne 1966080){throw "Unexpected OTA slot $slot"}
}
Write-Host "Verified 4 MB C6 image and both OTA slots. $($app.Length) app bytes, $(1966080-$app.Length) free per slot."
Get-FileHash $image.FullName -Algorithm SHA256
