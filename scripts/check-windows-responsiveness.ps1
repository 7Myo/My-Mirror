# Run with Windows PowerShell -STA after build.ps1.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
[Windows.Forms.Application]::SetCompatibleTextRenderingDefault($false)
$assembly = [Reflection.Assembly]::LoadFile((Join-Path $root 'MyMirror.exe'))
$type = $assembly.GetType('Mirror')
$flags = [Reflection.BindingFlags]'Instance,NonPublic'

function New-Mirror {
    $type.GetConstructor($flags, $null, [Type[]]@([bool]), $null).Invoke(@($false))
}
function Pump-Until($condition) {
    $deadline = [DateTime]::UtcNow.AddSeconds(10)
    while (!(& $condition)) {
        if ([DateTime]::UtcNow -gt $deadline) { throw 'UI operation timed out' }
        [Windows.Forms.Application]::DoEvents()
        Start-Sleep -Milliseconds 5
    }
}

# A stop must suspend the caller, keep controls locked, and honor a close
# received before its UI continuation. Repeat to exercise completion races.
for ($i = 0; $i -lt 10; $i++) {
    $form = New-Mirror
    $childId = $null
    try {
        $form.Show()
        $child = Start-Process (Join-Path $PSHOME 'powershell.exe') -ArgumentList '-NoProfile -NonInteractive -Command Start-Sleep -Seconds 60' -WindowStyle Hidden -PassThru
        $childId = $child.Id
        $type.GetField('child', $flags).SetValue($form, $child)
        $task = $type.GetMethod('TryStop', $flags).Invoke($form, @('Test stop'))
        if (!$task.IsCompleted) {
            if (!$type.GetField('stopping', $flags).GetValue($form)) { throw 'Pending stop did not lock the receiver' }
            $audio = $type.GetField('airPlayAudio', $flags).GetValue($form)
            if ($audio.Enabled) { throw 'Audio can restart a receiver during stop' }
        }
        $form.Close()
        Pump-Until { $form.IsDisposed -and $task.IsCompleted }
        if (!$task.GetAwaiter().GetResult()) { throw 'Receiver stop failed' }
        if ($null -ne $type.GetField('child', $flags).GetValue($form)) { throw 'Child process was retained' }
    } finally {
        if ($childId) { Stop-Process -Id $childId -ErrorAction SilentlyContinue }
        if (!$form.IsDisposed) { $form.Dispose() }
    }
}
Write-Output 'Asynchronous receiver stop, locked audio, close during stop and disposal OK (10 iterations)'
