using RanOnline.LauncherRefresh.Core;
using System;
using System.IO;
using System.Security.Cryptography;
using System.Text;

namespace RanOnline.LauncherRefresh.SecurityTests
{
    internal static class Program
    {
        private static int passed;

        private static int Main()
        {
            string root = Path.Combine(Path.GetTempPath(), "LauncherRefreshTests-" + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(root);
            try
            {
                Equal(Path.Combine(root, "Data", "client.bin"),
                    PathGuard.ResolveUnderRoot(root, @"Data\client.bin"), "valid child path");

                RejectPath(root, @"..\outside.exe");
                RejectPath(root, @"Data\..\outside.exe");
                RejectPath(root, @"C:\Windows\system32\evil.dll");
                RejectPath(root, @"\\server\share\evil.dll");
                RejectPath(root, @"Data\file.txt:payload");
                RejectPath(root, @"Data\CON.txt");
                RejectPath(root, @"Data\file.");
                RejectPath(root, @"Data\\file.bin");

                byte[] valid = Utf8("<PatchManifest Version=\"7\"><File Path=\"Data/client.bin\" Length=\"3\" Sha256=\"" +
                    new string('A', 64) + "\" /></PatchManifest>");
                PatchManifest parsed = PatchManifest.Parse(valid, root, 100, 100);
                Equal("7", parsed.Version, "manifest version");
                Equal(1, parsed.Files.Count, "manifest file count");

                RejectManifest(root, "<PatchManifest Version=\"1\"><File Path=\"../evil.exe\" Length=\"1\" Sha256=\"" +
                    new string('A', 64) + "\" /></PatchManifest>");
                RejectManifest(root, "<PatchManifest Version=\"1\"><File Path=\"A.bin\" Length=\"1\" Sha256=\"" +
                    new string('A', 64) + "\" /><File Path=\"a.bin\" Length=\"1\" Sha256=\"" +
                    new string('B', 64) + "\" /></PatchManifest>");
                RejectManifest(root, "<PatchManifest Version=\"1\"><Delete Path=\"Data/a.bin\" /></PatchManifest>");
                RejectManifest(root, "<!DOCTYPE x [<!ENTITY y SYSTEM \"file:///c:/windows/win.ini\">]><PatchManifest Version=\"1\"></PatchManifest>");

                TestSignature(valid);

                Console.WriteLine("PASS: " + passed + " security checks");
                return 0;
            }
            catch (Exception exception)
            {
                Console.Error.WriteLine("FAIL: " + exception);
                return 1;
            }
            finally
            {
                try { Directory.Delete(root, true); } catch { }
            }
        }

        private static void TestSignature(byte[] manifest)
        {
            CspParameters parameters = new CspParameters(24);
            using (RSACryptoServiceProvider rsa = new RSACryptoServiceProvider(2048, parameters))
            {
                rsa.PersistKeyInCsp = false;
                byte[] signature = rsa.SignData(manifest, CryptoConfig.MapNameToOID("SHA256"));
                True(ManifestVerifier.Verify(manifest, signature, rsa.ToXmlString(false)), "valid RSA-SHA256 signature");
                manifest[manifest.Length - 2] ^= 1;
                True(!ManifestVerifier.Verify(manifest, signature, rsa.ToXmlString(false)), "tampered manifest rejected");
            }
        }

        private static void RejectPath(string root, string path)
        {
            bool rejected = false;
            try { PathGuard.ResolveUnderRoot(root, path); }
            catch (InvalidDataException) { rejected = true; }
            True(rejected, "reject path " + path);
        }

        private static void RejectManifest(string root, string xml)
        {
            bool rejected = false;
            try { PatchManifest.Parse(Utf8(xml), root, 100, 100); }
            catch (Exception exception)
            {
                if (exception is InvalidDataException || exception is System.Xml.XmlException)
                    rejected = true;
                else
                    throw;
            }
            True(rejected, "reject malicious manifest");
        }

        private static byte[] Utf8(string value)
        {
            return new UTF8Encoding(false).GetBytes(value);
        }

        private static void Equal(object expected, object actual, string name)
        {
            True(object.Equals(expected, actual), name + " (expected " + expected + ", got " + actual + ")");
        }

        private static void True(bool condition, string name)
        {
            if (!condition)
                throw new InvalidOperationException(name);
            passed++;
        }
    }
}
