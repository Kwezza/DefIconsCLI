#requires -Version 5.1
<#
.SYNOPSIS
Saves the current WinUAE display to a PNG and prints its absolute path.
.PARAMETER Path
Destination PNG filename, including any directory. Existing files are protected.
.PARAMETER ScreenshotDirectory
WinUAE's configured screenshot folder. Defaults to the current user's WinUAE setting.
.PARAMETER PipeName
WinUAE named pipe, without the \\.\pipe\ prefix. Specify this when multiple instances are open.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory, Position = 0)]
    [ValidateNotNullOrEmpty()]
    [string] $Path,

    [ValidateNotNullOrEmpty()]
    [string] $ScreenshotDirectory,

    [ValidateNotNullOrEmpty()]
    [string] $PipeName = 'WinUAE',

    [ValidateRange(1, 60)]
    [int] $TimeoutSeconds = 5
)

$ErrorActionPreference = 'Stop'
$destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path)
if ([IO.Path]::GetExtension($destination) -ine '.png') {
    throw 'Specify a destination filename ending in .png.'
}
if (Test-Path -LiteralPath $destination) {
    throw "Destination already exists. Choose a new filename. $destination"
}
if (-not $PSBoundParameters.ContainsKey('PipeName') -and
    @(Get-Process -Name winuae, winuae64 -ErrorAction SilentlyContinue).Count -gt 1) {
    throw 'Multiple WinUAE instances are running. Specify the target with -PipeName.'
}
if (-not $ScreenshotDirectory) {
    $ScreenshotDirectory = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Arabuusimiehet\WinUAE' -Name ScreenshotPath -ErrorAction SilentlyContinue
    if (-not $ScreenshotDirectory) {
        throw "WinUAE's screenshot folder was unavailable in the registry. Supply -ScreenshotDirectory."
    }
}
$captureFolder = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($ScreenshotDirectory)
$timeoutMilliseconds = $TimeoutSeconds * 1000

# Serialize calls from this script so each can identify its own new screenshot.
$mutex = [Threading.Mutex]::new($false, 'Local\WinUAE-Screenshot-Capture')
$locked = $false
try {
    try {
        $locked = $mutex.WaitOne($timeoutMilliseconds)
    } catch [Threading.AbandonedMutexException] {
        $locked = $true
    }
    if (-not $locked) {
        throw 'Timed out waiting for another WinUAE screenshot capture.'
    }

    $existing = @{}
    if ([IO.Directory]::Exists($captureFolder)) {
        foreach ($file in [IO.Directory]::EnumerateFiles($captureFolder, '*.png')) {
            $existing[$file] = $true
        }
    }

    $pipe = [IO.Pipes.NamedPipeClientStream]::new(
        '.', $PipeName, [IO.Pipes.PipeDirection]::InOut, [IO.Pipes.PipeOptions]::Asynchronous
    )
    try {
        $pipe.Connect($timeoutMilliseconds)
        $command = [Text.Encoding]::ASCII.GetBytes('DBG sc' + [char]0)
        $write = $pipe.WriteAsync($command, 0, $command.Length)
        if (-not $write.Wait($timeoutMilliseconds)) {
            throw "Timed out sending the screenshot command to WinUAE pipe '$PipeName'."
        }
        $buffer = [byte[]]::new(4096)
        $reply = $pipe.ReadAsync($buffer, 0, $buffer.Length)
        if (-not $reply.Wait($timeoutMilliseconds)) {
            throw "WinUAE pipe '$PipeName' did not reply. Check whether the emulator is responding."
        }
    } finally {
        $pipe.Dispose()
    }

    # DBG sc can reply with 404 after saving successfully. Check the file it wrote.
    $newFiles = @(
        if ([IO.Directory]::Exists($captureFolder)) {
            [IO.Directory]::EnumerateFiles($captureFolder, '*.png') |
                Where-Object { -not $existing.ContainsKey($_) -and [IO.FileInfo]::new($_).Length -gt 0 }
        }
    )
    if ($newFiles.Count -eq 0) {
        throw "WinUAE did not save a new PNG in '$captureFolder'. Check the screenshot folder and PNG output setting."
    }
    if ($newFiles.Count -gt 1) {
        throw "Multiple new PNGs appeared in '$captureFolder'. The capture could not be identified."
    }

    if ($newFiles[0] -ine $destination) {
        [void] [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination))
        [IO.File]::Move($newFiles[0], $destination)
    }
    $destination
} finally {
    if ($locked) {
        $mutex.ReleaseMutex()
    }
    $mutex.Dispose()
}
