$ErrorActionPreference = "Continue"
$BaseDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Find-Exe($pattern) {
    $f = Get-ChildItem -Path $BaseDir -Filter $pattern -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($f) { return $f.FullName }
    return $null
}

$Services = @(
    @{ Key = "CS";   Name = "ConnectServer"; Pattern = "*ConnectServer*.exe"; Delay = 2; Proc = $null; Restarts = 0; Optional = $false },
    @{ Key = "DS";   Name = "DataServer";    Pattern = "*DataServer*.exe";    Delay = 2; Proc = $null; Restarts = 0; Optional = $false },
    @{ Key = "JS";   Name = "JoinServer";    Pattern = "*JoinServer*.exe";    Delay = 2; Proc = $null; Restarts = 0; Optional = $false },
    @{ Key = "GS";   Name = "GameServer";    Pattern = "*GameServer.exe";     Delay = 2; Proc = $null; Restarts = 0; Optional = $false },
    @{ Key = "GSCS"; Name = "GameServerCS";  Pattern = "*GameServerCS*.exe";  Delay = 1; Proc = $null; Restarts = 0; Optional = $true  }
)

function Start-Svc($svc) {
    $exePath = Find-Exe $svc.Pattern
    if (-not $exePath) {
        if (-not $svc.Optional) {
            Write-Host "[MISSING] $($svc.Name) ($($svc.Pattern)) not found in $BaseDir" -ForegroundColor Red
        }
        return
    }
    try {
        $svc.Proc = Start-Process -FilePath $exePath -WorkingDirectory $BaseDir -WindowStyle Minimized -PassThru
    } catch {
        Write-Host "[ERROR] Failed to start $($svc.Name): $($_.Exception.Message)" -ForegroundColor Red
    }
}

function Stop-All {
    for ($i = $Services.Count - 1; $i -ge 0; $i--) {
        $p = $Services[$i].Proc
        if ($p -and -not $p.HasExited) {
            try { $p.Kill() } catch {}
        }
        $Services[$i].Proc = $null
    }
}

function Start-All {
    foreach ($svc in $Services) {
        if (-not (Find-Exe $svc.Pattern)) { continue }
        if (-not $svc.Proc -or $svc.Proc.HasExited) {
            Start-Svc $svc
            Start-Sleep -Seconds $svc.Delay
        }
    }
}

Write-Host "Starting testmu6 EX603 Server (All-in-One Launcher)..." -ForegroundColor Cyan
Start-All

while ($true) {
    Clear-Host
    Write-Host "=========================================================" -ForegroundColor DarkCyan
    Write-Host "  testmu6 EX603 - All-in-One Server Launcher (Option 2)" -ForegroundColor Yellow
    Write-Host "=========================================================" -ForegroundColor DarkCyan
    $totalRam = 0.0
    foreach ($svc in $Services) {
        $exePath = Find-Exe $svc.Pattern
        if (-not $exePath -and $svc.Optional) { continue }
        $p = $svc.Proc
        $alive = $false
        $ramMb = 0.0
        if ($p) {
            try {
                $p.Refresh()
                if (-not $p.HasExited) {
                    $alive = $true
                    $ramMb = [math]::Round($p.WorkingSet64 / 1MB, 1)
                    $totalRam += $ramMb
                }
            } catch {}
        }
        if (-not $alive) {
            $svc.Restarts++
            Write-Host ("[{0,-4}] {1,-14} OFF  -> Auto-Restarting (#{2})..." -f $svc.Key, $svc.Name, $svc.Restarts) -ForegroundColor Red
            Start-Svc $svc
        } else {
            Write-Host ("[{0,-4}] {1,-14} ON   | RAM: {2,6:N1} MB | Restarts: {3}" -f $svc.Key, $svc.Name, $ramMb, $svc.Restarts) -ForegroundColor Green
        }
    }
    Write-Host "---------------------------------------------------------" -ForegroundColor DarkGray
    Write-Host ("Total RAM: {0:N1} MB   |   [R] Restart All   [Q] Stop All" -f $totalRam) -ForegroundColor White

    if ([Console]::KeyAvailable) {
        $key = [Console]::ReadKey($true).Key
        if ($key -eq "Q") {
            Write-Host "Stopping all services cleanly (GSCS -> GS -> JS -> DS -> CS)..." -ForegroundColor Yellow
            Stop-All
            break
        } elseif ($key -eq "R") {
            Write-Host "Restarting all services..." -ForegroundColor Yellow
            Stop-All
            Start-Sleep -Seconds 2
            Start-All
        }
    }
    Start-Sleep -Seconds 2
}
