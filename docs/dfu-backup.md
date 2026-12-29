# DFU backup and bench preparation (Windows)

This is a read-only procedure, not authorization to install the prototype.
Physically disconnect motor power and VFD mains. Use the existing STM32 ROM DFU mode.
Install STM32CubeProgrammer from ST and verify the actual USB port and MCU identity before reading. Do not change option bytes, readout protection or erase the chip.

PowerShell:
```powershell
$cli = "C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
& $cli -l usb
# Substitute the actual port. Use a fresh directory.
& $cli -c port=USB1 --upload 0x08000000 1048576 STM32-Full-Backup.bin
if ($LASTEXITCODE -ne 0) { throw "Read failed" }
if ((Get-Item STM32-Full-Backup.bin).Length -ne 1048576) { throw "Wrong backup length" }
Get-FileHash STM32-Full-Backup.bin -Algorithm SHA256
```
Repeat the read into a different filename and compare SHA256 hashes. Retain the backup privately. A full internal flash read does not include option bytes, external NVS or ESP flash. If protection blocks reads, stop. Do not unlock or mass erase.
The default CI bench build is inert and not suitable for installation. The active bench target requires verified USB electrical configuration, authorized VID/PID and physical isolation. Do not install any CI-NOT-FOR-FLASH or integration artifact.
Reference: ST UM2237, https://www.st.com/resource/en/user_manual/dm00403500-stm32cubeprogrammer-software-description-stmicroelectronics.pdf
