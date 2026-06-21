using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;

namespace AssetInspector.UI.Helpers
{
    public static class DragDropHelper
    {
        public static bool GetIsDragEnabled(DependencyObject obj)
        {
            return (bool)obj.GetValue(IsDragEnabledProperty);
        }

        public static void SetIsDragEnabled(DependencyObject obj, bool value)
        {
            obj.SetValue(IsDragEnabledProperty, value);
        }

        public static readonly DependencyProperty IsDragEnabledProperty =
            DependencyProperty.RegisterAttached("IsDragEnabled", typeof(bool), typeof(DragDropHelper),
                new PropertyMetadata(false, OnIsDragEnabledChanged));

        private static void OnIsDragEnabledChanged(DependencyObject d, DependencyPropertyChangedEventArgs e)
        {
            if (d is ListBox listBox)
            {
                if ((bool)e.NewValue)
                {
                    listBox.PreviewMouseLeftButtonDown += OnListBoxPreviewMouseDown;
                }
                else
                {
                    listBox.PreviewMouseLeftButtonDown -= OnListBoxPreviewMouseDown;
                }
            }
        }

        private static void OnListBoxPreviewMouseDown(object sender, System.Windows.Input.MouseButtonEventArgs e)
        {
            var listBox = sender as ListBox;
            if (listBox == null) return;

            var item = VisualTreeHelperEx.FindParent<ListBoxItem>((DependencyObject)e.OriginalSource);
            if (item != null)
            {
                var asset = listBox.ItemContainerGenerator.ItemFromContainer(item);
                if (asset != null)
                {
                    DragDrop.DoDragDrop(listBox, asset, DragDropEffects.Copy);
                }
            }
        }

        private static class VisualTreeHelperEx
        {
            public static T FindParent<T>(DependencyObject child) where T : DependencyObject
            {
                while (child != null)
                {
                    if (child is T parent)
                        return parent;
                    child = VisualTreeHelper.GetParent(child);
                }
                return null;
            }
        }
    }
}