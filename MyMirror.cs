using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.ServiceProcess;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Win32.SafeHandles;

internal sealed class Mirror : Form
{
    static readonly string Engine = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), @"uxplay-windows\uxplay-windows.exe");
    static readonly string ArgsFile = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), @"leapbtw\uxplay-windows\arguments.txt");
    static readonly string RecoveryFile = ArgsFile + ".mymirror-recovery";
    static readonly string MachineArgs = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData), @"uxplay-windows\arguments.txt");
    static readonly Encoding Utf8 = new UTF8Encoding(false);
    const int Port = 7010;
    const string ReceiverName = "My-Mirror";
    readonly TextBox pin = new TextBox { ReadOnly = true, AccessibleName = "Code AirPlay", Text = "—", Font = new Font("Segoe UI", 32, FontStyle.Bold), TextAlign = HorizontalAlignment.Center, Dock = DockStyle.Fill };
    readonly Label status = new Label { AutoSize = true, MaximumSize = new Size(420, 0), Text = "Récepteur arrêté." };
    readonly CheckBox airPlayAudio = new CheckBox { Text = "&Son AirPlay", AutoSize = true, Checked = true };
    readonly Button retry = new Button { Text = "&Réessayer", AutoSize = true, Visible = false };
    readonly Button updateButton = new Button { Text = "Mettre à &jour", AutoSize = true, Visible = false };
    readonly System.Windows.Forms.Timer timer = new System.Windows.Forms.Timer { Interval = 500 };
    NotifyIcon tray;
    ContextMenuStrip trayMenu;
    Form stream;
    IntPtr renderer;
    IntPtr rendererHook;
    WinEventCallback rendererCallback;
    bool closingStream;
    bool exiting;
    bool setupRequired;
    bool preparing;
    bool stopping;
    bool polling;
    bool allowClose;
    bool closePending;
    Process child;
    EngineJob job;
    readonly Stopwatch startup = new Stopwatch();
    bool ready;
    IntPtr rejectedRenderer;

    [STAThread]
    static void Main(string[] args)
    {
        bool unique;
        using (var mutex = new Mutex(true, @"Local\MyMirrorAirPlay", out unique))
        {
            if (!unique) { MessageBox.Show("My Mirror est déjà ouvert."); return; }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new Mirror(Array.IndexOf(args, "--manuel") < 0));
        }
    }

    Mirror(bool autoStart)
    {
        Text = "My Mirror";
        Icon = Icon.ExtractAssociatedIcon(typeof(Mirror).Assembly.Location);
        bool highContrast = SystemInformation.HighContrast;
        Color secondary = highContrast ? SystemColors.WindowText : Color.FromArgb(82, 88, 96);
        if (!highContrast)
        {
            BackColor = Color.White;
            ForeColor = Color.FromArgb(26, 28, 31);
            pin.BackColor = Color.FromArgb(231, 240, 254);
            pin.ForeColor = ForeColor;
            status.TextChanged += delegate
            {
                status.ForeColor = status.Text.StartsWith("Prêt à se connecter", StringComparison.Ordinal)
                    ? Color.FromArgb(24, 112, 52) : secondary;
            };
        }
        Font = new Font("Segoe UI", 10);
        StartPosition = FormStartPosition.CenterScreen;
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        AutoScaleMode = AutoScaleMode.Dpi;
        ClientSize = new Size(420, 410);
        AutoScroll = true;
        var layout = new TableLayoutPanel { Dock = DockStyle.Top, AutoSize = true, Padding = new Padding(24), ColumnCount = 1, RowCount = 9 };
        layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        var header = new TableLayoutPanel { AutoSize = true, Dock = DockStyle.Top, ColumnCount = 2, RowCount = 2 };
        header.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
        header.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        var mark = new PictureBox { Image = LoadHeaderLogo(), Size = new Size(54, 54), SizeMode = PictureBoxSizeMode.Zoom, Anchor = AnchorStyles.Left, Margin = new Padding(0, 0, 14, 0) };
        header.Controls.Add(mark, 0, 0);
        header.SetRowSpan(mark, 2);
        header.Controls.Add(new Label { Text = "My Mirror", AutoSize = true, Font = new Font("Segoe UI", 23, FontStyle.Bold) }, 1, 0);
        status.MaximumSize = new Size(270, 0);
        status.ForeColor = secondary;
        header.Controls.Add(status, 1, 1);
        layout.Controls.Add(header);
        layout.Controls.Add(new Label { Text = ReceiverName, AutoSize = true, Font = new Font("Segoe UI", 14, FontStyle.Bold) });
        layout.Controls.Add(new Label { Text = "&Code AirPlay", AutoSize = true, TabIndex = 3 });
        pin.TabIndex = 4;
        layout.Controls.Add(pin);
        airPlayAudio.TabIndex = 5;
        layout.Controls.Add(airPlayAudio);
        layout.Controls.Add(new Label { Text = "Sur l’iPhone, ouvre Recopie de l’écran puis choisis " + ReceiverName + ".", MaximumSize = new Size(350, 0), AutoSize = true, ForeColor = secondary });
        retry.TabIndex = 6;
        layout.Controls.Add(retry);
        layout.Controls.Add(updateButton);
        layout.Controls.Add(new Label { Text = "Created by 7myo", AutoSize = true, ForeColor = secondary });
        for (int i = 0; i < layout.RowCount; i++) layout.RowStyles.Add(new RowStyle(SizeType.AutoSize));
        foreach (Control c in layout.Controls) c.Margin = new Padding(0, 4, 0, 5);
        header.Margin = new Padding(0, 0, 0, 14);
        Controls.Add(layout);
        AcceptButton = retry;
        retry.Click += async delegate
        {
            if (setupRequired) await PrepareReceiver();
            else await TryStart();
        };
        airPlayAudio.Click += async delegate
        {
            if (child == null || preparing || stopping) return;
            if (await TryStop()) await TryStart();
            else airPlayAudio.Checked = !airPlayAudio.Checked;
        };
        timer.Tick += async delegate { await Poll(); };
        FormClosing += async delegate(object sender, FormClosingEventArgs e)
        {
            if (allowClose) return;
            e.Cancel = true;
            if (preparing) return;
            if (stopping)
            {
                if (!exiting) { exiting = true; closePending = true; }
                return;
            }
            exiting = true;
            if (await TryStop())
            {
                allowClose = true;
                Close();
            }
            else exiting = false;
        };
        FormClosed += delegate
        {
            StopRendererWatch();
            mark.Image.Dispose();
            timer.Dispose();
            if (tray != null) tray.Dispose();
            if (trayMenu != null) trayMenu.Dispose();
        };
        trayMenu = new ContextMenuStrip();
        trayMenu.Items.Add("Quitter My Mirror", null, delegate { Close(); });
        tray = new NotifyIcon { Icon = Icon, Text = "My Mirror", ContextMenuStrip = trayMenu, Visible = true };
        if (autoStart) Shown += async delegate { await TryStart(); await CheckUpdate(); };
        else retry.Visible = true;
    }

    static Image LoadHeaderLogo()
    {
        using (var source = typeof(Mirror).Assembly.GetManifestResourceStream("MyMirror.Logo.png"))
        using (var image = Image.FromStream(source))
            return new Bitmap(image);
    }

    async Task CheckUpdate()
    {
        AppUpdate update;
        try { update = await AppUpdate.Check(); }
        catch (Exception) { return; }
        if (IsDisposed || update == null) return;
        updateButton.Text = "Mettre à &jour (" + update.Tag + ")";
        updateButton.Visible = true;
        updateButton.Click += async delegate { await InstallUpdate(update); };
    }

    async Task InstallUpdate(AppUpdate update)
    {
        if (preparing || stopping || stream != null) return;
        preparing = true;
        updateButton.Enabled = false;
        string download = null;
        try
        {
            string target = typeof(Mirror).Assembly.Location;
            download = await update.Download(target);
            if (stream != null || !await TryStop()) return;
            AppUpdate.Schedule(target, download);
            download = null;
            preparing = false;
            Close();
        }
        catch (Exception e)
        {
            MessageBox.Show(this, e.Message, "Mise à jour My Mirror");
        }
        finally
        {
            if (download != null)
            {
                try { File.Delete(download); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
            preparing = false;
            if (!IsDisposed) retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = true;
        }
    }

    async Task TryStart()
    {
        if (child != null || preparing || stopping || exiting) return;
        preparing = true;
        retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = false;
        setupRequired = false;
        retry.Text = "&Réessayer";
        status.Text = "Démarrage du récepteur…";
        bool prepared = false;
        try
        {
            string error = null;
            try
            {
                if (await Task.Run(() => ReceiverSetup.NeedsSetup(Engine)))
                {
                    setupRequired = true;
                    status.Text = "Une préparation est nécessaire au premier lancement.";
                    retry.Text = "&Préparer AirPlay";
                    retry.Visible = true;
                    return;
                }
                string code = MakeCode();
                bool audio = airPlayAudio.Checked;
                await Task.Run(() =>
                {
                    if (File.Exists(MachineArgs)) throw new InvalidOperationException("Une configuration UxPlay est imposée dans ProgramData. Elle doit être gérée par l’administrateur.");
                    var engines = Process.GetProcessesByName("uxplay-windows");
                    try
                    {
                        if (engines.Any(p => !p.HasExited))
                            throw new InvalidOperationException("UxPlay tourne déjà. Fais un clic droit sur son icône près de l’horloge, choisis Quitter, puis clique sur Réessayer.");
                    }
                    finally { foreach (var engine in engines) engine.Dispose(); }
                    Restore();
                    using (var svc = new ServiceController("Bonjour Service"))
                        if (svc.Status != ServiceControllerStatus.Running) throw new InvalidOperationException("Le service Bonjour doit être démarré.");
                    Directory.CreateDirectory(Path.GetDirectoryName(ArgsFile));
                    string config = EngineArguments(code, audio);
                    SaveRecovery(config);
                    prepared = true;
                    WriteFile(ArgsFile, Utf8.GetBytes(config));
                    job = new EngineJob();
                    child = Process.Start(new ProcessStartInfo(Engine) { WorkingDirectory = Path.GetDirectoryName(Engine), UseShellExecute = false });
                    job.Attach(child);
                });
                startup.Restart();
                ready = false;
                rejectedRenderer = IntPtr.Zero;
                status.Text = "Démarrage du récepteur…";
                pin.Text = code;
                retry.Visible = false;
                timer.Start();
            }
            catch (Exception e) { error = e.Message; }
            // Framework's C# compiler cannot await inside a catch clause.
            if (error != null)
            {
                if (prepared)
                {
                    if (child != null)
                    {
                        if (await TryStop()) status.Text = error;
                        return;
                    }
                    ReleaseJob();
                    try { Restore(); } catch (Exception restoreError) { error += " " + restoreError.Message; }
                }
                status.Text = error;
                retry.Visible = child == null;
            }
        }
        finally
        {
            preparing = false;
            retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = true;
        }
    }

    async Task PrepareReceiver()
    {
        if (preparing) return;
        preparing = true;
        retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = false;
        status.Text = "Préparation d’AirPlay…";
        try
        {
            var progress = new Progress<string>(message => status.Text = message);
            await Task.Run(() => ReceiverSetup.Prepare(Engine, progress));
        }
        catch (Exception e)
        {
            status.Text = e.Message;
            return;
        }
        finally
        {
            preparing = false;
            retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = true;
        }
        await TryStart();
    }

    static string EngineArguments(string code, bool withAudio)
    {
        string options = "-n " + ReceiverName + " -nh -pin " + code + " -p " + Port + " -vs d3d11videosink -fps 60 -nofreeze";
        return withAudio ? options : options + " -as 0";
    }

    static void WriteFile(string path, byte[] bytes)
    {
        string temporary = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            File.WriteAllBytes(temporary, bytes);
            if (File.Exists(path)) File.Replace(temporary, path, null);
            else File.Move(temporary, path);
        }
        finally { File.Delete(temporary); }
    }

    static string MakeCode()
    {
        using (var rng = RandomNumberGenerator.Create())
        {
            var bytes = new byte[2];
            int value;
            do { rng.GetBytes(bytes); value = BitConverter.ToUInt16(bytes, 0); } while (value >= 63000);
            return (1000 + value % 9000).ToString();
        }
    }

    static void SaveRecovery(string config)
    {
        byte[] previous = File.Exists(ArgsFile) ? File.ReadAllBytes(ArgsFile) : null;
        using (var buffer = new MemoryStream())
        using (var writer = new BinaryWriter(buffer, Utf8))
        {
            writer.Write(config);
            writer.Write(previous != null);
            if (previous != null) writer.Write(previous);
            writer.Flush();
            WriteFile(RecoveryFile, buffer.ToArray());
        }
    }

    static void Restore()
    {
        if (!File.Exists(RecoveryFile)) return;
        string config;
        byte[] previous;
        using (var buffer = new MemoryStream(File.ReadAllBytes(RecoveryFile)))
        using (var reader = new BinaryReader(buffer, Utf8))
        {
            config = reader.ReadString();
            previous = reader.ReadBoolean() ? reader.ReadBytes(checked((int)(buffer.Length - buffer.Position))) : null;
        }
        if (File.Exists(ArgsFile) && File.ReadAllBytes(ArgsFile).SequenceEqual(Utf8.GetBytes(config)))
        {
            if (previous == null) File.Delete(ArgsFile);
            else WriteFile(ArgsFile, previous);
        }
        File.Delete(RecoveryFile);
    }

    async Task<bool> TryStop(string message = "Récepteur arrêté.")
    {
        if (stopping) return false;
        stopping = true;
        timer.Stop();
        retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = false;
        if (child != null) status.Text = "Arrêt du récepteur…";
        try
        {
            await Task.Run(() =>
            {
                if (child != null && !child.HasExited)
                {
                    bool attached = job != null && job.Attached;
                    ReleaseJob();
                    if (!attached)
                    {
                        try { child.Kill(); }
                        catch (InvalidOperationException) { if (!child.HasExited) throw; }
                    }
                    if (!child.WaitForExit(3000)) throw new InvalidOperationException("UxPlay ne s’est pas encore arrêté.");
                }
            });
            Finish(message);
            CloseStream();
            return true;
        }
        catch (Exception e) { status.Text = e.Message; return false; }
        finally
        {
            stopping = false;
            retry.Enabled = airPlayAudio.Enabled = updateButton.Enabled = !preparing;
            if (child != null) timer.Start();
            if (closePending)
            {
                closePending = false;
                BeginInvoke(new Action(Close));
            }
        }
    }

    void Finish(string message)
    {
        timer.Stop();
        startup.Reset();
        ReleaseJob();
        if (child != null) child.Dispose();
        child = null;
        retry.Visible = !exiting;
        pin.Text = "—";
        try { Restore(); }
        catch (Exception e) { message += " Restauration à réessayer au prochain démarrage : " + e.Message; }
        status.Text = message;
    }

    void ReleaseJob()
    {
        if (job == null) return;
        job.Dispose();
        job = null;
    }

    async Task Poll()
    {
        if (polling || stopping || preparing) return;
        polling = true;
        try
        {
            if (child == null) return;
            if (child.HasExited)
            {
                if (stream != null) Close();
                else Finish("Le moteur AirPlay s’est arrêté. Vérifie Bonjour et ferme tout autre récepteur.");
                return;
            }
            if (stream != null && (!IsWindow(renderer) || !IsWindowVisible(renderer)))
            {
                Close();
                return;
            }
            // A sink may resize or move its own window when the video caps change.
            // Keep the embedded surface fitted even if a native event was missed.
            if (stream != null) SizeStream();
            var process = child;
            int pid = process.Id;
            bool listening = !ready && await Task.Run(() => Listening(pid));
            if (child != process || stopping || exiting) return;
            if (!ready && listening)
            {
                ready = true;
                status.Text = "Prêt à se connecter";
            }
            else if (!ready && startup.Elapsed.TotalSeconds >= 15)
            {
                await TryStop("Aucun port AirPlay ne répond. Ferme les autres récepteurs et clique sur Réessayer.");
                return;
            }
            if (stream == null)
            {
                IntPtr window = FindRenderer(child.Id);
                if (window != IntPtr.Zero && window != rejectedRenderer)
                {
                    try { OpenStream(window); }
                    catch { rejectedRenderer = window; throw; }
                }
            }
        }
        catch (Exception e) { status.Text = e.Message; }
        finally { polling = false; }
    }

    void CloseStream()
    {
        if (stream == null) return;
        closingStream = true;
        try { stream.Close(); }
        finally { closingStream = false; }
    }

    void OpenStream(IntPtr window)
    {
        var form = new Form {
            Text = "My Mirror · Vidéo",
            Icon = Icon,
            BackColor = Color.Black,
            FormBorderStyle = FormBorderStyle.FixedSingle,
            MaximizeBox = false,
            StartPosition = FormStartPosition.CenterScreen
        };
        Rectangle workArea = Screen.FromControl(this).WorkingArea;
        NativeRect bounds;
        Size source = GetClientRect(window, out bounds) && bounds.Right > 0 && bounds.Bottom > 0
            ? new Size(bounds.Right, bounds.Bottom) : new Size(720, 1280);
        form.ClientSize = FitVideo(source, new Size(Math.Max(1, workArea.Width - 32), Math.Max(1, workArea.Height - 80)));
        form.StartPosition = FormStartPosition.Manual;
        form.Location = new Point(workArea.Left + (workArea.Width - form.Width) / 2, workArea.Top + (workArea.Height - form.Height) / 2);
        UseLightCaption(form);
        IntPtr host = form.Handle;
        int style = GetWindowLong(window, -16);
        ShowWindow(window, 0);
        SetWindowLong(window, -16, (style & ~unchecked((int)0x80CF0000)) | 0x40000000);
        SetParent(window, host);
        if (GetParent(window) != host)
        {
            SetWindowLong(window, -16, style);
            ShowWindow(window, 5);
            form.Dispose();
            throw new InvalidOperationException("Impossible d’intégrer la vidéo à la fenêtre My Mirror.");
        }

        renderer = window;
        stream = form;
        WatchRenderer();
        form.Resize += delegate { SizeStream(); };
        form.FormClosing += delegate(object sender, FormClosingEventArgs e)
        {
            if (!closingStream)
            {
                e.Cancel = true;
                Close();
            }
        };
        form.FormClosed += delegate
        {
            StopRendererWatch();
            stream = null;
            renderer = IntPtr.Zero;
            if (!exiting) Close();
        };
        form.Show();
        SetWindowPos(window, IntPtr.Zero, 0, 0, form.ClientSize.Width, form.ClientSize.Height, 0x34);
        SizeStream();
        ShowWindow(window, 5);
        Hide();
    }

    static Size FitVideo(Size source, Size available)
    {
        double scale = Math.Min(1.0, Math.Min((double)available.Width / source.Width, (double)available.Height / source.Height));
        return new Size(Math.Max(1, (int)Math.Round(source.Width * scale)), Math.Max(1, (int)Math.Round(source.Height * scale)));
    }

    [StructLayout(LayoutKind.Sequential)]
    struct NativeRect { public int Left, Top, Right, Bottom; }

    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr window, out NativeRect rectangle);

    void SizeStream()
    {
        if (stream == null || stream.IsDisposed || !IsWindow(renderer)) return;
        Size target = stream.ClientSize;
        if (target.Width <= 0 || target.Height <= 0 || stream.WindowState == FormWindowState.Minimized) return;
        NativeRect client, bounds;
        if (!GetClientRect(renderer, out client) || !GetWindowRect(renderer, out bounds)) return;
        var origin = new NativePoint { X = bounds.Left, Y = bounds.Top };
        if (!ScreenToClient(stream.Handle, ref origin)) return;
        if (origin.X == 0 && origin.Y == 0 && client.Right - client.Left == target.Width && client.Bottom - client.Top == target.Height) return;
        // No frame-change flag here: avoid redundant WM_SIZE/repaint loops.
        SetWindowPos(renderer, IntPtr.Zero, 0, 0, target.Width, target.Height, 0x14);
    }

    void WatchRenderer()
    {
        StopRendererWatch();
        int owner;
        GetWindowThreadProcessId(renderer, out owner);
        rendererCallback = delegate(IntPtr hook, uint type, IntPtr window, int objectId, int childId, uint thread, uint time)
        {
            if (window == renderer && objectId == 0 && childId == 0 && !closingStream && !exiting) SizeStream();
        };
        // Out-of-context events are delivered on this UI thread, including for
        // the foreign GStreamer window. Keep the delegate alive until unhooked.
        rendererHook = SetWinEventHook(0x800B, 0x800B, IntPtr.Zero, rendererCallback, (uint)owner, 0, 0);
    }

    void StopRendererWatch()
    {
        if (rendererHook != IntPtr.Zero) UnhookWinEvent(rendererHook);
        rendererHook = IntPtr.Zero;
        rendererCallback = null;
    }

    [StructLayout(LayoutKind.Sequential)]
    struct NativePoint { public int X, Y; }
    delegate void WinEventCallback(IntPtr hook, uint type, IntPtr window, int objectId, int childId, uint thread, uint time);
    [DllImport("user32.dll")] static extern IntPtr SetWinEventHook(uint first, uint last, IntPtr module, WinEventCallback callback, uint process, uint thread, uint flags);
    [DllImport("user32.dll")] static extern bool UnhookWinEvent(IntPtr hook);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window, out NativeRect rectangle);
    [DllImport("user32.dll")] static extern bool ScreenToClient(IntPtr window, ref NativePoint point);

    static IntPtr FindRenderer(int pid)
    {
        IntPtr result = IntPtr.Zero;
        EnumWindows(delegate(IntPtr window, IntPtr context)
        {
            int owner;
            GetWindowThreadProcessId(window, out owner);
            if (owner != pid || !IsWindowVisible(window)) return true;
            var title = new StringBuilder(256);
            GetWindowText(window, title, title.Capacity);
            string name = title.ToString();
            if (name.IndexOf("AirPlay Video Stream", StringComparison.OrdinalIgnoreCase) < 0 &&
                !(name.IndexOf("Direct", StringComparison.OrdinalIgnoreCase) >= 0 &&
                  name.IndexOf("enderer", StringComparison.OrdinalIgnoreCase) >= 0)) return true;
            result = window;
            return false;
        }, IntPtr.Zero);
        return result;
    }

    delegate bool WindowCallback(IntPtr window, IntPtr context);
    [DllImport("user32.dll")] static extern bool EnumWindows(WindowCallback callback, IntPtr context);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out int pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr window, StringBuilder text, int capacity);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] static extern bool IsWindow(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr SetParent(IntPtr window, IntPtr parent);
    [DllImport("user32.dll")] static extern IntPtr GetParent(IntPtr window);
    [DllImport("user32.dll", EntryPoint = "GetWindowLongW")] static extern int GetWindowLong(IntPtr window, int index);
    [DllImport("user32.dll", EntryPoint = "SetWindowLongW")] static extern int SetWindowLong(IntPtr window, int index, int value);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr window, int command);
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr window, IntPtr after, int x, int y, int width, int height, uint flags);
    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr window, int attribute, ref int value, int size);

    protected override void OnHandleCreated(EventArgs e)
    {
        base.OnHandleCreated(e);
        UseLightCaption(this);
    }

    static void UseLightCaption(Form form)
    {
        int enabled = 0;
        if (!SystemInformation.HighContrast)
            DwmSetWindowAttribute(form.Handle, 20, ref enabled, sizeof(int));
    }

    [System.Runtime.InteropServices.DllImport("iphlpapi.dll")]
    static extern uint GetExtendedTcpTable(IntPtr table, ref int size, bool order, int family, int type, uint reserved);

    static bool Listening(int pid)
    {
        int size = 0;
        GetExtendedTcpTable(IntPtr.Zero, ref size, false, 2, 3, 0);
        if (size < 4) return false;
        IntPtr table = System.Runtime.InteropServices.Marshal.AllocHGlobal(size);
        try
        {
            if (GetExtendedTcpTable(table, ref size, false, 2, 3, 0) != 0) return false;
            int count = Marshal.ReadInt32(table);
            if (count < 0 || count > (size - 4) / 24) return false;
            for (int i = 0; i < count; i++)
            {
                int row = 4 + 24 * i;
                int raw = System.Runtime.InteropServices.Marshal.ReadInt32(table, row + 8);
                int port = ((raw & 255) << 8) | ((raw >> 8) & 255);
                if (port >= Port && port <= Port + 2 && System.Runtime.InteropServices.Marshal.ReadInt32(table, row + 20) == pid) return true;
            }
            return false;
        }
        finally { System.Runtime.InteropServices.Marshal.FreeHGlobal(table); }
    }

    sealed class EngineJob : IDisposable
    {
        const int ExtendedLimitInformation = 9;
        const uint KillOnClose = 0x2000;
        readonly SafeFileHandle handle;
        public bool Attached { get; private set; }

        public EngineJob()
        {
            handle = CreateJobObject(IntPtr.Zero, IntPtr.Zero);
            if (handle.IsInvalid)
            {
                int error = Marshal.GetLastWin32Error();
                handle.Dispose();
                throw new Win32Exception(error);
            }

            var limits = new JobLimits();
            limits.Basic.Flags = KillOnClose;
            if (!SetInformationJobObject(handle, ExtendedLimitInformation, ref limits, Marshal.SizeOf(typeof(JobLimits))))
            {
                int error = Marshal.GetLastWin32Error();
                handle.Dispose();
                throw new Win32Exception(error);
            }
        }

        public void Attach(Process process)
        {
            if (!AssignProcessToJobObject(handle, process.Handle))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            Attached = true;
        }

        public void Dispose() { handle.Dispose(); }

        [StructLayout(LayoutKind.Sequential)]
        struct BasicLimits
        {
            public long ProcessTime, JobTime;
            public uint Flags;
            public UIntPtr MinimumWorkingSet, MaximumWorkingSet;
            public uint ActiveProcessLimit;
            public UIntPtr Affinity;
            public uint PriorityClass, SchedulingClass;
        }

        [StructLayout(LayoutKind.Sequential)]
        struct JobLimits
        {
            public BasicLimits Basic;
            public ulong ReadOperations, WriteOperations, OtherOperations;
            public ulong ReadBytes, WriteBytes, OtherBytes;
            public UIntPtr ProcessMemory, JobMemory, PeakProcessMemory, PeakJobMemory;
        }

        [DllImport("kernel32.dll", EntryPoint = "CreateJobObjectW", SetLastError = true)]
        static extern SafeFileHandle CreateJobObject(IntPtr attributes, IntPtr name);

        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool SetInformationJobObject(SafeFileHandle job, int informationClass, ref JobLimits limits, int length);

        [DllImport("kernel32.dll", SetLastError = true)]
        static extern bool AssignProcessToJobObject(SafeFileHandle job, IntPtr process);
    }
}
