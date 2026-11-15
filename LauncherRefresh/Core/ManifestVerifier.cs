using System;
using System.Security.Cryptography;

namespace RanOnline.LauncherRefresh.Core
{
    internal static class ManifestVerifier
    {
        public static bool Verify(byte[] manifestBytes, byte[] signatureBytes, string publicKeyXml)
        {
            if (manifestBytes == null)
                throw new ArgumentNullException("manifestBytes");
            if (signatureBytes == null)
                throw new ArgumentNullException("signatureBytes");
            if (string.IsNullOrWhiteSpace(publicKeyXml))
                throw new InvalidOperationException("Manifest public key is not configured.");

            CspParameters parameters = new CspParameters(24);
            using (RSACryptoServiceProvider rsa = new RSACryptoServiceProvider(parameters))
            {
                rsa.PersistKeyInCsp = false;
                rsa.FromXmlString(publicKeyXml);
                return rsa.VerifyData(manifestBytes, CryptoConfig.MapNameToOID("SHA256"), signatureBytes);
            }
        }
    }
}
