@echo off
title testmu6 EX603 - Winlator All-in-One Starter
cd /d "%~dp0"

echo =====================================================
echo   testmu6 EX603 - Pure CMD Starter (Winlator / Wine)
echo =====================================================

for %%F in (*ConnectServer*.exe) do (
  echo [1/5] Starting %%F ...
  start "ConnectServer" /min "%%F"
  ping -n 3 127.0.0.1 >nul
)
for %%F in (*DataServer*.exe) do (
  echo [2/5] Starting %%F ...
  start "DataServer" /min "%%F"
  ping -n 3 127.0.0.1 >nul
)
for %%F in (*JoinServer*.exe) do (
  echo [3/5] Starting %%F ...
  start "JoinServer" /min "%%F"
  ping -n 3 127.0.0.1 >nul
)
for %%F in (*GameServer.exe) do (
  echo [4/5] Starting %%F ...
  start "GameServer" /min "%%F"
  ping -n 3 127.0.0.1 >nul
)
for %%F in (*GameServerCS*.exe) do (
  echo [5/5] Starting %%F ...
  start "GameServerCS" /min "%%F"
)

echo.
echo All available server modules launched!
echo Press any key to close all server processes...
pause >nul

taskkill /f /im *GameServerCS*.exe >nul 2>&1
taskkill /f /im *GameServer.exe >nul 2>&1
taskkill /f /im *JoinServer*.exe >nul 2>&1
taskkill /f /im *DataServer*.exe >nul 2>&1
taskkill /f /im *ConnectServer*.exe >nul 2>&1
echo Done.
