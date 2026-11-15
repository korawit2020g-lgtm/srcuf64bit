using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace RanOnline.LauncherRefresh.Core
{
    internal sealed class PatchProgress
    {
        public string Message { get; private set; }
        public int CompletedFiles { get; private set; }
        public int TotalFiles { get; private set; }
        public double Percent { get; private set; }

        public PatchProgress(string message, int completedFiles, int totalFiles, double percent)
        {
            Message = message;
            CompletedFiles = completedFiles;
            TotalFiles = totalFiles;
            Percent = percent;
        }
    }

    internal sealed class PatchResult
    {
        public string Version { get; private set; }
        public int UpdatedFiles { get; private set; }
        public int ManifestFiles { get; private set; }

        public PatchResult(string version, int updatedFiles, int manifestFiles)
        {
            Version = version;
            UpdatedFiles = updatedFiles;
            ManifestFiles = manifestFiles;
        }
    }

    internal sealed class PatchClient
    {
        private readonly LauncherSettings settings;
        private readonly string gameRoot;
        private readonly IProgress<PatchProgress> progress;

        public PatchClient(LauncherSettings settings, string gameRoot, IProgress<PatchProgress> progress)
        {
            this.settings = settings;
            this.gameRoot = Path.GetFullPath(gameRoot).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
            this.progress = progress;
        }

        public async Task<PatchResult> UpdateAsync(CancellationToken cancellationToken)
        {
            PathGuard.EnsureNoReparsePoints(gameRoot, gameRoot);
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;

            HttpClientHandler handler = new HttpClientHandler();
            handler.AllowAutoRedirect = false;
            handler.AutomaticDecompression = DecompressionMethods.GZip | DecompressionMethods.Deflate;

            using (handler)
            using (HttpClient client = new HttpClient(handler))
            {
                client.Timeout = settings.RequestTimeout;
                client.DefaultRequestHeaders.UserAgent.ParseAdd("RAN-Launcher/1.0");

                Report("กำลังดาวน์โหลด manifest...", 0, 0, 0);
                byte[] manifestBytes = await DownloadSmallAsync(client,
                    new Uri(settings.PatchBaseUri, settings.ManifestName), settings.MaxManifestBytes, cancellationToken);
                byte[] signatureText = await DownloadSmallAsync(client,
                    new Uri(settings.PatchBaseUri, settings.SignatureName), 64 * 1024, cancellationToken);

                byte[] signature;
                try
                {
                    signature = Convert.FromBase64String(Encoding.ASCII.GetString(signatureText).Trim());
                }
                catch (FormatException exception)
                {
                    throw new InvalidDataException("ไฟล์ลายเซ็นไม่ใช่ Base64 ที่ถูกต้อง", exception);
                }

                if (!ManifestVerifier.Verify(manifestBytes, signature, LauncherTrust.ManifestPublicKeyXml))
                    throw new InvalidDataException("ลายเซ็น manifest ไม่ถูกต้อง การอัปเดตถูกยกเลิก");

                PatchManifest manifest = PatchManifest.Parse(manifestBytes, gameRoot,
                    settings.MaxFileBytes, settings.MaxTotalPatchBytes);
                ValidateProtectedPaths(manifest);

                List<PatchFileEntry> required = new List<PatchFileEntry>();
                int checkedFiles = 0;
                foreach (PatchFileEntry file in manifest.Files)
                {
                    cancellationToken.ThrowIfCancellationRequested();
                    string target = PathGuard.ResolveUnderRoot(gameRoot, file.RelativePath);
                    PathGuard.EnsureNoReparsePoints(gameRoot, target);
                    bool matches = await FileMatchesAsync(target, file, cancellationToken);
                    if (!matches)
                        required.Add(file);
                    checkedFiles++;
                    Report("ตรวจสอบ " + file.RelativePath, checkedFiles, manifest.Files.Count,
                        manifest.Files.Count == 0 ? 100 : (checkedFiles * 100.0 / manifest.Files.Count));
                }

                if (required.Count == 0)
                    return new PatchResult(manifest.Version, 0, manifest.Files.Count);

                string stagingRoot = Path.Combine(gameRoot, ".launcher-staging", Guid.NewGuid().ToString("N"));
                string backupRoot = Path.Combine(gameRoot, ".launcher-backup", DateTime.UtcNow.ToString("yyyyMMddHHmmss", CultureInfo.InvariantCulture) + "-" + Guid.NewGuid().ToString("N"));
                Directory.CreateDirectory(stagingRoot);
                PathGuard.EnsureNoReparsePoints(gameRoot, stagingRoot);

                try
                {
                    int downloaded = 0;
                    foreach (PatchFileEntry file in required)
                    {
                        cancellationToken.ThrowIfCancellationRequested();
                        string staged = PathGuard.ResolveUnderRoot(stagingRoot, file.RelativePath);
                        string stagedDirectory = Path.GetDirectoryName(staged);
                        if (!Directory.Exists(stagedDirectory))
                            Directory.CreateDirectory(stagedDirectory);
                        PathGuard.EnsureNoReparsePoints(gameRoot, stagedDirectory);

                        Report("ดาวน์โหลด " + file.RelativePath, downloaded, required.Count,
                            downloaded * 100.0 / required.Count);
                        await DownloadPatchFileAsync(client, file, staged, cancellationToken);
                        downloaded++;
                        Report("ตรวจสอบแล้ว " + file.RelativePath, downloaded, required.Count,
                            downloaded * 100.0 / required.Count);
                    }

                    InstallStagedFiles(required, stagingRoot, backupRoot);
                    return new PatchResult(manifest.Version, required.Count, manifest.Files.Count);
                }
                finally
                {
                    DeleteDirectoryBestEffort(stagingRoot);
                }
            }
        }

        private void ValidateProtectedPaths(PatchManifest manifest)
        {
            string currentExecutable = Process.GetCurrentProcess().MainModule.FileName;
            string currentConfig = currentExecutable + ".config";
            foreach (PatchFileEntry file in manifest.Files)
            {
                string target = PathGuard.ResolveUnderRoot(gameRoot, file.RelativePath);
                string firstSegment = file.RelativePath.Replace('/', '\\').Split('\\')[0];
                if (string.Equals(target, currentExecutable, StringComparison.OrdinalIgnoreCase) ||
                    string.Equals(target, currentConfig, StringComparison.OrdinalIgnoreCase) ||
                    string.Equals(firstSegment, ".launcher-staging", StringComparison.OrdinalIgnoreCase) ||
                    string.Equals(firstSegment, ".launcher-backup", StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Manifest พยายามแก้ไขไฟล์/พื้นที่สงวนของ launcher: " + file.RelativePath);
            }
        }

        private static async Task<bool> FileMatchesAsync(string path, PatchFileEntry entry, CancellationToken cancellationToken)
        {
            FileInfo info = new FileInfo(path);
            if (!info.Exists || info.Length != entry.Length)
                return false;

            return await Task.Run(delegate
            {
                cancellationToken.ThrowIfCancellationRequested();
                using (FileStream stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read,
                    1024 * 1024, FileOptions.SequentialScan))
                using (SHA256 sha = SHA256.Create())
                {
                    string hash = ToHex(sha.ComputeHash(stream));
                    return string.Equals(hash, entry.Sha256, StringComparison.OrdinalIgnoreCase);
                }
            }, cancellationToken);
        }

        private async Task DownloadPatchFileAsync(HttpClient client, PatchFileEntry entry, string destination,
            CancellationToken cancellationToken)
        {
            Uri uri = BuildFileUri(settings.PatchBaseUri, entry.RelativePath);
            using (HttpRequestMessage request = new HttpRequestMessage(HttpMethod.Get, uri))
            using (HttpResponseMessage response = await client.SendAsync(request,
                HttpCompletionOption.ResponseHeadersRead, cancellationToken))
            {
                EnsureSuccessWithoutRedirect(response, uri);
                if (response.Content.Headers.ContentLength.HasValue &&
                    response.Content.Headers.ContentLength.Value != entry.Length)
                    throw new InvalidDataException("ขนาดไฟล์จากเซิร์ฟเวอร์ไม่ตรง manifest: " + entry.RelativePath);

                using (Stream input = await response.Content.ReadAsStreamAsync())
                using (FileStream output = new FileStream(destination, FileMode.CreateNew, FileAccess.Write,
                    FileShare.None, 1024 * 1024, true))
                using (SHA256 sha = SHA256.Create())
                {
                    byte[] buffer = new byte[1024 * 1024];
                    long total = 0;
                    int read;
                    while ((read = await input.ReadAsync(buffer, 0, buffer.Length, cancellationToken)) > 0)
                    {
                        total += read;
                        if (total > entry.Length || total > settings.MaxFileBytes)
                            throw new InvalidDataException("ไฟล์ดาวน์โหลดมีขนาดเกิน manifest: " + entry.RelativePath);
                        sha.TransformBlock(buffer, 0, read, null, 0);
                        await output.WriteAsync(buffer, 0, read, cancellationToken);
                    }
                    sha.TransformFinalBlock(new byte[0], 0, 0);
                    await output.FlushAsync(cancellationToken);

                    if (total != entry.Length || !string.Equals(ToHex(sha.Hash), entry.Sha256, StringComparison.OrdinalIgnoreCase))
                        throw new InvalidDataException("SHA-256 ของไฟล์ไม่ตรง manifest: " + entry.RelativePath);
                }
            }
        }

        private static async Task<byte[]> DownloadSmallAsync(HttpClient client, Uri uri, long maximumBytes,
            CancellationToken cancellationToken)
        {
            using (HttpRequestMessage request = new HttpRequestMessage(HttpMethod.Get, uri))
            using (HttpResponseMessage response = await client.SendAsync(request,
                HttpCompletionOption.ResponseHeadersRead, cancellationToken))
            {
                EnsureSuccessWithoutRedirect(response, uri);
                if (response.Content.Headers.ContentLength.HasValue && response.Content.Headers.ContentLength.Value > maximumBytes)
                    throw new InvalidDataException("Response exceeds the configured size limit: " + uri);

                using (Stream input = await response.Content.ReadAsStreamAsync())
                using (MemoryStream output = new MemoryStream())
                {
                    byte[] buffer = new byte[64 * 1024];
                    long total = 0;
                    int read;
                    while ((read = await input.ReadAsync(buffer, 0, buffer.Length, cancellationToken)) > 0)
                    {
                        total += read;
                        if (total > maximumBytes)
                            throw new InvalidDataException("Response exceeds the configured size limit: " + uri);
                        output.Write(buffer, 0, read);
                    }
                    return output.ToArray();
                }
            }
        }

        private static void EnsureSuccessWithoutRedirect(HttpResponseMessage response, Uri uri)
        {
            int status = (int)response.StatusCode;
            if (status >= 300 && status < 400)
                throw new HttpRequestException("Redirects are disabled for update downloads: " + uri);
            response.EnsureSuccessStatusCode();
        }

        private static Uri BuildFileUri(Uri baseUri, string relativePath)
        {
            string[] parts = relativePath.Replace('\\', '/').Split('/');
            string escaped = string.Join("/", parts.Select(Uri.EscapeDataString));
            Uri result = new Uri(baseUri, escaped);
            if (!string.Equals(result.Scheme, Uri.UriSchemeHttps, StringComparison.OrdinalIgnoreCase) ||
                !string.Equals(result.Host, baseUri.Host, StringComparison.OrdinalIgnoreCase) || result.Port != baseUri.Port)
                throw new InvalidDataException("Patch URL escaped the configured HTTPS origin.");
            return result;
        }

        private void InstallStagedFiles(IList<PatchFileEntry> files, string stagingRoot, string backupRoot)
        {
            List<AppliedFile> applied = new List<AppliedFile>();
            try
            {
                foreach (PatchFileEntry file in files)
                {
                    string staged = PathGuard.ResolveUnderRoot(stagingRoot, file.RelativePath);
                    string target = PathGuard.ResolveUnderRoot(gameRoot, file.RelativePath);
                    string backup = PathGuard.ResolveUnderRoot(backupRoot, file.RelativePath);
                    string targetDirectory = Path.GetDirectoryName(target);
                    if (!Directory.Exists(targetDirectory))
                        Directory.CreateDirectory(targetDirectory);
                    PathGuard.EnsureNoReparsePoints(gameRoot, targetDirectory);

                    bool existed = File.Exists(target);
                    if (existed)
                    {
                        string backupDirectory = Path.GetDirectoryName(backup);
                        if (!Directory.Exists(backupDirectory))
                            Directory.CreateDirectory(backupDirectory);
                        PathGuard.EnsureNoReparsePoints(gameRoot, backupDirectory);
                        File.Replace(staged, target, backup, true);
                    }
                    else
                    {
                        File.Move(staged, target);
                    }

                    applied.Add(new AppliedFile(target, backup, existed));
                }
            }
            catch
            {
                int i;
                for (i = applied.Count - 1; i >= 0; i--)
                {
                    try
                    {
                        AppliedFile file = applied[i];
                        if (file.HadExisting && File.Exists(file.Backup))
                        {
                            if (File.Exists(file.Target))
                                File.Replace(file.Backup, file.Target, null, true);
                            else
                                File.Move(file.Backup, file.Target);
                        }
                        else if (!file.HadExisting && File.Exists(file.Target))
                        {
                            File.Delete(file.Target);
                        }
                    }
                    catch
                    {
                        // Preserve the original exception. The backup folder is retained for manual recovery.
                    }
                }
                throw;
            }
        }

        private void Report(string message, int completed, int total, double percent)
        {
            if (progress != null)
                progress.Report(new PatchProgress(message, completed, total, Math.Max(0, Math.Min(100, percent))));
        }

        private static string ToHex(byte[] bytes)
        {
            StringBuilder builder = new StringBuilder(bytes.Length * 2);
            int i;
            for (i = 0; i < bytes.Length; i++)
                builder.Append(bytes[i].ToString("X2", CultureInfo.InvariantCulture));
            return builder.ToString();
        }

        private static void DeleteDirectoryBestEffort(string path)
        {
            try
            {
                if (Directory.Exists(path))
                    Directory.Delete(path, true);
            }
            catch
            {
            }
        }

        private sealed class AppliedFile
        {
            public string Target { get; private set; }
            public string Backup { get; private set; }
            public bool HadExisting { get; private set; }

            public AppliedFile(string target, string backup, bool hadExisting)
            {
                Target = target;
                Backup = backup;
                HadExisting = hadExisting;
            }
        }
    }
}
