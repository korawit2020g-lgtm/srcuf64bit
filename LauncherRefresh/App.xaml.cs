using System;
using System.Threading;
using System.Windows;

namespace RanOnline.LauncherRefresh
{
    public partial class App : Application
    {
        private Mutex singleInstanceMutex;
        private bool ownsSingleInstanceMutex;

        protected override void OnStartup(StartupEventArgs e)
        {
            bool createdNew;
            singleInstanceMutex = new Mutex(true, "Local\\RAN-Launcher-Refresh-5D66E5A5", out createdNew);
            if (!createdNew)
            {
                MessageBox.Show("ตัวเข้าเกมกำลังทำงานอยู่แล้ว", "RAN Launcher",
                    MessageBoxButton.OK, MessageBoxImage.Information);
                Shutdown();
                return;
            }
            ownsSingleInstanceMutex = true;

            base.OnStartup(e);
            MainWindow window = new MainWindow();
            MainWindow = window;
            window.Show();
        }

        protected override void OnExit(ExitEventArgs e)
        {
            if (singleInstanceMutex != null)
            {
                if (ownsSingleInstanceMutex)
                    singleInstanceMutex.ReleaseMutex();
                singleInstanceMutex.Dispose();
            }

            base.OnExit(e);
        }
    }
}
