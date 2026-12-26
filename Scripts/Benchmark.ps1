param([Parameter(Mandatory)][string]$EngineDir, [int[]]$Counts = @(10,50,100), [int]$Repeats = 1)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
$editor = "$EngineDir/Binaries/Win64/UnrealEditor-Cmd.exe"
foreach ($count in $Counts) {
    for ($run = 1; $run -le $Repeats; ++$run) {
        $modes = if ($run % 2) { 'Fast','Scheduled' } else { 'Scheduled','Fast' }
        foreach ($mode in $modes) {
            $name = "$root/Saved/Bench-$count-$mode-$run"
            $options = @('-game','-nullrhi','-nosound','-unattended','-nopause','-NoSplash','-NoLiveCoding',
                '-NoAutoRecompile','-benchmark','-fps=60','-seconds=26','-ArenaShapes','-ArenaProfile',
                "-ArenaBots=$count","-abslog=$name.log",'-trace=cpu,frame,bookmark',"-tracefile=$name.utrace")
            if ($mode -eq 'Fast') { $options += '-ArenaFastAI' }
            & $editor "$root/AetherCombat.uproject" @options | Out-Null
            if ($LASTEXITCODE) { throw "UE failed. See $name.log" }
            $sample = Select-String -LiteralPath "$name.log" -Pattern "WorldTick samples=1200 alive=$count "
            if (!$sample) { throw "Incomplete sample. See $name.log" }
            Write-Output "$count $mode $run $($sample.Line)"
        }
    }
}
