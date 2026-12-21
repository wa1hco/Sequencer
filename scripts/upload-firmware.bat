@echo off
cd /d "%~dp0..\software"
pio run -e ATtiny1616_optiboot --target upload
