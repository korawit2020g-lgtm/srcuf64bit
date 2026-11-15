using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text.RegularExpressions;
using System.Xml;
using System.Xml.Linq;

namespace RanOnline.LauncherRefresh.Core
{
    internal sealed class PatchFileEntry
    {
        public string RelativePath { get; private set; }
        public long Length { get; private set; }
        public string Sha256 { get; private set; }

        public PatchFileEntry(string relativePath, long length, string sha256)
        {
            RelativePath = relativePath;
            Length = length;
            Sha256 = sha256;
        }
    }

    internal sealed class PatchManifest
    {
        private static readonly Regex Sha256Pattern = new Regex("^[0-9A-Fa-f]{64}$", RegexOptions.CultureInvariant);

        public string Version { get; private set; }
        public IList<PatchFileEntry> Files { get; private set; }

        private PatchManifest()
        {
        }

        public static PatchManifest Parse(byte[] bytes, string gameRoot, long maxFileBytes, long maxTotalBytes)
        {
            if (bytes == null || bytes.Length == 0)
                throw new InvalidDataException("Manifest is empty.");

            XmlReaderSettings settings = new XmlReaderSettings();
            settings.DtdProcessing = DtdProcessing.Prohibit;
            settings.XmlResolver = null;
            settings.MaxCharactersInDocument = bytes.Length + 1L;

            XDocument document;
            using (MemoryStream stream = new MemoryStream(bytes, false))
            using (XmlReader reader = XmlReader.Create(stream, settings))
                document = XDocument.Load(reader, LoadOptions.None);

            XElement root = document.Root;
            if (root == null || root.Name != "PatchManifest")
                throw new InvalidDataException("Manifest root must be PatchManifest.");

            XAttribute versionAttribute = root.Attribute("Version");
            string version = versionAttribute == null ? "" : versionAttribute.Value.Trim();
            if (version.Length == 0 || version.Length > 64)
                throw new InvalidDataException("Manifest version is missing or too long.");

            List<PatchFileEntry> files = new List<PatchFileEntry>();
            HashSet<string> unique = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            long totalBytes = 0;

            foreach (XElement element in root.Elements())
            {
                if (element.Name != "File")
                    throw new InvalidDataException("Unknown manifest element: " + element.Name);
                if (files.Count >= 100000)
                    throw new InvalidDataException("Manifest contains too many files.");

                string relativePath = ReadAttribute(element, "Path").Replace('/', '\\');
                string sha256 = ReadAttribute(element, "Sha256").ToUpperInvariant();
                long length;
                if (!long.TryParse(ReadAttribute(element, "Length"), NumberStyles.None,
                    CultureInfo.InvariantCulture, out length) || length < 0 || length > maxFileBytes)
                    throw new InvalidDataException("Invalid file length for " + relativePath);
                if (!Sha256Pattern.IsMatch(sha256))
                    throw new InvalidDataException("Invalid SHA-256 for " + relativePath);

                PathGuard.ResolveUnderRoot(gameRoot, relativePath);
                if (!unique.Add(relativePath))
                    throw new InvalidDataException("Duplicate manifest path: " + relativePath);
                if (long.MaxValue - totalBytes < length || (totalBytes += length) > maxTotalBytes)
                    throw new InvalidDataException("Manifest exceeds the total patch size limit.");

                files.Add(new PatchFileEntry(relativePath, length, sha256));
            }

            PatchManifest result = new PatchManifest();
            result.Version = version;
            result.Files = files.AsReadOnly();
            return result;
        }

        private static string ReadAttribute(XElement element, string name)
        {
            XAttribute attribute = element.Attribute(name);
            if (attribute == null || string.IsNullOrWhiteSpace(attribute.Value))
                throw new InvalidDataException("File entry is missing " + name + ".");
            return attribute.Value.Trim();
        }
    }
}
