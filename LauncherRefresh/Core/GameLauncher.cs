using System;
using System.Diagnostics;
using System.IO;

namespace RanOnline.LauncherRefresh.Core
{
    internal static class GameLauncher
    {
        public static string GetGamePath(string gameRoot, LauncherSettings settings)
        {
            return PathGuard.ResolveUnderRoot(gameRoot, settings.GameExecutable);
        }

        public static Process Start(string gameRoot, LauncherSettings settings)
        {
            string executable = GetGamePath(gameRoot, settings);
            PathGuard.EnsureNoReparsePoints(gameRoot, executable);
            if (!File.Exists(executable))
                throw new FileNotFoundException("ไม่พบไฟล์เกม", executable);

            ProcessStartInfo startInfo = new ProcessStartInfo();
            startInfo.FileName = executable;
            if (!string.IsNullOrWhiteSpace(settings.GameArguments))
                startInfo.Arguments = settings.GameArguments;
            startInfo.WorkingDirectory = gameRoot;
            // update.exe carries its own elevation manifest. ShellExecute lets Windows
            // display the trusted UAC consent dialog instead of failing with ERROR_ELEVATION_REQUIRED.
            startInfo.UseShellExecute = true;
            return Process.Start(startInfo);
        }
    }
}
