using System;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Linq;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Input;
using AssetInspector.UI.Models;
using AssetInspector.UI.Services;
using System.Collections.Generic;

namespace AssetInspector.UI.ViewModels
{
    public class MainViewModel : INotifyPropertyChanged
    {
        private readonly IAssetService _assetService;
        private AssetModel _selectedAsset;
        private string _statusMessage;
        private bool _isLoading;
        private int _totalAssets;
        private int _modifiedAssets;

        public ObservableCollection<AssetModel> Assets { get; } = new ObservableCollection<AssetModel>();
        public ObservableCollection<string> LogMessages { get; } = new ObservableCollection<string>();

        public AssetModel SelectedAsset
        {
            get => _selectedAsset;
            set
            {
                _selectedAsset = value;
                OnPropertyChanged();
                LoadMetadataCommand.Execute(null);
            }
        }

        public string StatusMessage
        {
            get => _statusMessage;
            set { _statusMessage = value; OnPropertyChanged(); }
        }

        public bool IsLoading
        {
            get => _isLoading;
            set { _isLoading = value; OnPropertyChanged(); }
        }

        public int TotalAssets
        {
            get => _totalAssets;
            set { _totalAssets = value; OnPropertyChanged(); }
        }

        public int ModifiedAssets
        {
            get => _modifiedAssets;
            set { _modifiedAssets = value; OnPropertyChanged(); }
        }

        // Parancsok
        public ICommand LoadAssetCommand { get; }
        public ICommand SaveMetadataCommand { get; }
        public ICommand ExportAssetCommand { get; }
        public ICommand ExportAllCommand { get; }
        public ICommand RefreshCommand { get; }
        public ICommand LoadMetadataCommand { get; }
        

        public ICommand ExitCommand { get; }
        public List<string> CollisionTypes { get; } = new List<string> { "none", "box", "sphere", "capsule", "mesh" };
        public List<string> MaterialTypes { get; } = new List<string> { "default", "wood", "metal", "stone", "glass", "plastic", "rubber" };

        public MainViewModel(IAssetService assetService)
        {
            _assetService = assetService;

            LoadAssetCommand = new RelayCommand(async _ => await LoadAssetFromFileAsync());
            SaveMetadataCommand = new RelayCommand(async _ => await SaveMetadataAsync(), _ => SelectedAsset != null);
            ExportAssetCommand = new RelayCommand(async _ => await ExportAssetAsync(), _ => SelectedAsset != null);
            ExportAllCommand = new RelayCommand(async _ => await ExportAllAsync());
            RefreshCommand = new RelayCommand(async _ => await RefreshAsync());
            LoadMetadataCommand = new RelayCommand(_ => LoadMetadata());
            ExitCommand = new RelayCommand(_ => Application.Current.Shutdown());

            // Auto-refresh timer
            var timer = new System.Timers.Timer(5000);
            timer.Elapsed += async (s, e) => await CheckChangesAsync();
            timer.Start();

            LoadAssetCommand.Execute(null);
        }

        private async Task LoadAssetFromFileAsync()
        {
            var dialog = new Microsoft.Win32.OpenFileDialog
            {
                Title = "Load 3D Asset",
                Filter = "3D Models|*.obj;*.fbx;*.gltf;*.glb|OBJ Files|*.obj|All Files|*.*",
                InitialDirectory = System.IO.Path.Combine(
                    System.IO.Path.GetDirectoryName(
                        System.Reflection.Assembly.GetExecutingAssembly().Location),
                    "assets", "models")
            };

            if (dialog.ShowDialog() == true)
            {
                IsLoading = true;
                StatusMessage = $"Loading {System.IO.Path.GetFileName(dialog.FileName)}...";

                try
                {
                    var asset = await _assetService.LoadAssetAsync(dialog.FileName);
                    if (asset != null && !Assets.Any(a => a.FilePath == asset.FilePath))
                    {
                        Assets.Add(asset);
                        SelectedAsset = asset;
                        TotalAssets = Assets.Count;
                        StatusMessage = $"Loaded {asset.FileName}";
                        LogMessages.Add($"[INFO] {DateTime.Now}: Loaded {asset.FileName}");
                    }
                }
                catch (Exception ex)
                {
                    StatusMessage = $"Error: {ex.Message}";
                    LogMessages.Add($"[ERROR] {DateTime.Now}: {ex.Message}");
                }
                finally
                {
                    IsLoading = false;
                }
            }
        }

        private async Task LoadAssetAsync()
        {
            IsLoading = true;
            StatusMessage = "Loading assets...";

            try
            {
                Assets.Clear();
                var assets = await _assetService.GetAllAssetsAsync();
                foreach (var asset in assets)
                {
                    Assets.Add(asset);
                }

                TotalAssets = _assetService.GetTotalAssetCount();
                ModifiedAssets = _assetService.GetModifiedAssetCount();
                StatusMessage = $"Loaded {Assets.Count} assets";
            }
            catch (Exception ex)
            {
                StatusMessage = $"Error: {ex.Message}";
                LogMessages.Add($"[ERROR] {DateTime.Now}: {ex.Message}");
            }
            finally
            {
                IsLoading = false;
            }
        }

        private void LoadMetadata()
        {
            if (SelectedAsset == null) return;

            try
            {
                // Metadata már betöltésre került az asset betöltésekor
                OnPropertyChanged(nameof(SelectedAsset));
            }
            catch (Exception ex)
            {
                StatusMessage = $"Error loading metadata: {ex.Message}";
            }
        }

        private async Task SaveMetadataAsync()
        {
            if (SelectedAsset == null) return;

            IsLoading = true;
            StatusMessage = "Saving metadata...";

            try
            {
                var success = await _assetService.SaveMetadataAsync(
                    SelectedAsset.Id,
                    SelectedAsset.Metadata
                );

                if (success)
                {
                    SelectedAsset.HasChanges = false;
                    StatusMessage = "Metadata saved successfully";
                    LogMessages.Add($"[INFO] {DateTime.Now}: Metadata saved for {SelectedAsset.FileName}");
                }
                else
                {
                    StatusMessage = "Failed to save metadata";
                }
            }
            catch (Exception ex)
            {
                StatusMessage = $"Error: {ex.Message}";
                LogMessages.Add($"[ERROR] {DateTime.Now}: {ex.Message}");
            }
            finally
            {
                IsLoading = false;
            }
        }

        private async Task ExportAssetAsync()
        {
            if (SelectedAsset == null) return;

            IsLoading = true;
            StatusMessage = "Exporting asset...";

            try
            {
                var result = await _assetService.ExportAssetAsync(SelectedAsset.Id);

                if (result.Success)
                {
                    StatusMessage = $"Asset exported to {result.OutputPath}";
                    LogMessages.Add($"[INFO] {DateTime.Now}: Exported {SelectedAsset.FileName} to {result.OutputPath}");
                }
                else
                {
                    StatusMessage = $"Export failed: {result.ErrorMessage}";
                    LogMessages.Add($"[ERROR] {DateTime.Now}: {result.ErrorMessage}");
                }
            }
            catch (Exception ex)
            {
                StatusMessage = $"Error: {ex.Message}";
                LogMessages.Add($"[ERROR] {DateTime.Now}: {ex.Message}");
            }
            finally
            {
                IsLoading = false;
            }
        }

        private async Task ExportAllAsync()
        {
            IsLoading = true;
            StatusMessage = "Exporting all assets...";

            try
            {
                var results = await _assetService.ExportAllAssetsAsync();
                var successCount = results.Count(r => r.Success);
                StatusMessage = $"Exported {successCount}/{results.Count} assets";
                LogMessages.Add($"[INFO] {DateTime.Now}: Exported {successCount}/{results.Count} assets");
            }
            catch (Exception ex)
            {
                StatusMessage = $"Error: {ex.Message}";
                LogMessages.Add($"[ERROR] {DateTime.Now}: {ex.Message}");
            }
            finally
            {
                IsLoading = false;
            }
        }

        private async Task RefreshAsync()
        {
            await LoadAssetAsync();
        }

        private async Task CheckChangesAsync()
        {
            try
            {
                var changedAssets = await _assetService.GetChangedAssetsAsync();
                ModifiedAssets = _assetService.GetModifiedAssetCount();

                // Frissítsük a változott asset-ek státuszát
                foreach (var asset in Assets)
                {
                    asset.HasChanges = changedAssets.Contains(asset.Id);
                }
            }
            catch (Exception ex)
            {
                // Log but don't disrupt UI
                System.Diagnostics.Debug.WriteLine($"Error checking changes: {ex.Message}");
            }
        }

        public event PropertyChangedEventHandler PropertyChanged;
        protected virtual void OnPropertyChanged([System.Runtime.CompilerServices.CallerMemberName] string propertyName = null)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }
    }

    // RelayCommand implementáció
    public class RelayCommand : ICommand
    {
        private readonly Action<object> _execute;
        private readonly Func<object, bool> _canExecute;

        

        public RelayCommand(Action<object> execute, Func<object, bool> canExecute = null)
        {
            _execute = execute ?? throw new ArgumentNullException(nameof(execute));
            _canExecute = canExecute;
        }

        public event EventHandler CanExecuteChanged
        {
            add { CommandManager.RequerySuggested += value; }
            remove { CommandManager.RequerySuggested -= value; }
        }

        public bool CanExecute(object parameter) => _canExecute?.Invoke(parameter) ?? true;

        public void Execute(object parameter) => _execute(parameter);
    }
}