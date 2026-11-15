using System;
using System.Collections.Generic;
using System.IO;

namespace RanOnline.LauncherRefresh.Core
{
    internal static class PathGuard
    {
        private static readonly HashSet<string> ReservedNames = new HashSet<string>(StringComparer.OrdinalIgnoreCase)
        {
            "CON", "PRN", "AUX", "NUL",
            "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
            "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
        };

        public static string ResolveUnderRoot(string root, string relativePath)
        {
            if (string.IsNullOrWhiteSpace(root))
                throw new ArgumentException("Root path is empty.", "root");
            if (string.IsNullOrWhiteSpace(relativePath))
                throw new InvalidDataException("Manifest contains an empty path.");

            string normalized = relativePath.Replace('/', '\\').Trim();
            if (Path.IsPathRooted(normalized) || normalized.StartsWith("\\", StringComparison.Ordinal) || normalized.IndexOf(':') >= 0)
                throw new InvalidDataException("Absolute, UNC and drive paths are not allowed: " + relativePath);

            string[] segments = normalized.Split(new[] { '\\' }, StringSplitOptions.None);
            int i;
            for (i = 0; i < segments.Length; i++)
            {
                string segment = segments[i];
                if (segment.Length == 0 || segment == "." || segment == "..")
                    throw new InvalidDataException("Invalid path segment: " + relativePath);
                if (segment.EndsWith(" ", StringComparison.Ordinal) || segment.EndsWith(".", StringComparison.Ordinal))
                    throw new InvalidDataException("Trailing dots/spaces are not allowed: " + relativePath);
                if (segment.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0)
                    throw new InvalidDataException("Invalid filename characters: " + relativePath);

                string deviceName = segment;
                int dot = deviceName.IndexOf('.');
                if (dot >= 0)
                    deviceName = deviceName.Substring(0, dot);
                if (ReservedNames.Contains(deviceName))
                    throw new InvalidDataException("Reserved Windows device name: " + relativePath);
            }

            string rootFull = Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
            string candidate = Path.GetFullPath(Path.Combine(rootFull, normalized));
            string prefix = rootFull + Path.DirectorySeparatorChar;
            if (!candidate.StartsWith(prefix, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Path escapes the game directory: " + relativePath);

            return candidate;
        }

        public static void EnsureNoReparsePoints(string root, string fullPath)
        {
            string rootFull = Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
            string targetFull = Path.GetFullPath(fullPath);
            string prefix = rootFull + Path.DirectorySeparatorChar;
            if (!targetFull.StartsWith(prefix, StringComparison.OrdinalIgnoreCase) &&
                !string.Equals(targetFull, rootFull, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Path is outside the game directory.");

            CheckExistingPath(rootFull);
            string relative = targetFull.Length == rootFull.Length ? "" : targetFull.Substring(prefix.Length);
            string current = rootFull;
            string[] segments = relative.Split(new[] { Path.DirectorySeparatorChar }, StringSplitOptions.RemoveEmptyEntries);
            int i;
            for (i = 0; i < segments.Length; i++)
            {
                current = Path.Combine(current, segments[i]);
                if (Directory.Exists(current) || File.Exists(current))
                    CheckExistingPath(current);
                else
                    break;
            }
        }

        private static void CheckExistingPath(string path)
        {
            FileAttributes attributes = File.GetAttributes(path);
            if ((attributes & FileAttributes.ReparsePoint) != 0)
                throw new InvalidDataException("Reparse points are not allowed in the update path: " + path);
        }
    }
}
