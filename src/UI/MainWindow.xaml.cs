using System.Windows;
using AssetInspector.UI.Services;
using AssetInspector.UI.ViewModels;

namespace AssetInspector.UI
{
    public partial class MainWindow : Window
    {
        public MainWindow()
        {
            InitializeComponent();
            DataContext = new MainViewModel(new AssetService());
        }
    }
}