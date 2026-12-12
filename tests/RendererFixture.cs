using System;
using System.Drawing;
using System.Windows.Forms;

// A separate-process native window that can be resized like a video sink.
internal static class RendererFixture
{
    [STAThread]
    static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new Form {
            Text = "AirPlay Video Stream",
            BackColor = Color.DarkSlateBlue,
            ClientSize = new Size(720, 1560),
            StartPosition = FormStartPosition.Manual,
            Location = new Point(20, 20)
        });
    }
}
