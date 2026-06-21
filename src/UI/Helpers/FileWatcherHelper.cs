using System;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Threading;

namespace AssetInspector.UI.Helpers
{
    public class FileWatcherHelper : IDisposable
    {
        private FileSystemWatcher _watcher;
        private DispatcherTimer _debounceTimer;
        private string _pendingPath;
        private readonly Dispatcher _dispatcher;

        public event EventHandler<string> FileChanged;

        public FileWatcherHelper()
        {
            _dispatcher = Dispatcher.CurrentDispatcher;
            _debounceTimer = new DispatcherTimer
            {
                Interval = TimeSpan.FromMilliseconds(500)
            };
            _debounceTimer.Tick += OnDebounceTimerTick;
        }

        public void StartWatching(string directory)
        {
            if (_watcher != null)
            {
                StopWatching();
            }

            _watcher = new FileSystemWatcher
            {
                Path = directory,
                IncludeSubdirectories = true,
                Filter = "*.*",
                NotifyFilter = NotifyFilters.FileName | NotifyFilters.LastWrite | NotifyFilters.Size
            };

            _watcher.Changed += OnFileSystemEvent;
            _watcher.Created += OnFileSystemEvent;
            _watcher.Deleted += OnFileSystemEvent;
            _watcher.Renamed += OnFileRenamed;
            _watcher.Error += OnWatcherError;

            _watcher.EnableRaisingEvents = true;
        }

        public void StopWatching()
        {
            if (_watcher != null)
            {
                _watcher.EnableRaisingEvents = false;
                _watcher.Dispose();
                _watcher = null;
            }
            _debounceTimer.Stop();
        }

        private void OnFileSystemEvent(object sender, FileSystemEventArgs e)
        {
            // Szűrés: csak 3D modellek és metaadat fájlok
            string ext = Path.GetExtension(e.FullPath).ToLower();
            if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" || ext == ".meta.json")
            {
                _pendingPath = e.FullPath;
                _debounceTimer.Stop();
                _debounceTimer.Start();
            }
        }

        private void OnFileRenamed(object sender, RenamedEventArgs e)
        {
            _pendingPath = e.FullPath;
            _debounceTimer.Stop();
            _debounceTimer.Start();
        }

        private void OnWatcherError(object sender, ErrorEventArgs e)
        {
            // Hiba kezelés
            System.Diagnostics.Debug.WriteLine($"File watcher error: {e.GetException().Message}");
        }

        private void OnDebounceTimerTick(object sender, EventArgs e)
        {
            _debounceTimer.Stop();
            if (!string.IsNullOrEmpty(_pendingPath))
            {
                FileChanged?.Invoke(this, _pendingPath);
                _pendingPath = null;
            }
        }

        public void Dispose()
        {
            StopWatching();
            _debounceTimer.Stop();
            _debounceTimer = null;
        }
    }
}