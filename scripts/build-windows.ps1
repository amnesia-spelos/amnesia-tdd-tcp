[CmdletBinding()]
param(
    # Rebuilds every object file. Use it after changing a class's data members in a header, because
    # an incremental build can leave objects compiled against the old layout and crash at runtime.
    [switch]$Rebuild
)

$ErrorActionPreference = 'Stop'

$repositoryRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'BuildCommon.ps1')

Initialize-HPL2Dependencies -RepositoryRoot $repositoryRoot
$msbuild = Get-MSBuildPath

$commonArguments = @(
    '/m',
    '/nologo',
    '/p:Configuration=Release',
    '/p:Platform=Win32'
)
if ($Rebuild) {
    $commonArguments += '/t:Rebuild'
}

# Lux.vcxproj builds HPL2 through its project reference. A separate HPL2 step would make -Rebuild
# compile the engine twice, because Rebuild on Lux also rebuilds its references.
Invoke-MSBuildProject -MSBuild $msbuild -ProjectPath (Join-Path $repositoryRoot 'src\amnesia\src\game\Lux.vcxproj') -Description 'HPL2 and Amnesia (Release|Win32)' -CommonArguments $commonArguments

Write-Host "Build complete: $(Join-Path $repositoryRoot 'artifacts\Release\Amnesia.exe')"
