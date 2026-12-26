param([Parameter(Mandatory)][string]$EngineDir, [int]$Port = 17872, [int]$LagMs = 0)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
$editor = "$EngineDir/Binaries/Win64/UnrealEditor-Cmd.exe"
$logs = "$root/Saved/Loopback-$PID"
New-Item -ItemType Directory -Path $logs | Out-Null
$processes = [Collections.Generic.List[System.Diagnostics.Process]]::new()
function Start-ArenaPeer([string]$Name, [string]$Options) {
    $common = '-nullrhi -nosound -unattended -NoSplash -NoLiveCoding -NoAutoRecompile -NoSteam -ArenaShapes -LogCmds="LogAetherCombat Verbose"'
    $argsLine = "`"$root/AetherCombat.uproject`" $Options $common -abslog=`"$logs/$Name.log`""
    $processes.Add((Start-Process -FilePath $editor -ArgumentList $argsLine -WindowStyle Hidden -PassThru))
}
function Wait-ArenaEvent([string]$Name, [string]$Pattern) {
    for ($i=0; $i -lt 80; $i++) {
        if ($processes.HasExited -contains $true) { throw "A peer exited. Inspect $logs" }
        if (Select-String -LiteralPath "$logs/$Name.log" -Pattern $Pattern -Quiet -ErrorAction SilentlyContinue) {return}
        Start-Sleep -Seconds 1
    }
    throw "Missing $Pattern in $logs/$Name.log"
}
try {
    Start-ArenaPeer Server "/Engine/Maps/Entry -server -port=$Port -multihome=127.0.0.1"
    Wait-ArenaEvent Server 'Wave 1 requested'
    foreach ($client in 'Alpha','Bravo') {
        $scenario = if ($client -eq 'Alpha') { '-ArenaExercise' } else { '-ArenaSmoke' }
        Start-ArenaPeer $client "127.0.0.1:$Port -game -ExecCmds=`"t.MaxFPS 60`" -PktLag=$LagMs $scenario"
    }
    foreach ($client in 'Alpha','Bravo') {
        Wait-ArenaEvent $client 'Welcomed by server'
        Wait-ArenaEvent $client 'Health EnemyCharacter_.* = 0$'
    }
    Wait-ArenaEvent Server 'ArenaPlayer_.* hit EnemyCharacter_'
    foreach ($event in 'Server sprint input=1','Server sprint input=0','Skill 3 accepted','Skill 2 accepted','Skill 1 accepted') {
        Wait-ArenaEvent Server $event
    }
    if ((Select-String -Path "$logs/Server.log" -Pattern 'Join succeeded').Count -lt 2) { throw 'Missing second login' }
    Write-Output "PASS. Two clients observed enemy death. Logs in $logs"
} finally {
    foreach ($peer in $processes) {
        if (!$peer.HasExited) { $peer.Kill(); $peer.WaitForExit() }
        $peer.Dispose()
    }
}
