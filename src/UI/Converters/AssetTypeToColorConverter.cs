using System;
using System.Globalization;
using System.Windows.Data;
using System.Windows.Media;
using System.Windows;

namespace AssetInspector.UI.Converters
{
    public class AssetTypeToColorConverter : IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        {
            if (value is Models.AssetType type)
            {
                switch (type)
                {
                    case Models.AssetType.Mesh: return new SolidColorBrush(Color.FromRgb(0x42, 0xA5, 0xF5)); // Kék
                    case Models.AssetType.Texture: return new SolidColorBrush(Color.FromRgb(0x66, 0xBB, 0x6A)); // Zöld
                    case Models.AssetType.Animation: return new SolidColorBrush(Color.FromRgb(0xFF, 0xA7, 0x26)); // Narancs
                    case Models.AssetType.Material: return new SolidColorBrush(Color.FromRgb(0xAB, 0x47, 0xBC)); // Lila
                    default: return new SolidColorBrush(Color.FromRgb(0x78, 0x90, 0x9C)); // Szürke
                }
            }
            return new SolidColorBrush(Color.FromRgb(0x78, 0x90, 0x9C));
        }

        public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        {
            throw new NotImplementedException();
        }
    }

    public class StringToVisibilityConverter : IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        {
            return string.IsNullOrEmpty(value as string) ? Visibility.Visible : Visibility.Collapsed;
        }

        public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        {
            throw new NotImplementedException();
        }
    }

    public class NullToInverseVisibilityConverter : IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        {
            return value == null ? Visibility.Collapsed : Visibility.Visible;
        }

        public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        {
            throw new NotImplementedException();
        }
    }
}