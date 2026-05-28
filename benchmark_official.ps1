param(
    [string]$Compiler = "g++",
    [int]$TimeoutSeconds = 30
)

$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$TestDir = Join-Path $Root "testni_primeri"
$ResultFile = Join-Path $Root "benchmark_official_results.csv"
$BruteExe = Join-Path $Root "bruteforce.exe"
$SolutionExe = Join-Path $Root "mikroorganizmi_solution.exe"

function Add-CompilerToPath {
    $compilerPath = (Get-Command $Compiler).Source
    $compilerDir = Split-Path -Parent $compilerPath
    if ($env:PATH -notlike "*$compilerDir*") {
        $env:PATH = "$compilerDir;$env:PATH"
    }
}

function Compile-Programs {
    Add-CompilerToPath
    Write-Host "Compiling with $Compiler ..."
    & $Compiler -O2 -std=c++17 -o $BruteExe (Join-Path $Root "bruteforce.cpp")
    if ($LASTEXITCODE -ne 0) {
        throw "bruteforce.cpp compilation failed"
    }

    & $Compiler -O2 -std=c++17 -o $SolutionExe (Join-Path $Root "mikroorganizmi_solution.cpp")
    if ($LASTEXITCODE -ne 0) {
        throw "mikroorganizmi_solution.cpp compilation failed"
    }
}

function Read-CaseSize {
    param([string]$InputFile)

    $firstLine = Get-Content -Path $InputFile -TotalCount 1
    $parts = $firstLine.Split(" ", [System.StringSplitOptions]::RemoveEmptyEntries)

    [pscustomobject]@{
        height = [int]$parts[0]
        width = [int]$parts[1]
        cells = [int]$parts[0] * [int]$parts[1]
    }
}

function Invoke-MeasuredProgram {
    param(
        [string]$Exe,
        [string]$InputFile,
        [string]$OutputFile,
        [int]$TimeoutSeconds
    )

    if (Test-Path $OutputFile) {
        Remove-Item -LiteralPath $OutputFile
    }

    $process = Start-Process `
        -FilePath $Exe `
        -RedirectStandardInput $InputFile `
        -RedirectStandardOutput $OutputFile `
        -NoNewWindow `
        -PassThru

    $watch = [System.Diagnostics.Stopwatch]::StartNew()
    $peakWorkingSet = 0L
    $timedOut = $false

    while (-not $process.HasExited) {
        try {
            $process.Refresh()
            if ($process.WorkingSet64 -gt $peakWorkingSet) {
                $peakWorkingSet = $process.WorkingSet64
            }
        } catch {
        }

        if ($watch.Elapsed.TotalSeconds -gt $TimeoutSeconds) {
            $timedOut = $true
            try {
                $process.Kill()
                $process.WaitForExit()
            } catch {
            }
            break
        }

        Start-Sleep -Milliseconds 20
    }

    $watch.Stop()
    try {
        $process.Refresh()
        if ($process.WorkingSet64 -gt $peakWorkingSet) {
            $peakWorkingSet = $process.WorkingSet64
        }
    } catch {
    }

    $rawOutput = if (Test-Path $OutputFile) { Get-Content -Raw $OutputFile } else { "" }
    $output = if ($null -eq $rawOutput) { "" } else { $rawOutput.Trim() }
    $exitCode = if ($timedOut) { $null } else { $process.ExitCode }

    [pscustomobject]@{
        TimeMs = [Math]::Round($watch.Elapsed.TotalMilliseconds, 3)
        PeakMemoryMb = [Math]::Round($peakWorkingSet / 1MB, 3)
        TimedOut = $timedOut
        ExitCode = $exitCode
        Output = $output
    }
}

Compile-Programs

$rows = New-Object System.Collections.Generic.List[object]
$inputs = Get-ChildItem -Path $TestDir -Filter "*.in" | Sort-Object Name

foreach ($input in $inputs) {
    $expectedFile = [System.IO.Path]::ChangeExtension($input.FullName, ".out")
    $expected = if (Test-Path $expectedFile) { (Get-Content -Raw $expectedFile).Trim() } else { "" }
    $caseSize = Read-CaseSize $input.FullName

    foreach ($program in @(
        @{ Name = "bruteforce"; Exe = $BruteExe },
        @{ Name = "solution"; Exe = $SolutionExe }
    )) {
        $outFile = Join-Path $env:TEMP "$($program.Name)_$($input.BaseName).out"
        $result = Invoke-MeasuredProgram $program.Exe $input.FullName $outFile $TimeoutSeconds
        $correct = (-not $result.TimedOut) -and ($result.Output -eq $expected)

        $rows.Add([pscustomobject]@{
            test = $input.Name
            program = $program.Name
            height = $caseSize.height
            width = $caseSize.width
            cells = $caseSize.cells
            input_bytes = $input.Length
            expected = $expected
            answer = $result.Output
            correct = $correct
            time_ms = $result.TimeMs
            peak_memory_mb = $result.PeakMemoryMb
            timed_out = $result.TimedOut
            exit_code = $result.ExitCode
        })

        Write-Host ("{0,-10} {1,-10} {2,5}x{3,-5} {4,9} ms {5,7} MB timeout={6} correct={7}" -f `
            $program.Name, $input.Name, $caseSize.height, $caseSize.width, $result.TimeMs, $result.PeakMemoryMb, $result.TimedOut, $correct)
    }
}

$rows | Export-Csv -NoTypeInformation -Encoding UTF8 -Path $ResultFile
Write-Host "Results written to $ResultFile"
