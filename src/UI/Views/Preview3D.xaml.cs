using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Media3D;
using System.Windows.Threading;
using AssetInspector.UI.ViewModels;
using AssetInspector.UI.Models;

namespace AssetInspector.UI.Views
{
    public partial class Preview3D : UserControl
    {
        private PerspectiveCamera _camera;
        private Model3DGroup _modelGroup;
        private Point _lastMousePosition;
        private bool _isDragging;
        private double _rotationX = 30;
        private double _rotationY = 45;
        private double _zoom = 10;
        private DispatcherTimer _autoRotateTimer;
        private bool _autoRotate = false;

        public Preview3D()
        {
            InitializeComponent();
            InitializeScene();
            
            _autoRotateTimer = new DispatcherTimer();
            _autoRotateTimer.Interval = TimeSpan.FromMilliseconds(50);
            _autoRotateTimer.Tick += OnAutoRotateTick;
            
            Loaded += OnLoaded;
        }

        private void InitializeScene()
        {
            // Kamera
            _camera = Viewport.Camera as PerspectiveCamera;
            if (_camera == null)
            {
                _camera = new PerspectiveCamera
                {
                    Position = new Point3D(5, 3, 8),
                    LookDirection = new Vector3D(-5, -3, -8),
                    UpDirection = new Vector3D(0, 1, 0),
                    FieldOfView = 60,
                    NearPlaneDistance = 0.1,
                    FarPlaneDistance = 100
                };
                Viewport.Camera = _camera;
            }

            // Világítás
            var ambientLight = new AmbientLight(Color.FromRgb(60, 60, 60));
            var directionalLight = new DirectionalLight(Colors.White, new Vector3D(1, -1, -1));
            var backLight = new DirectionalLight(Color.FromRgb(40, 40, 40), new Vector3D(-0.5f, -0.5f, 1));
            
            _modelGroup = new Model3DGroup();
            _modelGroup.Children.Add(ambientLight);
            _modelGroup.Children.Add(directionalLight);
            _modelGroup.Children.Add(backLight);
            
            // Alap rács
            AddGrid();
        }

        private void OnLoaded(object sender, RoutedEventArgs e)
        {
            UpdateCamera();
        }

        public void LoadModel(AssetModel asset)
        {
            ClearModel();
            
            if (asset == null || !asset.IsValid)
                return;

            try
            {
                // Itt valós 3D modell betöltés történne
                // Ez most egy demo kocka
                AddDemoCube();
            }
            catch (Exception ex)
            {
                System.Diagnostics.Debug.WriteLine($"Error loading model: {ex.Message}");
            }
        }

        private void AddDemoCube()
        {
            var mesh = new MeshGeometry3D();
            
            // Kocka vertexek
            var positions = new Point3DCollection();
            positions.Add(new Point3D(-1, -1, -1));
            positions.Add(new Point3D(1, -1, -1));
            positions.Add(new Point3D(1, 1, -1));
            positions.Add(new Point3D(-1, 1, -1));
            positions.Add(new Point3D(-1, -1, 1));
            positions.Add(new Point3D(1, -1, 1));
            positions.Add(new Point3D(1, 1, 1));
            positions.Add(new Point3D(-1, 1, 1));
            mesh.Positions = positions;

            // Indexek
            var indices = new Int32Collection
            {
                0, 2, 1, 0, 3, 2, // Front
                4, 5, 6, 4, 6, 7, // Back
                0, 4, 7, 0, 7, 3, // Left
                1, 2, 6, 1, 6, 5, // Right
                3, 7, 6, 3, 6, 2, // Top
                0, 1, 5, 0, 5, 4  // Bottom
            };
            mesh.TriangleIndices = indices;

            // Normálok
            var normals = new Vector3DCollection();
            for (int i = 0; i < 6; i++)
            {
                Vector3D normal;
                switch (i)
                {
                    case 0: normal = new Vector3D(0, 0, -1); break;
                    case 1: normal = new Vector3D(0, 0, 1); break;
                    case 2: normal = new Vector3D(-1, 0, 0); break;
                    case 3: normal = new Vector3D(1, 0, 0); break;
                    case 4: normal = new Vector3D(0, 1, 0); break;
                    case 5: normal = new Vector3D(0, -1, 0); break;
                    default: normal = new Vector3D(0, 0, 0); break;
                }
                for (int j = 0; j < 4; j++)
                {
                    normals.Add(normal);
                }
            }
            mesh.Normals = normals;

            var material = new DiffuseMaterial(new SolidColorBrush(Color.FromRgb(100, 150, 200)));
            var geometryModel = new GeometryModel3D(mesh, material);
            
            // Élek
            var wireframe = new GeometryModel3D();
            var wireMesh = new MeshGeometry3D();
            // ... wireframe implementáció
            
            _modelGroup.Children.Add(geometryModel);
            
            var visual = new ModelVisual3D();
            visual.Content = _modelGroup;
            Viewport.Children.Add(visual);
        }

        private void AddGrid()
        {
            var gridModel = new GeometryModel3D();
            var gridMesh = new MeshGeometry3D();
            
            // Grid vonalak
            const int gridSize = 10;
            const float spacing = 0.5f;
            
            var positions = new Point3DCollection();
            var indices = new Int32Collection();
            
            int index = 0;
            for (int i = -gridSize; i <= gridSize; i++)
            {
                float pos = i * spacing;
                
                // X irányú vonalak
                positions.Add(new Point3D(-gridSize * spacing, -spacing, pos));
                positions.Add(new Point3D(gridSize * spacing, -spacing, pos));
                indices.Add(index++);
                indices.Add(index++);
                
                // Z irányú vonalak
                positions.Add(new Point3D(pos, -spacing, -gridSize * spacing));
                positions.Add(new Point3D(pos, -spacing, gridSize * spacing));
                indices.Add(index++);
                indices.Add(index++);
            }
            
            gridMesh.Positions = positions;
            gridMesh.TriangleIndices = indices;
            
            var material = new DiffuseMaterial(new SolidColorBrush(Colors.DarkGray));
            gridModel.Material = material;
            gridModel.BackMaterial = material;
            
            _modelGroup.Children.Add(gridModel);
        }

        private void ClearModel()
        {
            // Töröljük a modelleket, de a világítást és a gridet megtartjuk
            var toRemove = new System.Collections.Generic.List<ModelVisual3D>();
            foreach (var child in Viewport.Children)
            {
                if (child is ModelVisual3D visual && visual.Content != null)
                {
                    toRemove.Add(visual);
                }
            }
            
            foreach (var visual in toRemove)
            {
                Viewport.Children.Remove(visual);
            }
            
            // Új modelgroup
            _modelGroup = new Model3DGroup();
            // Világítás újra hozzáadása
            AddGrid();
        }

        private void UpdateCamera()
        {
            if (_camera == null) return;
            
            double radX = _rotationX * Math.PI / 180;
            double radY = _rotationY * Math.PI / 180;
            
            double x = _zoom * Math.Sin(radX) * Math.Cos(radY);
            double y = _zoom * Math.Sin(radY);
            double z = _zoom * Math.Cos(radX) * Math.Cos(radY);
            
            _camera.Position = new Point3D(x, y, z);
            _camera.LookDirection = new Vector3D(-x, -y, -z);
        }

        private void OnAutoRotateTick(object sender, EventArgs e)
        {
            if (_autoRotate)
            {
                _rotationX += 0.5;
                UpdateCamera();
            }
        }

        protected override void OnMouseDown(MouseButtonEventArgs e)
        {
            base.OnMouseDown(e);
            
            if (e.ChangedButton == MouseButton.Left)
            {
                _isDragging = true;
                _lastMousePosition = e.GetPosition(this);
                CaptureMouse();
            }
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            
            if (_isDragging)
            {
                var position = e.GetPosition(this);
                var delta = position - _lastMousePosition;
                
                _rotationX += delta.X * 0.5;
                _rotationY = Math.Max(-89, Math.Min(89, _rotationY - delta.Y * 0.5));
                
                _lastMousePosition = position;
                UpdateCamera();
            }
        }

        protected override void OnMouseUp(MouseButtonEventArgs e)
        {
            base.OnMouseUp(e);
            
            if (e.ChangedButton == MouseButton.Left)
            {
                _isDragging = false;
                ReleaseMouseCapture();
            }
        }

        protected override void OnMouseWheel(MouseWheelEventArgs e)
        {
            base.OnMouseWheel(e);
            
            _zoom = Math.Max(2, Math.Min(20, _zoom - e.Delta * 0.01));
            UpdateCamera();
        }

        public void SetViewMode(string mode)
        {
            // View mode váltás implementáció
        }

        public void ToggleAutoRotate()
        {
            _autoRotate = !_autoRotate;
            if (_autoRotate)
            {
                _autoRotateTimer.Start();
            }
            else
            {
                _autoRotateTimer.Stop();
            }
        }
    }
}