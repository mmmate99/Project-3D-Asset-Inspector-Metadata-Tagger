using System;
using System.Collections.ObjectModel;
using System.ComponentModel;

namespace AssetInspector.UI.Models
{
    public enum AssetType
    {
        Unknown,
        Mesh,
        Texture,
        Animation,
        Material
    }

    public class MetadataModel : INotifyPropertyChanged
    {
        private string _collisionType = "none";
        private string _physicalMaterial = "default";
        private bool _isStatic = true;
        private int _lodLevel = 0;
        private float _mass = 1.0f;
        private string _customProperties = "{}";
        private float _friction = 0.5f;
        private float _restitution = 0.3f;
        private bool _hasCollision = true;

        public string CollisionType
        {
            get => _collisionType;
            set { _collisionType = value; OnPropertyChanged(); }
        }

        public string PhysicalMaterial
        {
            get => _physicalMaterial;
            set { _physicalMaterial = value; OnPropertyChanged(); }
        }

        public bool IsStatic
        {
            get => _isStatic;
            set { _isStatic = value; OnPropertyChanged(); }
        }

        public int LodLevel
        {
            get => _lodLevel;
            set { _lodLevel = value; OnPropertyChanged(); }
        }

        public float Mass
        {
            get => _mass;
            set { _mass = value; OnPropertyChanged(); }
        }

        public string CustomProperties
        {
            get => _customProperties;
            set { _customProperties = value; OnPropertyChanged(); }
        }

        public float Friction
        {
            get => _friction;
            set { _friction = value; OnPropertyChanged(); }
        }

        public float Restitution
        {
            get => _restitution;
            set { _restitution = value; OnPropertyChanged(); }
        }

        public bool HasCollision
        {
            get => _hasCollision;
            set { _hasCollision = value; OnPropertyChanged(); }
        }

        public event PropertyChangedEventHandler PropertyChanged;
        protected virtual void OnPropertyChanged([System.Runtime.CompilerServices.CallerMemberName] string propertyName = null)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }
    }

    public class AssetModel : INotifyPropertyChanged
    {
        private string _id;
        private string _filePath;
        private string _fileName;
        private AssetType _type;
        private string _fileHash;
        private bool _isValid;
        private bool _hasChanges;
        private MetadataModel _metadata = new MetadataModel();

        public string Id
        {
            get => _id;
            set { _id = value; OnPropertyChanged(); }
        }

        public string FilePath
        {
            get => _filePath;
            set { _filePath = value; OnPropertyChanged(); }
        }

        public string FileName
        {
            get => _fileName;
            set { _fileName = value; OnPropertyChanged(); }
        }

        public AssetType Type
        {
            get => _type;
            set { _type = value; OnPropertyChanged(); }
        }

        public string FileHash
        {
            get => _fileHash;
            set { _fileHash = value; OnPropertyChanged(); }
        }

        public bool IsValid
        {
            get => _isValid;
            set { _isValid = value; OnPropertyChanged(); }
        }

        public bool HasChanges
        {
            get => _hasChanges;
            set { _hasChanges = value; OnPropertyChanged(); }
        }

        public MetadataModel Metadata
        {
            get => _metadata;
            set { _metadata = value; OnPropertyChanged(); }
        }

        public ObservableCollection<string> Dependencies { get; } = new ObservableCollection<string>();

        public event PropertyChangedEventHandler PropertyChanged;
        protected virtual void OnPropertyChanged([System.Runtime.CompilerServices.CallerMemberName] string propertyName = null)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }
    }
}