$ErrorActionPreference = 'Stop'
function Get-CheckedFile($url, $path, $hash) {
    Invoke-WebRequest $url -OutFile $path
    if ((Get-FileHash $path).Hash -ne $hash) { throw "Checksum mismatch for $path" }
}
Set-Location $env:RUNNER_TEMP
Get-CheckedFile 'https://github.com/anomalyco/blood/releases/download/v0.0.25/blood-0.0.25-windows-x86_64.zip' blood.zip '5a1b0c39c73243f5371d05e60f9f9880255f1d8e3b5069a86c4c77f4bf81b914'
Expand-Archive blood.zip toolchain
$compiler = Get-ChildItem toolchain -Recurse -Filter blood.exe | Select-Object -First 1
if (!$compiler) { throw 'Missing Blood compiler' }
$compiler.DirectoryName >> $env:GITHUB_PATH
Get-CheckedFile 'https://github.com/extoci/bdlp/releases/download/v0.4.0/bdlp.exe' bdlp.exe 'dd3d91835a505a4a3d5cf60b0dcb8188a32109fd5f06db288e0d8bc63f84e0b8'
$env:RUNNER_TEMP >> $env:GITHUB_PATH
Get-CheckedFile 'https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/20261210/mpv-dev-x86_64-20261210-git-afd386480c.7z' mpv.7z '9f7cb0c52e4e1297aa5ab2e33fe59273b81646a8d93b9361042d8d4c875d3af5'
7z x mpv.7z -ompv
if ($LASTEXITCODE) { throw 'mpv extraction failed' }
$dll = Get-ChildItem mpv -Recurse -Filter '*mpv*.dll' | Select-Object -First 1
if (!$dll) { throw 'Missing mpv DLL' }
$dll.DirectoryName >> $env:GITHUB_PATH
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
$exports = dumpbin /nologo /exports $dll.FullName | ForEach-Object {
    if ($_ -match '\s(mpv_\w+)\s*$') { $Matches[1] }
}
if ($exports -notcontains 'mpv_create') { throw 'No mpv exports' }
@("LIBRARY $($dll.Name)", 'EXPORTS') + $exports | Set-Content mpv.def -Encoding ascii
lib.exe /nologo /def:mpv.def /machine:x64 /out:mpv.lib
if ($LASTEXITCODE) { throw 'Import library creation failed' }
"LIB=$env:RUNNER_TEMP;$env:LIB" >> $env:GITHUB_ENV
$render = Get-ChildItem mpv -Recurse -Filter render.h | Where-Object { $_.Directory.Name -eq "mpv" } | Select-Object -First 1
if (!$render) { throw "Missing mpv render headers" }
"INCLUDE=$($render.Directory.Parent.FullName);$env:INCLUDE" >> $env:GITHUB_ENV
# Run each native test in isolation to get per-test process failures.
'BLOOD_TEST_COHORT=0' >> $env:GITHUB_ENV
'BLOOD_TEST_PROFILE=1' >> $env:GITHUB_ENV
"BT_MPV_DLL=$($dll.FullName)" >> $env:GITHUB_ENV
