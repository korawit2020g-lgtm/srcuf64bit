using RanOnline.LauncherRefresh.Core;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Xml;
using System.Xml.Linq;

namespace RanOnline.LauncherRefresh.PatchManifestTool
{
    internal static class Program
    {
        private static int Main(string[] args)
        {
            try
            {
                if (args.Length == 3 && string.Equals(args[0], "keygen", StringComparison.OrdinalIgnoreCase))
                {
                    GenerateKeys(args[1], args[2]);
                    return 0;
                }

                if (args.Length == 7 && string.Equals(args[0], "build", StringComparison.OrdinalIgnoreCase))
                {
                    Build(args[1], args[2], args[3], args[4], args[5], args[6]);
                    return 0;
                }

                if (args.Length == 5 && string.Equals(args[0], "verify", StringComparison.OrdinalIgnoreCase))
                {
                    Verify(args[1], args[2], args[3], args[4]);
                    return 0;
                }

                Usage();
                return 2;
            }
            catch (Exception exception)
            {
                Console.Error.WriteLine("ERROR: " + exception.Message);
                return 1;
            }
        }

        private static void GenerateKeys(string publicPath, string privatePath)
        {
            EnsureNewOutput(publicPath);
            EnsureNewOutput(privatePath);

            CspParameters parameters = new CspParameters(24);
            using (RSACryptoServiceProvider rsa = new RSACryptoServiceProvider(3072, parameters))
            {
                rsa.PersistKeyInCsp = false;
                WriteNewText(publicPath, rsa.ToXmlString(false));
                WriteNewText(privatePath, rsa.ToXmlString(true));
            }

            Console.WriteLine("Created public key:  " + Path.GetFullPath(publicPath));
            Console.WriteLine("Created private key: " + Path.GetFullPath(privatePath));
            Console.WriteLine("Keep the private key offline. Never upload it to the patch server.");
        }

        private static void Build(string clientRoot, string fileListPath, string privateKeyPath,
            string manifestPath, string signaturePath, string version)
        {
            clientRoot = Path.GetFullPath(clientRoot);
            if (!Directory.Exists(clientRoot))
                throw new DirectoryNotFoundException(clientRoot);
            if (string.IsNullOrWhiteSpace(version) || version.Length > 64)
                throw new InvalidDataException("Version is empty or too long.");
            EnsureNewOutput(manifestPath);
            EnsureNewOutput(signaturePath);

            string[] requested = File.ReadAllLines(fileListPath, Encoding.UTF8);
            SortedDictionary<string, string> paths = new SortedDictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (string raw in requested)
            {
                string relative = raw.Trim();
                if (relative.Length == 0 || relative.StartsWith("#", StringComparison.Ordinal))
                    continue;
                relative = relative.Replace('/', '\\');
                string full = PathGuard.ResolveUnderRoot(clientRoot, relative);
                PathGuard.EnsureNoReparsePoints(clientRoot, full);
                if (!File.Exists(full))
                    throw new FileNotFoundException("File list entry does not exist.", full);
                if (paths.ContainsKey(relative))
                    throw new InvalidDataException("Duplicate file list entry: " + relative);
                paths.Add(relative, full);
            }
            if (paths.Count == 0)
                throw new InvalidDataException("File list is empty.");

            XElement root = new XElement("PatchManifest", new XAttribute("Version", version));
            foreach (KeyValuePair<string, string> path in paths)
            {
                FileInfo info = new FileInfo(path.Value);
                root.Add(new XElement("File",
                    new XAttribute("Path", path.Key.Replace('\\', '/')),
                    new XAttribute("Length", info.Length.ToString(CultureInfo.InvariantCulture)),
                    new XAttribute("Sha256", HashFile(path.Value))));
            }

            byte[] manifest = Serialize(new XDocument(root));
            string privateKey = File.ReadAllText(privateKeyPath, Encoding.UTF8);
            byte[] signature;
            CspParameters parameters = new CspParameters(24);
            using (RSACryptoServiceProvider rsa = new RSACryptoServiceProvider(parameters))
            {
                rsa.PersistKeyInCsp = false;
                rsa.FromXmlString(privateKey);
                if (rsa.PublicOnly)
                    throw new InvalidDataException("The signing key does not contain a private key.");
                signature = rsa.SignData(manifest, CryptoConfig.MapNameToOID("SHA256"));
            }

            WriteNewBytes(manifestPath, manifest);
            WriteNewText(signaturePath, Convert.ToBase64String(signature));
            Console.WriteLine("Signed " + paths.Count + " files as version " + version + ".");
        }

        private static void Verify(string manifestPath, string signaturePath, string publicKeyPath, string clientRoot)
        {
            byte[] manifestBytes = File.ReadAllBytes(manifestPath);
            byte[] signature = Convert.FromBase64String(File.ReadAllText(signaturePath, Encoding.ASCII).Trim());
            string publicKey = File.ReadAllText(publicKeyPath, Encoding.UTF8);
            if (!ManifestVerifier.Verify(manifestBytes, signature, publicKey))
                throw new InvalidDataException("Manifest signature is invalid.");

            PatchManifest manifest = PatchManifest.Parse(manifestBytes, clientRoot,
                64L * 1024 * 1024 * 1024, 1024L * 1024 * 1024 * 1024);
            foreach (PatchFileEntry entry in manifest.Files)
            {
                string full = PathGuard.ResolveUnderRoot(clientRoot, entry.RelativePath);
                FileInfo info = new FileInfo(full);
                if (!info.Exists || info.Length != entry.Length ||
                    !string.Equals(HashFile(full), entry.Sha256, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Client file does not match manifest: " + entry.RelativePath);
            }

            Console.WriteLine("Verified version " + manifest.Version + " with " + manifest.Files.Count + " files.");
        }

        private static string HashFile(string path)
        {
            using (FileStream stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read,
                1024 * 1024, FileOptions.SequentialScan))
            using (SHA256 sha = SHA256.Create())
            {
                return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "");
            }
        }

        private static byte[] Serialize(XDocument document)
        {
            UTF8Encoding utf8 = new UTF8Encoding(false);
            using (MemoryStream stream = new MemoryStream())
            {
                XmlWriterSettings settings = new XmlWriterSettings();
                settings.Encoding = utf8;
                settings.Indent = true;
                settings.NewLineChars = "\n";
                settings.NewLineHandling = NewLineHandling.Replace;
                using (XmlWriter writer = XmlWriter.Create(stream, settings))
                    document.Save(writer);
                return stream.ToArray();
            }
        }

        private static void EnsureNewOutput(string path)
        {
            if (File.Exists(path) || Directory.Exists(path))
                throw new IOException("Refusing to overwrite existing output: " + path);
            string directory = Path.GetDirectoryName(Path.GetFullPath(path));
            if (!Directory.Exists(directory))
                Directory.CreateDirectory(directory);
        }

        private static void WriteNewText(string path, string content)
        {
            WriteNewBytes(path, new UTF8Encoding(false).GetBytes(content));
        }

        private static void WriteNewBytes(string path, byte[] content)
        {
            using (FileStream stream = new FileStream(path, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                stream.Write(content, 0, content.Length);
        }

        private static void Usage()
        {
            Console.WriteLine("PatchManifestTool keygen PUBLIC.xml PRIVATE.xml");
            Console.WriteLine("PatchManifestTool build CLIENT_ROOT FILE_LIST.txt PRIVATE.xml MANIFEST.xml SIGNATURE.sig VERSION");
            Console.WriteLine("PatchManifestTool verify MANIFEST.xml SIGNATURE.sig PUBLIC.xml CLIENT_ROOT");
        }
    }
}
