# SPDX-License-Identifier: MIT
param(
    [Parameter(Mandatory)] [string] $OutputDirectory,
    [Parameter(Mandatory)] [string] $NasmPath,
    [Parameter(Mandatory)] [string] $WatcomRoot
)

$ErrorActionPreference = 'Stop'
$nasm = (Resolve-Path -LiteralPath $NasmPath).Path
$watcom = (Resolve-Path -LiteralPath $WatcomRoot).Path
$link = Join-Path $watcom 'binnt64/wlink.exe'
$compiler = Join-Path $watcom 'binnt64/wcl.exe'
$resourceCompiler = Join-Path $watcom 'binnt64/wrc.exe'
$output = (New-Item -ItemType Directory -Force -Path $OutputDirectory).FullName
$source = Join-Path $PSScriptRoot 'guest_fixture.asm'
$winexecSource = Join-Path $PSScriptRoot 'winexec_parent.asm'

$targets = @(
    @{ Name = 'messagebox_name'; Define = 'CHOICE=0'; MessageBox = 'MessageBox' }
    @{ Name = 'messagebox_ordinal'; Define = 'CHOICE=0'; MessageBox = '1' }
    @{ Name = 'messagebox_choice'; Define = 'CHOICE=1'; MessageBox = '1' }
    @{ Name = 'fixture_setup'; Define = 'INSTALLER=1'; MessageBox = '1' }
    @{ Name = 'video_bios'; Define = 'VIDEO_BIOS=1'; MessageBox = '1' }
)

function Build-AssemblyFixture(
    [string] $Name,
    [string] $Assembly,
    [string[]] $Define,
    [string[]] $Imports
) {
    $defines = @(foreach ($symbol in $Define) { "-D$symbol" })
    & $nasm -f obj @defines -o "$Name.obj" $Assembly
    if ($LASTEXITCODE -ne 0) { throw "NASM failed for $Name" }

    $directives = @(
        'system windows'
        "name $Name.exe"
        'option start=ne_entry'
        'option stack=1024'
        "file $Name.obj"
    ) + $Imports
    [IO.File]::WriteAllLines((Join-Path $output "$Name.lnk"), $directives)
    & $link "@$Name.lnk"
    if ($LASTEXITCODE -ne 0) { throw "WLINK failed for $Name" }
}

$oldWatcom = $env:WATCOM
$oldPath = $env:Path
$oldInclude = $env:INCLUDE
Push-Location -LiteralPath $output
try {
    $env:WATCOM = $watcom
    $env:Path = "$watcom/binnt64;$oldPath"
    foreach ($target in $targets) {
        $imports = @("import WinMessageBox USER.$($target.MessageBox)")
        if ($target.Name -eq 'fixture_setup') {
            $imports += @('import WinLCreate KERNEL.83', 'import WinLWrite KERNEL.86', 'import WinLClose KERNEL.81')
        }
        Build-AssemblyFixture -Name $target.Name -Assembly $source -Define $target.Define -Imports $imports
    }
    $winexecImport = @('import WinExec KERNEL.166')
    Build-AssemblyFixture -Name 'winexec_parent' -Assembly $winexecSource -Define 'OUTSIDE=0' -Imports $winexecImport
    Build-AssemblyFixture -Name 'winexec_traversal' -Assembly $winexecSource -Define 'OUTSIDE=1' -Imports $winexecImport
    $cooperativeImports = $winexecImport + @('import GetCurrentTask KERNEL.36', 'import GetNumTasks KERNEL.152',
        'import IsTask KERNEL.320', 'import TaskFirst TOOLHELP.63', 'import TaskNext TOOLHELP.64')
    Build-AssemblyFixture -Name 'winexec_cooperative' -Assembly $winexecSource -Define 'COOPERATIVE=1' `
        -Imports ($cooperativeImports + 'import PeekMessage USER.109')
    Build-AssemblyFixture -Name 'winexec_timer_parent' -Assembly $winexecSource -Define @('COOPERATIVE=1', 'BLOCKING_TIMER=1') `
        -Imports ($cooperativeImports + @('import GetMessage USER.108', 'import SetTimer USER.10'))
    Build-AssemblyFixture -Name 'drive_mount_fixture' -Assembly (Join-Path $PSScriptRoot 'drive_mount_fixture.asm') -Imports @('import WinGetDriveType KERNEL.136')

    $env:INCLUDE = "$watcom/h;$watcom/h/win"
    foreach ($name in @('watcom_fixture', 'winexec_child', 'resource_fixture', 'module_alias_fixture', 'bitmap_fixture', 'paint_fixture')) {
        & $compiler -q -bt=windows -ms -l=windows (Join-Path $PSScriptRoot "$name.c")
        if ($LASTEXITCODE -ne 0) { throw "WCL failed for $name" }
    }
    foreach ($name in @('resource_fixture', 'bitmap_fixture')) {
        & $resourceCompiler -q -r -bt=windows "-fo=$name.res" (Join-Path $PSScriptRoot "$name.rc")
        if ($LASTEXITCODE -ne 0) { throw "WRC failed to compile $name.rc" }
        & $resourceCompiler -q -bt=windows "$name.res" "$name.exe"
        if ($LASTEXITCODE -ne 0) { throw "WRC failed to attach the Win16 resources to $name.exe" }
    }
} finally {
    $env:WATCOM = $oldWatcom
    $env:Path = $oldPath
    $env:INCLUDE = $oldInclude
    Pop-Location
}
