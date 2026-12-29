# Optional independent Clang compile check using Espressif's headers on Windows.
param([string]$zig='zig',[string]$data="$HOME\AppData\Local\Arduino15",
      [string]$NimBLE="$PSScriptRoot\..\build\deps\NimBLE_Arduino-2.5.1")
$core="$data\packages\esp32\hardware\esp32\3.3.11"
$sdk="$data\packages\esp32\tools\esp32c6-libs\3.3.11"
if(!$env:ZIG_LIB_DIR){ throw 'Set ZIG_LIB_DIR to the Zig lib directory' }
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot\.."
$rv="$data\packages\esp32\tools\esp-rv32\2601\riscv32-esp-elf\include"
$inc=@("$rv\c++\14.2.0","$rv\c++\14.2.0\riscv32-esp-elf","$sdk\qio_qspi\include","$core\cores\esp32","$core\variants\dfrobot_firebeetle2_esp32c6")
$inc+=(Get-Content "$sdk\flags\includes" -Raw).Trim().Split(' ')|Where-Object {$_ -and $_ -ne '-iwithprefixbefore'}|ForEach-Object {"$sdk\include\$_"}
$inc+=$rv
$inc+='WiFi','Network','WebServer','FS','Preferences','Update','Hash','NetworkClientSecure','ESP32','SPI','Wire'|ForEach-Object {"$core\libraries\$_\src"}
$inc+=@("$NimBLE\src","C:\Arduino\libraries\ESP32-BLE-Gamepad")
$flags=(Get-Content "$sdk\flags\defines" -Raw).Trim().Replace('\"','"').Split(' ')
$flags+=$inc|ForEach-Object {"-I$_"}
$flags.Replace('\','/').Replace('"','\"') | Set-Content "$env:TEMP\tdj.rsp"
& $zig clang -cc1 -x c++ -triple riscv32-unknown-elf -target-feature +m -target-feature +a -target-feature +c -isystem "$env:ZIG_LIB_DIR\include" -fexceptions -fcxx-exceptions '-fgnuc-version=4.2.1' -std=gnu++20 -DARDUINO=10819 -DARDUINO_ARCH_ESP32 -DESP32 -DARDUINO_USB_CDC_ON_BOOT=1 -DARDUINO_USB_MODE=1 -Wno-everything "@$env:TEMP\tdj.rsp" -emit-obj Deluxe/Deluxe.ino -o "$PSScriptRoot\..\tdj-check.o"
exit $LASTEXITCODE
