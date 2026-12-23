param([int]$Id,[string]$Out)
# Captura la ventana de un proceso por su PID (aunque haya otros Vita3K abiertos)
Add-Type -AssemblyName System.Drawing
Add-Type 'using System; using System.Runtime.InteropServices; public class Cap { [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f); [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out R r); public struct R { public int l,t,r,b; } }'
$h=(Get-Process -Id $Id).MainWindowHandle; $r=New-Object Cap+R; [void][Cap]::GetClientRect($h,[ref]$r)
$b=New-Object Drawing.Bitmap $r.r,$r.b; $g=[Drawing.Graphics]::FromImage($b); $dc=$g.GetHdc(); [void][Cap]::PrintWindow($h,$dc,3); $g.ReleaseHdc($dc); $b.Save($Out); "$($r.r)x$($r.b)"
