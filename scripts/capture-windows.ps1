$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
[Windows.Forms.Application]::SetCompatibleTextRenderingDefault($false)
$assembly = [Reflection.Assembly]::LoadFile((Join-Path $root 'MyMirror.exe'))
$type = $assembly.GetType('Mirror')
$flags = [Reflection.BindingFlags]'Instance,NonPublic'
$form = $type.GetConstructor($flags, $null, [Type[]]@([bool]), $null).Invoke(@($false))
try {
    $form.Show()
    $form.ActiveControl = [Windows.Forms.Control]$form.AcceptButton
    [Windows.Forms.Application]::DoEvents()
    $bitmap = New-Object Drawing.Bitmap $form.Width, $form.Height
    try {
        $form.DrawToBitmap($bitmap, (New-Object Drawing.Rectangle 0, 0, $form.Width, $form.Height))
        $directory = Join-Path $root 'docs\screenshots'
        New-Item -ItemType Directory -Force $directory | Out-Null
        $bitmap.Save((Join-Path $directory 'windows-home.png'), [Drawing.Imaging.ImageFormat]::Png)
    } finally { $bitmap.Dispose() }
} finally { $form.Close(); $form.Dispose() }
