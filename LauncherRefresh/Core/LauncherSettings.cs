using System;
using System.IO;

namespace RanOnline.LauncherRefresh.Core
{
    internal sealed class LauncherSettings
    {
        public bool PatchingEnabled { get; private set; }
        public Uri PatchBaseUri { get; private set; }
        public string ManifestName { get; private set; }
        public string SignatureName { get; private set; }
        public string GameExecutable { get; private set; }
        public string GameArguments { get; private set; }
        public TimeSpan RequestTimeout { get; private set; }
        public long MaxManifestBytes { get; private set; }
        public long MaxFileBytes { get; private set; }
        public long MaxTotalPatchBytes { get; private set; }

        private LauncherSettings()
        {
        }

        public static LauncherSettings Load()
        {
            // These deployment settings are deliberately compiled into the launcher.
            // Rebuild the EXE after changing an endpoint, key, executable, or limit.
            LauncherSettings value = new LauncherSettings();
            value.PatchingEnabled = false;
            value.ManifestName = EnsureLeafName("manifest.xml", "ManifestName");
            value.SignatureName = EnsureLeafName("manifest.xml.sig", "SignatureName");
            value.GameExecutable = EnsureSafeRelativePath("update.exe", "GameExecutable");
            value.GameArguments = string.Empty;
            value.RequestTimeout = TimeSpan.FromSeconds(300);
            value.MaxManifestBytes = 4194304L;
            value.MaxFileBytes = 4294967296L;
            value.MaxTotalPatchBytes = 53687091200L;

            Uri baseUri = new Uri("https://updates.example.invalid/ranpatch/", UriKind.Absolute);

            if (!baseUri.AbsoluteUri.EndsWith("/", StringComparison.Ordinal))
                baseUri = new Uri(baseUri.AbsoluteUri + "/", UriKind.Absolute);
            if (!string.IsNullOrEmpty(baseUri.UserInfo) || !string.IsNullOrEmpty(baseUri.Query) ||
                !string.IsNullOrEmpty(baseUri.Fragment))
                throw new InvalidOperationException("PatchBaseUrl ห้ามมี user-info, query หรือ fragment");
            value.PatchBaseUri = baseUri;

            if (value.PatchingEnabled && string.IsNullOrWhiteSpace(LauncherTrust.ManifestPublicKeyXml))
                throw new InvalidOperationException("ยังไม่ได้ฝัง public key สำหรับตรวจลายเซ็น manifest");

            return value;
        }

        private static string EnsureLeafName(string value, string name)
        {
            if (value.Length == 0 || value != Path.GetFileName(value) || value.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0)
                throw new InvalidOperationException(name + " ต้องเป็นชื่อไฟล์เท่านั้น");
            return value;
        }

        private static string EnsureSafeRelativePath(string value, string name)
        {
            if (value.Length == 0 || Path.IsPathRooted(value) || value.IndexOf(':') >= 0)
                throw new InvalidOperationException(name + " ต้องเป็น relative path");
            return value;
        }
    }
}
