# Build in the background, then open the project unless -NoLaunch is set.
[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ENGINE_ROOT,
    [switch]$CheckOnly,
    [switch]$GenerateProjectFiles,
    [switch]$NoLaunch
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$project = Join-Path $projectRoot 'ExtendEditor.uproject'
$target = 'ExtendEditorEditor'

function Test-UnrealEditorRunning {
    param([string]$Action = 'BUILD')
    $processes = Get-Process
    $editors = $processes | Where-Object {
        $_.ProcessName -match '^(UnrealEditor|UE4Editor)(-|$)'
    }
    if ($editors) {
        Write-Host "${Action} SKIPPED: UE Editor is running (PID $($editors.Id -join ', '))."
        return $true
    }
    # Codex's Windows sandbox can expose only the current process tree.
    # An empty editor search there is not proof that the host editor is closed.
    if ($processes.Id -notcontains 4 -or $env:TMP -like '*#!sandbox.*') {
        throw 'Cannot verify host processes. Run this script in the Windows host shell outside the sandbox.'
    }
    return $false
}

if (Test-UnrealEditorRunning) { exit 0 }

$version = (Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
$candidates = if ($EngineRoot) {
    $EngineRoot
} else {
    # Support installations alongside the project even without Launcher registration.
    Join-Path (Split-Path -Parent $projectRoot) "Engine\UE_$version"
    Get-ItemPropertyValue -LiteralPath "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -Name InstalledDirectory -ErrorAction SilentlyContinue
    Join-Path $env:ProgramFiles "Epic Games\UE_$version"
}
$EngineRoot = $null
foreach ($candidate in $candidates) {
    $versionFile = Join-Path $candidate 'Engine\Build\Build.version'
    if (-not (Test-Path -LiteralPath $versionFile -PathType Leaf)) { continue }
    $info = Get-Content -LiteralPath $versionFile -Raw | ConvertFrom-Json
    if ("$($info.MajorVersion).$($info.MinorVersion)" -ne $version) { continue }
    $build = Join-Path $candidate 'Engine\Build\BatchFiles\Build.bat'
    $editor = Join-Path $candidate 'Engine\Binaries\Win64\UnrealEditor.exe'
    if ((Test-Path -LiteralPath $build -PathType Leaf) -and (Test-Path -LiteralPath $editor -PathType Leaf)) {
        $EngineRoot = $candidate
        break
    }
}
if (-not $EngineRoot) {
    throw "No matching UE $version installation found in $($candidates -join ', '). Set UE_ENGINE_ROOT or pass -EngineRoot."
}
Write-Host "UE $version.$($info.PatchVersion): $EngineRoot"

$buildArgs = @($target, 'Win64', 'Development', "-Project=$project", '-WaitMutex')
if ($CheckOnly) {
    Write-Host "CHECK ONLY: $build $buildArgs"
    exit 0
}

$logDir = Join-Path $projectRoot 'Saved\BuildLogs'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null
$log = Join-Path $logDir "Editor-$(Get-Date -Format 'yyyyMMdd-HHmmss')-$PID.log"
if (Test-UnrealEditorRunning) { exit 0 }
Write-Host "Build log: $log"

# Keep UBT's exit code even when the output is piped to the log.
$PSNativeCommandUseErrorActionPreference = $false
if ($GenerateProjectFiles) {
    & $build -ProjectFiles "-Project=$project" -Game -Engine -Progress 2>&1 | Tee-Object -FilePath $log
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if (Test-UnrealEditorRunning) { exit 0 }
}
& $build @buildArgs 2>&1 | Tee-Object -FilePath $log -Append
$result = $LASTEXITCODE
if ($result -ne 0) {
    Write-Host "FAILED: $target (exit $result). See $log"
    exit $result
}
Write-Host "SUCCEEDED: $target"
if ($NoLaunch -or (Test-UnrealEditorRunning -Action 'LAUNCH')) { exit 0 }

try {
    $process = Start-Process -FilePath $editor -ArgumentList ('"{0}"' -f $project) -WorkingDirectory $projectRoot -PassThru
    Write-Host "LAUNCHED: $project (PID $($process.Id))"
} catch {
    throw "LAUNCH FAILED after successful build: $($_.Exception.Message)"
}
exit 0
