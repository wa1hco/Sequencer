@echo off
cd /d "%~dp0..\software"
pio run --target upload
