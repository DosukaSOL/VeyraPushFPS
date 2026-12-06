<#
  Uploads the VeyraPushFPS depot to Steam with Valve's steamcmd (used by .github/workflows/build-windows.yml).

  Needs, as repository secrets and variables (docs/STEAM.md says how to make them):
    STEAM_USERNAME     the Steamworks build account (a separate account with only build rights is best)
    STEAM_CONFIG_VDF   base64 of steamcmd's config\config.vdf after one login with Steam Guard on that account
    STEAM_APP_ID       variable: the app's id in Steamworks
    STEAM_DEPOT_ID     variable: the Windows depot's id
    STEAM_BRANCH       the branch to set live (never "default": a build goes live there in Steamworks itself)

  Nothing secret is written to the log; the config file is deleted when the upload ends.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Depot,
    [Parameter(Mandatory)][string]$Version
)
$ErrorActionPreference = 'Stop'

foreach ($name in 'STEAM_USERNAME', 'STEAM_CONFIG_VDF', 'STEAM_APP_ID', 'STEAM_DEPOT_ID', 'STEAM_BRANCH') {
    if (-not [Environment]::GetEnvironmentVariable($name)) { throw "$name is not set: see docs/STEAM.md" }
}
if ($env:STEAM_BRANCH -match '^(?i)default$' -or $env:STEAM_BRANCH -notmatch '^[A-Za-z0-9_-]{1,32}$') {
    throw 'steam_branch must be a named branch such as beta (never default)'
}
if ($env:STEAM_APP_ID -notmatch '^\d+$' -or $env:STEAM_DEPOT_ID -notmatch '^\d+$') { throw 'STEAM_APP_ID and STEAM_DEPOT_ID must be numbers' }
if (-not (Test-Path (Join-Path $Depot 'VeyraPushFPS.exe'))) { throw "No VeyraPushFPS.exe in $Depot" }

$work = Join-Path $env:RUNNER_TEMP 'steamcmd'
New-Item -ItemType Directory -Force $work | Out-Null
$zip = Join-Path $work 'steamcmd.zip'
Invoke-WebRequest -Uri 'https://steamcdn-a.akamaihd.net/client/installer/steamcmd.zip' -OutFile $zip -UseBasicParsing
Expand-Archive $zip -DestinationPath $work -Force
$steamcmd = Join-Path $work 'steamcmd.exe'

# The saved login (made once by hand with Steam Guard), so CI never needs a password or a code.
$config = Join-Path $work 'config'
New-Item -ItemType Directory -Force $config | Out-Null
$vdf = Join-Path $config 'config.vdf'
[IO.File]::WriteAllBytes($vdf, [Convert]::FromBase64String($env:STEAM_CONFIG_VDF))

$scripts = Join-Path $work 'scripts'
New-Item -ItemType Directory -Force $scripts | Out-Null
$content = (Resolve-Path $Depot).Path
$depotVdf = Join-Path $scripts "depot_$($env:STEAM_DEPOT_ID).vdf"
@"
"DepotBuildConfig"
{
    "DepotID" "$($env:STEAM_DEPOT_ID)"
    "ContentRoot" "$content"
    "FileMapping"
    {
        "LocalPath" "*"
        "DepotPath" "."
        "recursive" "1"
    }
    "FileExclusion" "*.pdb"
}
"@ | Set-Content $depotVdf -Encoding ascii
$appVdf = Join-Path $scripts 'app_build.vdf'
$desc = "VeyraPushFPS $Version ($($env:GITHUB_SHA))"
@"
"AppBuild"
{
    "AppID" "$($env:STEAM_APP_ID)"
    "Desc" "$desc"
    "SetLive" "$($env:STEAM_BRANCH)"
    "ContentRoot" "$content"
    "BuildOutput" "$(Join-Path $work 'output')"
    "Depots"
    {
        "$($env:STEAM_DEPOT_ID)" "$depotVdf"
    }
}
"@ | Set-Content $appVdf -Encoding ascii

try {
    & $steamcmd +login $env:STEAM_USERNAME +run_app_build $appVdf +quit
    if ($LASTEXITCODE -ne 0) { throw "steamcmd failed (exit $LASTEXITCODE)" }
    "Uploaded $desc to Steam branch $($env:STEAM_BRANCH)." | Tee-Object -Append $env:GITHUB_STEP_SUMMARY
} finally {
    Remove-Item $vdf -Force -ErrorAction SilentlyContinue
    Remove-Item (Join-Path $work 'config') -Recurse -Force -ErrorAction SilentlyContinue
}
