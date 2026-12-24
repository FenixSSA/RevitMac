using System;
using System.Drawing;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

sealed class RenderCheck : Form
{
    readonly WebView2 view = new WebView2();
    readonly string browserFolder;
    readonly string profile;
    readonly string output;
    int status = 1;

    RenderCheck(string browserFolder, string profile, string output)
    {
        this.browserFolder = browserFolder;
        this.profile = profile;
        this.output = output;
        Text = "RevitMac WebView2 Test";
        ClientSize = new Size(300, 150);
        ShowInTaskbar = false;
        view.Dock = DockStyle.Fill;
        Controls.Add(view);
        Shown += async (sender, args) => await TestAsync();
    }

    protected override bool ShowWithoutActivation { get { return true; } }

    async Task TestAsync()
    {
        using (var timeout = new Timer())
        {
            timeout.Interval = 18000;
            timeout.Tick += (sender, args) => { Console.Error.WriteLine("WebView2 timed out."); Close(); };
            timeout.Start();
            try
            {
                var env = await CoreWebView2Environment.CreateAsync(
                    browserFolder == "-" ? null : browserFolder, profile);
                Console.WriteLine("WebView2 version " + env.BrowserVersionString);
                await view.EnsureCoreWebView2Async(env);

                var rendered = new TaskCompletionSource<CoreWebView2NavigationCompletedEventArgs>();
                view.CoreWebView2.NavigationCompleted += (sender, args) => rendered.TrySetResult(args);
                view.NavigateToString("<!doctype html><body style='margin:0;background:#2b64db;color:white'>RevitMac Render Check</body>");
                var result = await rendered.Task;
                Console.WriteLine("Navigation success " + result.IsSuccess + " status " + result.WebErrorStatus);
                Console.WriteLine("DOM " + await view.ExecuteScriptAsync("document.body.textContent"));
                using (var file = File.Create(output))
                    await view.CoreWebView2.CapturePreviewAsync(CoreWebView2CapturePreviewImageFormat.Png, file);
                status = result.IsSuccess ? 0 : 2;
            }
            catch (Exception error)
            {
                Console.Error.WriteLine(error);
            }
            Close();
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        if (args.Length != 3) return 64;
        using (var window = new RenderCheck(args[0], args[1], args[2]))
        {
            Application.Run(window);
            return window.status;
        }
    }
}
