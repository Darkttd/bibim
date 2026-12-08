using System;
using System.IO;

namespace Bibim.IO
{
    /// <summary>
    /// The asset tools write paths with "/" only. .NET accepts "/" on Windows too, but Path.Combine,
    /// Path.GetDirectoryName and FileSystemWatcher return "\" there, and older recipes contain "\".
    /// Pass such paths through Normalize before they are stored, compared or used as file names.
    /// </summary>
    public static class PathUtility
    {
        public static string Normalize(string path)
        {
            if (string.IsNullOrEmpty(path))
                return path;

            return path.Replace('\\', '/');
        }

        /// <summary>
        /// Returns the path of the existing file that matches the given absolute path ignoring the case
        /// of its file and directory names, or null if there is none. Assets made on Windows refer to
        /// files such as "Name.jpg" that are stored as "Name.JPG", which only Windows finds as is.
        /// An exact match wins; if several entries match only ignoring case, the result is null.
        /// </summary>
        public static string FindFileIgnoreCase(string path)
        {
            if (string.IsNullOrEmpty(path))
                return null;
            if (File.Exists(path))
                return path;

            try
            {
                string directory = FindDirectoryIgnoreCase(Path.GetDirectoryName(path));
                if (directory == null)
                    return null;

                return FindEntryIgnoreCase(Directory.GetFiles(directory), Path.GetFileName(path));
            }
            catch (IOException)
            {
                return null; // A directory was removed while it was being searched.
            }
            catch (UnauthorizedAccessException)
            {
                return null; // A directory on the way cannot be listed.
            }
        }

        private static string FindDirectoryIgnoreCase(string path)
        {
            if (string.IsNullOrEmpty(path))
                return null;
            if (Directory.Exists(path))
                return path;

            string parent = FindDirectoryIgnoreCase(Path.GetDirectoryName(path));
            if (parent == null)
                return null;

            return FindEntryIgnoreCase(Directory.GetDirectories(parent), Path.GetFileName(path));
        }

        private static string FindEntryIgnoreCase(string[] entries, string name)
        {
            if (string.IsNullOrEmpty(name))
                return null;

            string result = null;
            foreach (string item in entries)
            {
                if (string.Equals(Path.GetFileName(item), name, StringComparison.OrdinalIgnoreCase))
                {
                    if (result != null)
                        return null;

                    result = item;
                }
            }

            return result;
        }
    }
}
