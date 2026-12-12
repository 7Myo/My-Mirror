$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
[Windows.Forms.Application]::SetCompatibleTextRenderingDefault($false)
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class RendererGeometry {
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] public struct Point { public int X, Y; }
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr window, IntPtr after, int x, int y, int width, int height, uint flags);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr window, out Rect rect);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out Rect rect);
    [DllImport("user32.dll")] public static extern bool ScreenToClient(IntPtr window, ref Point point);
}
'@
function Pump-Until($condition) {
    $deadline = [DateTime]::UtcNow.AddSeconds(5)
    while (!(& $condition)) {
        if ([DateTime]::UtcNow -gt $deadline) { throw 'Renderer was not fitted to the video host' }
        [Windows.Forms.Application]::DoEvents()
        Start-Sleep -Milliseconds 5
    }
}
$assembly = [Reflection.Assembly]::LoadFile((Join-Path $root 'MyMirror.exe'))
$type = $assembly.GetType('Mirror')
$flags = [Reflection.BindingFlags]'Instance,NonPublic'
$temporary = Join-Path ([IO.Path]::GetTempPath()) ('my-mirror-renderer-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $temporary | Out-Null
$fixturePath = Join-Path $temporary 'RendererFixture.exe'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /target:winexe /reference:System.Windows.Forms.dll /reference:System.Drawing.dll "/out:$fixturePath" (Join-Path $root 'tests\RendererFixture.cs')
if ($LASTEXITCODE -ne 0) { throw 'Renderer fixture compilation failed' }
$form = $null
$fixture = $null
try {
    $form = $type.GetConstructor($flags, $null, [Type[]]@([bool]), $null).Invoke(@($false))
    $form.Show()
    $fixture = Start-Process $fixturePath -PassThru
    Pump-Until { $fixture.Refresh(); $fixture.MainWindowHandle -ne [IntPtr]::Zero }
    $window = $fixture.MainWindowHandle
    $type.GetMethod('OpenStream', $flags).Invoke($form, @($window))
    $hostForm = $type.GetField('stream', $flags).GetValue($form)
    if ($type.GetField('rendererHook', $flags).GetValue($form) -eq [IntPtr]::Zero) { throw 'Native resize hook was not installed' }
    function Fills-Host {
        $client = New-Object RendererGeometry+Rect
        $bounds = New-Object RendererGeometry+Rect
        if (![RendererGeometry]::GetClientRect($window, [ref]$client)) { return $false }
        if (![RendererGeometry]::GetWindowRect($window, [ref]$bounds)) { return $false }
        $origin = New-Object RendererGeometry+Point
        $origin.X = $bounds.Left
        $origin.Y = $bounds.Top
        if (![RendererGeometry]::ScreenToClient($hostForm.Handle, [ref]$origin)) { return $false }
        return $origin.X -eq 0 -and $origin.Y -eq 0 -and ($client.Right - $client.Left) -eq $hostForm.ClientSize.Width -and ($client.Bottom - $client.Top) -eq $hostForm.ClientSize.Height
    }
    Pump-Until { Fills-Host }
    # The application's polling timer stays stopped: these corrections must be
    # delivered by native events from the separate renderer process.
    $timer = $type.GetField('timer', $flags).GetValue($form)
    if ($timer.Enabled) { throw 'Test requires the native event path without polling' }
    foreach ($size in @(@(150,266), @(1280,720), @(720,1560), @(320,240), @(150,266))) {
        if (![RendererGeometry]::SetWindowPos($window, [IntPtr]::Zero, 150, 300, $size[0], $size[1], 0x14)) { throw 'Could not change renderer geometry' }
        Pump-Until { Fills-Host }
    }
    # A moved surface at the right size also needs its origin restored.
    [void][RendererGeometry]::SetWindowPos($window, [IntPtr]::Zero, 40, 20, $hostForm.ClientSize.Width, $hostForm.ClientSize.Height, 0x14)
    Pump-Until { Fills-Host }
    $hostForm.ClientSize = New-Object Drawing.Size 360, 640
    Pump-Until { Fills-Host }
    $form.Close()
    Pump-Until { $form.IsDisposed }
    if ($type.GetField('rendererHook', $flags).GetValue($form) -ne [IntPtr]::Zero) { throw 'Native resize hook was retained after close' }
    Write-Output 'Foreign renderer: small photo, landscape, portrait, moved surface, host resize and hook cleanup OK'
} finally {
    if ($form -and !$form.IsDisposed) { $form.Dispose() }
    if ($fixture) {
        if (!$fixture.HasExited) { $fixture.Kill() }
        $fixture.WaitForExit()
        $fixture.Dispose()
    }
    Remove-Item -LiteralPath $temporary -Recurse -Force
}
