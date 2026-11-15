namespace RanOnline.LauncherRefresh.Core
{
    internal static class LauncherTrust
    {
        // Production setup:
        // 1. Generate the RSA key pair on an offline/admin machine.
        // 2. Keep the private key out of this repository and the patch server.
        // 3. Paste only the public <RSAKeyValue>...</RSAKeyValue> below.
        // Patching refuses to run while this value is empty.
        internal const string ManifestPublicKeyXml = "";
    }
}
