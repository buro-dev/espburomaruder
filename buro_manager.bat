@echo off
title BURO Marauder - Python Build ^& Flash Manager
cd /d "%~dp0"
python tools\buro_manager.py
if errorlevel 1 pause
