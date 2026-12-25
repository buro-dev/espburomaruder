@echo off
cd /d "%~dp0"
echo BURO Marauder S3 Web Flasher baslatiliyor...
echo Tarayicida ac: http://localhost:8000
start "" "http://localhost:8000"
python -m http.server 8000
