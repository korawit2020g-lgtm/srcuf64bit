using RanOnline.LauncherRefresh.Core;
using System;
using System.ComponentModel;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Input;

namespace RanOnline.LauncherRefresh
{
    public partial class MainWindow : Window
    {
        private readonly string gameRoot;
        private CancellationTokenSource cancellation;
        private LauncherSettings settings;
        private bool busy;
        private bool ready;

        public MainWindow()
        {
            InitializeComponent();
            gameRoot = AppDomain.CurrentDomain.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
        }

        private async void Window_Loaded(object sender, RoutedEventArgs e)
        {
            await PrepareAsync();
        }

        private async Task PrepareAsync()
        {
            if (busy)
                return;

            busy = true;
            ready = false;
            LaunchButton.IsEnabled = false;
            SetActionVisual(ActionVisual.Update);
            cancellation = new CancellationTokenSource();

            try
            {
                settings = LauncherSettings.Load();
                string gamePath = GameLauncher.GetGamePath(gameRoot, settings);
                GamePathText.Text = gamePath;

                if (!settings.PatchingEnabled)
                {
                    ChannelText.Text = "ปิดการอัปเดตไว้ในตัวโปรแกรม";
                    if (!File.Exists(gamePath))
                        throw new FileNotFoundException("ไม่พบ update.exe กรุณาวาง launcher ในโฟลเดอร์เดียวกับ update.exe", gamePath);

                    SetProgress("พร้อมเข้าเกม (โหมดไม่อัปเดต)", 100);
                    AppendLog("[SUCCESS] ตรวจสอบ update.exe ผ่านแล้ว — พร้อมเข้าเกม");
                    ready = true;
                }
                else
                {
                    ChannelText.Text = settings.PatchBaseUri.GetLeftPart(UriPartial.Authority);
                    AppendLog("[INFO] ตรวจสอบ manifest ที่ลงลายเซ็นแล้ว");
                    Progress<PatchProgress> report = new Progress<PatchProgress>(OnPatchProgress);
                    PatchClient client = new PatchClient(settings, gameRoot, report);
                    PatchResult result = await client.UpdateAsync(cancellation.Token);
                    AppendLog(string.Format("[SUCCESS] เวอร์ชัน {0}: อัปเดต {1}/{2} ไฟล์สำเร็จ",
                        result.Version, result.UpdatedFiles, result.ManifestFiles));
                    SetProgress("พร้อมเข้าเกม", 100);
                    ready = true;
                }

                LaunchButton.IsEnabled = true;
                SetActionVisual(ActionVisual.Start);
                if (AutoStartCheck.IsChecked == true)
                    StartGame();
            }
            catch (OperationCanceledException)
            {
                SetProgress("ยกเลิกการตรวจสอบแล้ว", 0);
                AppendLog("[INFO] ยกเลิกโดยผู้ใช้");
                SetActionVisual(ActionVisual.Retry);
            }
            catch (Exception exception)
            {
                SetProgress("ไม่พร้อม: " + exception.Message, 0);
                AppendLog("[ERROR] " + exception.Message);
                SetActionVisual(ActionVisual.Retry);
            }
            finally
            {
                if (cancellation != null)
                {
                    cancellation.Dispose();
                    cancellation = null;
                }
                busy = false;
                LaunchButton.IsEnabled = true;
            }
        }

        private void OnPatchProgress(PatchProgress value)
        {
            SetProgress(value.Message, value.Percent);
            if (value.TotalFiles > 0)
                AppendLog(string.Format("[{0}/{1}] {2}", value.CompletedFiles, value.TotalFiles, value.Message));
        }

        private void SetProgress(string status, double percent)
        {
            UpdateProgress.Value = percent;
            CurrentProgress.Value = percent;
            PercentText.Text = Math.Round(percent).ToString("0") + "%";
            StatusText.Text = status;
        }

        private void AppendLog(string message)
        {
            if (LogText.Text.Length > 0)
                LogText.Text += Environment.NewLine;
            LogText.Text += DateTime.Now.ToString("HH:mm:ss") + "  " + message;
            LogScrollViewer.ScrollToEnd();
        }

        private void StartGame()
        {
            if (!ready || settings == null)
                return;

            try
            {
                GameLauncher.Start(gameRoot, settings);
                Application.Current.Shutdown();
            }
            catch (Exception exception)
            {
                AppendLog("[ERROR] เปิดเกมไม่สำเร็จ: " + exception.Message);
                MessageBox.Show(exception.Message, "เปิดเกมไม่สำเร็จ", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private async void Launch_Click(object sender, RoutedEventArgs e)
        {
            if (ready)
                StartGame();
            else if (!busy)
                await PrepareAsync();
        }

        private void SetActionVisual(ActionVisual visual)
        {
            UpdateButtonImage.Visibility = visual == ActionVisual.Update ? Visibility.Visible : Visibility.Collapsed;
            StartButtonImage.Visibility = visual == ActionVisual.Start ? Visibility.Visible : Visibility.Collapsed;
            RetryButtonImage.Visibility = visual == ActionVisual.Retry ? Visibility.Visible : Visibility.Collapsed;
        }

        private void TitleBar_MouseLeftButtonDown(object sender, MouseButtonEventArgs e)
        {
            if (e.ButtonState == MouseButtonState.Pressed)
                DragMove();
        }

        private void Minimize_Click(object sender, RoutedEventArgs e)
        {
            WindowState = WindowState.Minimized;
        }

        private void Close_Click(object sender, RoutedEventArgs e)
        {
            Close();
        }

        private void Window_Closing(object sender, CancelEventArgs e)
        {
            if (cancellation != null)
                cancellation.Cancel();
        }

        private enum ActionVisual
        {
            Update,
            Start,
            Retry
        }
    }
}
