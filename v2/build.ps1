param([string]$ArduinoCli="C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe",
      [string]$Libraries="C:\Arduino\libraries")
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
if(!(Test-Path $ArduinoCli)){$ArduinoCli=(Get-Command arduino-cli).Source}
$board='esp32:esp32:dfrobot_firebeetle2_esp32c6:PartitionScheme=min_spiffs,CDCOnBoot=cdc'
$extra=@()
if(Test-Path $Libraries){$extra=@('--libraries',$Libraries)}
& $ArduinoCli compile --fqbn $board @extra --output-dir "$PSScriptRoot\build" .\Deluxe
if($LASTEXITCODE){throw "Arduino build failed ($LASTEXITCODE)"}
$image=Get-Item .\build\Deluxe.ino.bin
if($image.Length -gt 1966080){throw "Application exceeds OTA slot"}
if(![Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($image.FullName)).Contains('CoCoSynthesis-TDJ-C6-OTA-v2')){throw 'Missing firmware family marker'}
Get-FileHash $image.FullName -Algorithm SHA256
