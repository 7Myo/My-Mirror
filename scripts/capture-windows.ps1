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
        # Check the client content, excluding the border, before replacing a good capture.
        $samples = 0
        $dark = 0
        $light = 0
        for ($y = 20; $y -lt ($bitmap.Height - 20); $y += 4) {
            for ($x = 20; $x -lt ($bitmap.Width - 20); $x += 4) {
                $pixel = $bitmap.GetPixel($x, $y)
                $brightness = [int]$pixel.R + [int]$pixel.G + [int]$pixel.B
                if ($brightness -lt 240) { $dark++ }
                if ($brightness -gt 600) { $light++ }
                $samples++
            }
        }
        if ($samples -eq 0 -or $dark -le ($samples / 500) -or $light -le ($samples / 2)) {
            throw 'Refusing to save an empty or black Windows screenshot'
        }
        $directory = Join-Path $root 'docs\screenshots'
        New-Item -ItemType Directory -Force $directory | Out-Null
        $bitmap.Save((Join-Path $directory 'windows-home.png'), [Drawing.Imaging.ImageFormat]::Png)
    } finally { $bitmap.Dispose() }
} finally { $form.Close(); $form.Dispose() }
