using System;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Media3D;
using lab6.Core;
using lab6.Core.Primitives;
using lab6.scene;

namespace lab6
{
    public partial class MainWindow : Window
    {
        private Polyhedron _originalPoly;
        private Matrix4x4 _modelMatrix = Matrix4x4.Identity;

        private Renderer _renderer;
        private int _renderMode = 1;
        private int _lightingModel = 0; // 0 = Гуро, 1 = Фонг
        private double _cameraOrbitAngle = 0;
        private bool _isSurface = false;


        public MainWindow()
        {
            InitializeComponent();
            _originalPoly = PolyhedronFactory.CreateCube();
            UpdateStats();

            this.Loaded += MainWindow_Loaded;
        }

        private void MainWindow_Loaded(object sender, RoutedEventArgs e)
        {
            Dispatcher.InvokeAsync(() =>
            {
                int w = (int)RenderImage.ActualWidth;
                int h = (int)RenderImage.ActualHeight;

                if (w <= 0 || h <= 0)
                {
                    w = 600;
                    h = 600;
                }

                _renderer = new Renderer(w, h);
                Render();
            });
        }

        private void ShapeSelector_Changed(object sender, SelectionChangedEventArgs e)
        {
            if (!IsLoaded) return;
            switch (ShapeSelector.SelectedIndex)
            {
                case 0: _originalPoly = PolyhedronFactory.CreateTetrahedron(); break;
                case 1: _originalPoly = PolyhedronFactory.CreateCube(); break;
                case 2: _originalPoly = PolyhedronFactory.CreateOctahedron(); break;
                case 3: _originalPoly = PolyhedronFactory.CreateIcosahedron(); break;
                case 4: _originalPoly = PolyhedronFactory.CreateDodecahedron(); break;
            }
            _modelMatrix = Matrix4x4.Identity;


            UpdateStats();
            _isSurface = false;

            Render();
        }

        private void ApplyTranslate_Click(object sender, RoutedEventArgs e)
        {
            double dx = ReadDouble(TxBox, 0), dy = ReadDouble(TyBox, 0), dz = ReadDouble(TzBox, 0);
            _modelMatrix = _modelMatrix * Matrix4x4.Translate(dx, dy, dz);
            Render();
        }

        private void ApplyScale_Click(object sender, RoutedEventArgs e)
        {
            double k = ReadDouble(ScaleBox, 1);
            if (Math.Abs(k) < 1e-6) return;

            var center = new lab6.Core.Point(0, 0, 0);
            foreach (var v in _originalPoly.Vertices) center = new lab6.Core.Point(center.X + v.X, center.Y + v.Y, center.Z + v.Z);
            center = new lab6.Core.Point(center.X / _originalPoly.Vertices.Count, center.Y / _originalPoly.Vertices.Count, center.Z / _originalPoly.Vertices.Count);
            center = center.Transform(_modelMatrix);

            var m = Matrix4x4.Translate(-center.X, -center.Y, -center.Z)
                  * Matrix4x4.Scale(k, k, k)
                  * Matrix4x4.Translate(center.X, center.Y, center.Z);

            _modelMatrix = _modelMatrix * m;
            Render();
        }

        private void ApplyAxisRotation_Click(object sender, RoutedEventArgs e)
        {
            double rad = ReadDouble(AxisAngleBox, 0) * Math.PI / 180.0;
            Matrix4x4 m = Matrix4x4.Identity;

            double cos = Math.Cos(rad), sin = Math.Sin(rad);
            if (AxisCombo.SelectedIndex == 0) { m.M22 = cos; m.M23 = -sin; m.M32 = sin; m.M33 = cos; }
            else if (AxisCombo.SelectedIndex == 1) { m.M11 = cos; m.M13 = -sin; m.M31 = sin; m.M33 = cos; }
            else { m.M11 = cos; m.M12 = -sin; m.M21 = sin; m.M22 = cos; }

            _modelMatrix = _modelMatrix * m;
            Render();
        }

        private void ApplyReflect_Click(object sender, RoutedEventArgs e)
        {
            Matrix4x4 m = Matrix4x4.Identity;
            if (ReflectCombo.SelectedIndex == 0) m = Matrix4x4.ReflectXY();
            else if (ReflectCombo.SelectedIndex == 1) m = Matrix4x4.ReflectXZ();
            else m = Matrix4x4.ReflectYZ();

            _modelMatrix = _modelMatrix * m;
            Render();
        }

        private void Reset_Click(object sender, RoutedEventArgs e)
        {
            _modelMatrix = Matrix4x4.Identity;
            Render();
        }

        private void ProjectionCombo_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (!IsLoaded) return;
            Render();
        }

        private void ApplyCenterAxisRotation_Click(object sender, RoutedEventArgs e)
        {
            if (_originalPoly == null) return;

            double rad = ReadDouble(AxisAngleBox, 0) * Math.PI / 180.0;

            var center = new lab6.Core.Point(0, 0, 0);
            foreach (var v in _originalPoly.Vertices)
            {
                center = new lab6.Core.Point(center.X + v.X, center.Y + v.Y, center.Z + v.Z);
            }
            center = new lab6.Core.Point(
                center.X / _originalPoly.Vertices.Count,
                center.Y / _originalPoly.Vertices.Count,
                center.Z / _originalPoly.Vertices.Count
            );
            center = center.Transform(_modelMatrix);

            Matrix4x4 R = Matrix4x4.Identity;
            if (AxisCombo.SelectedIndex == 0) R = Matrix4x4.RotateX(rad);
            else if (AxisCombo.SelectedIndex == 1) R = Matrix4x4.RotateY(rad);
            else R = Matrix4x4.RotateZ(rad);

            Matrix4x4 transformMatrix = Matrix4x4.Translate(-center.X, -center.Y, -center.Z)
                                        * R
                                        * Matrix4x4.Translate(center.X, center.Y, center.Z);

            _modelMatrix = _modelMatrix * transformMatrix;
            Render();
        }


        private void ApplyArbitraryAxisRotation_Click(object sender, RoutedEventArgs e)
        {
            double rad = ReadDouble(ArbitraryAngleBox, 0) * Math.PI / 180.0;

            var p1 = new lab6.Core.Point(
                ReadDouble(P1x, 0),
                ReadDouble(P1y, 0),
                ReadDouble(P1z, 0));
            var p2 = new lab6.Core.Point(
                ReadDouble(P2x, 0),
                ReadDouble(P2y, 0),
                ReadDouble(P2z, 0));

            var m = Matrix4x4.RotateAroundAxis(p1, p2, rad);
            _modelMatrix = _modelMatrix * m;
            Render();
        }

        private void ShowAxisCheckBox_Changed(object sender, RoutedEventArgs e)
        {
            Render();
        }

        private double ReadDouble(TextBox tb, double def)
        {
            tb.Text = tb.Text.Replace('.', ',');
            return double.TryParse(tb.Text, out var v) ? v : def;
        }

        private double ReadDoubleSafe(TextBox tb, double def)
        {
            return double.TryParse(tb.Text.Replace('.', ','), out var v) ? v : def;
        }

        private double ReadDoubleSafeFromString(string s, double def)
        {
            return double.TryParse(s.Replace('.', ','), out var v) ? v : def;
        }

        private void UpdateStats()
        {
            StatsText.Text = $"Вершин: {_originalPoly.Vertices.Count}\nГраней: {_originalPoly.Faces.Count}";
        }

        private void Render()
        {
            if (_originalPoly == null || _renderer == null) return;

            _renderer.LightDir = new lab6.Core.Point(
            ReadDoubleSafe(LightXBox, 0.5),
            ReadDoubleSafe(LightYBox, 0.5),
            ReadDoubleSafe(LightZBox, -1));

            bool isPerspective = (ProjectionCombo.SelectedIndex == 0);
            bool enableCulling = BackfaceCullingCheckBox?.IsChecked == true && !_isSurface;

            // Считываем вектор обзора из полей UI
            double vx = ReadDoubleSafe(ViewXBox, 0);
            double vy = ReadDoubleSafe(ViewYBox, 0);
            double vz = ReadDoubleSafe(ViewZBox, 1);
            var viewVector = new lab6.Core.Point(vx, vy, vz);

            Matrix4x4? viewMatrix = null;
            if (UseCameraCheckBox.IsChecked == true)
            {
                var eye = new lab6.Core.Point(
                    ReadDoubleSafe(CamXBox, 0),
                    ReadDoubleSafe(CamYBox, 0),
                    ReadDoubleSafe(CamZBox, 5));

                var target = new lab6.Core.Point(
                    ReadDoubleSafe(TargetXBox, 0),
                    ReadDoubleSafe(TargetYBox, 0),
                    ReadDoubleSafe(TargetZBox, 0));

                var up = new lab6.Core.Point(0, 1, 0);

                viewMatrix = Matrix4x4.LookAt(eye, target, up);
            }

            // Передаем параметры в ручной рендерер
            var bitmap = _renderer.RenderPolyhedron(
                _originalPoly,
                _modelMatrix,
                isPerspective,
                _renderMode,
                enableCulling,
                viewVector,
                viewMatrix,
                _lightingModel
            );

            RenderImage.Source = bitmap;
        }


        private GeometryModel3D CreateEdgesModel(Point3DCollection positions)
        {
            var edges = _originalPoly.GetEdges();
            if (edges.Count == 0) return null;

            var mesh = new MeshGeometry3D();
            double thickness = 0.01;

            foreach (var (a, b) in edges)
            {
                var p1 = positions[a];
                var p2 = positions[b];
                AddThickLine(mesh, p1, p2, thickness);
            }

            var material = new DiffuseMaterial(new SolidColorBrush(Colors.Black));
            var model = new GeometryModel3D(mesh, material);
            model.BackMaterial = material;
            return model;
        }

        private GeometryModel3D CreateAxisModel(lab6.Core.Point p1, lab6.Core.Point p2)
        {
            var d = new Vector3D(p2.X - p1.X, p2.Y - p1.Y, p2.Z - p1.Z);
            if (d.Length < 1e-10) return null;

            var p1ext = new Point3D(p1.X, p1.Y, p1.Z) - d * 0.5;
            var p2ext = new Point3D(p2.X, p2.Y, p2.Z) + d * 0.5;

            var mesh = new MeshGeometry3D();
            AddThickLine(mesh, p1ext, p2ext, 0.005);

            var material = new DiffuseMaterial(new SolidColorBrush(Colors.Black));
            var model = new GeometryModel3D(mesh, material);
            model.BackMaterial = material;
            return model;
        }

        private void AddThickLine(MeshGeometry3D mesh, Point3D p1, Point3D p2, double thickness)
        {
            var dir = p2 - p1;
            if (dir.Length < 1e-10) return;
            dir.Normalize();

            var up = Math.Abs(dir.Y) < 0.99 ? new Vector3D(0, 1, 0) : new Vector3D(1, 0, 0);
            var side1 = Vector3D.CrossProduct(dir, up);
            side1.Normalize();
            side1 *= thickness;
            var side2 = Vector3D.CrossProduct(dir, side1);
            side2.Normalize();
            side2 *= thickness;

            int start = mesh.Positions.Count;

            mesh.Positions.Add(p1 + side1);
            mesh.Positions.Add(p1 + side2);
            mesh.Positions.Add(p1 - side1);
            mesh.Positions.Add(p1 - side2);

            mesh.Positions.Add(p2 + side1);
            mesh.Positions.Add(p2 + side2);
            mesh.Positions.Add(p2 - side1);
            mesh.Positions.Add(p2 - side2);

            int[] faces =
            {
                0,1,5, 0,5,4,
                1,2,6, 1,6,5,
                2,3,7, 2,7,6,
                3,0,4, 3,4,7,
                4,5,6, 4,6,7
            };
            foreach (var f in faces)
                mesh.TriangleIndices.Add(start + f);
        }

        private void ModeSelector_Changed(object sender, SelectionChangedEventArgs e)
        {
            _renderMode = ModeSelector.SelectedIndex;
            Render();
        }

        private void LightingModelSelector_Changed(object sender, SelectionChangedEventArgs e)
        {
            if (!IsLoaded) return;
            _lightingModel = LightingModelSelector.SelectedIndex;
            Render();
        }

        private void BuildSurface_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                double xMin = ReadDouble(XMinBox, -3);
                double xMax = ReadDouble(XMaxBox, 3);
                double yMin = ReadDouble(YMinBox, -3);
                double yMax = ReadDouble(YMaxBox, 3);

                int stepsX = int.TryParse(StepsXBox.Text, out int sx) ? Math.Max(1, sx) : 20;
                int stepsY = int.TryParse(StepsYBox.Text, out int sy) ? Math.Max(1, sy) : 20;

                Func<double, double, double> function;
                switch (FormulaCombo.SelectedIndex)
                {
                    case 0:
                        function = (x, y) => (x * x + y * y) / 2.0;
                        break;
                    case 1:
                        function = (x, y) => Math.Sin(x * 1.5) * Math.Cos(y * 1.5) * 2.0;
                        break;
                    case 2:
                        function = (x, y) => (x * x - y * y) / 2.0;
                        break;
                    case 3:
                        function = (x, y) => -Math.Sin(Math.Sqrt(x * x + y * y)) * 3.0;
                        break;
                    case 4:
                        function = (x, y) => (x + y) / 2.0;
                        break;
                    default:
                        function = (x, y) => x * x + y * y;
                        break;
                }

                _originalPoly = SurfaceGenerator.CreateSurface(function, xMin, xMax, yMin, yMax, stepsX, stepsY);
                _modelMatrix = Matrix4x4.RotateX(-Math.PI / 2);
                _isSurface = true;

                UpdateStats();
                Render();
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Ошибка при построении поверхности: {ex.Message}", "Ошибка", MessageBoxButton.OK, MessageBoxImage.Error);
            }

        }

        private void TestScene_Click(object sender, RoutedEventArgs e)
        {
            _modelMatrix = Matrix4x4.RotateY(0.6);

            var cube1 = PolyhedronFactory.CreateCube();
            var cube2 = PolyhedronFactory.CreateCube();


            // Сдвигаем второй куб, чтобы он пересекался с первым
            cube2.ApplyTransform(Matrix4x4.Translate(1.5, 0, 0));
            cube2.ApplyTransform(Matrix4x4.Scale(0.8, 0.8, 0.8));

            // Объединяем в одну сцену
            _originalPoly = SceneBuilder.Combine(cube1, cube2);


            UpdateStats();

            _isSurface = false;
            Render();
        }

        private void BuildRevolution_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                int divisions = int.TryParse(RevolutionDivisionsBox.Text, out int div) ? Math.Max(3, div) : 24;

                int axis = RevolutionAxisCombo.SelectedIndex;

                var generatrix = new List<lab6.Core.Point>();
                string[] pairs = GeneratrixBox.Text.Split(new[] { ';' }, StringSplitOptions.RemoveEmptyEntries);

                foreach (var pair in pairs)
                {
                    string[] coords = pair.Trim().Split(new[] { ' ', ',' }, StringSplitOptions.RemoveEmptyEntries);
                    if (coords.Length >= 3)
                    {
                        double x = ReadDoubleSafeFromString(coords[0], 0);
                        double y = ReadDoubleSafeFromString(coords[1], 0);
                        double z = ReadDoubleSafeFromString(coords[2], 0);

                        generatrix.Add(new lab6.Core.Point(x, y, z));
                    }
                }

                if (generatrix.Count < 2)
                {
                    MessageBox.Show("Введите хотя бы 2 точки для образующей (формат: 'x y z; x y z').", "Ошибка", MessageBoxButton.OK, MessageBoxImage.Warning);
                    return;
                }

                _originalPoly = SurfaceOfRevolutionGenerator.CreateRevolution(generatrix, axis, divisions);

                _modelMatrix = Matrix4x4.Identity;
                _isSurface = true;

                UpdateStats();
                Render();
            }
            catch (Exception ex)
            {
                MessageBox.Show($"Ошибка при построении фигуры вращения: {ex.Message}", "Ошибка", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void LoadObj_Click(object sender, RoutedEventArgs e)
        {
            var openFileDialog = new Microsoft.Win32.OpenFileDialog();
            openFileDialog.Filter = "Wavefront OBJ (*.obj)|*.obj";
            openFileDialog.Title = "Открыть 3D-модель (Часть А)";

            if (openFileDialog.ShowDialog() == true)
            {
                try
                {
                    _originalPoly = lab6.Core.ObjIO.LoadFromOBJ(openFileDialog.FileName);
                    _modelMatrix = Matrix4x4.Identity;
                    _isSurface = false;

                    UpdateStats();
                    Render();
                }
                catch (Exception ex)
                {
                    MessageBox.Show($"Ошибка загрузки файла OBJ: {ex.Message}", "Ошибка", MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
        }

        private void SaveObj_Click(object sender, RoutedEventArgs e)
        {
            if (_originalPoly == null)
            {
                MessageBox.Show("Нет активной модели для сохранения!", "Предупреждение", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            var saveFileDialog = new Microsoft.Win32.SaveFileDialog();
            saveFileDialog.Filter = "Wavefront OBJ (*.obj)|*.obj";
            saveFileDialog.Title = "Сохранить 3D-модель (Часть А)";
            saveFileDialog.FileName = "exported_model.obj";

            if (saveFileDialog.ShowDialog() == true)
            {
                try
                {
                    var polyToSave = _originalPoly.Clone();
                    polyToSave.ApplyTransform(_modelMatrix);

                    lab6.Core.ObjIO.SaveToOBJ(saveFileDialog.FileName, polyToSave);
                    MessageBox.Show("Модель успешно сохранена в OBJ!", "Успех", MessageBoxButton.OK, MessageBoxImage.Information);
                }
                catch (Exception ex)
                {
                    MessageBox.Show($"Ошибка при сохранении: {ex.Message}", "Ошибка", MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
        }

        private void BackfaceCulling_Changed(object sender, RoutedEventArgs e)
        {
            if (!IsLoaded) return;
            Render();
        }

        private void ApplyViewVector_Click(object sender, RoutedEventArgs e)
        {
            Render();
        }

        private void CameraParams_Changed(object sender, RoutedEventArgs e)
        {
            if (!IsLoaded) return;
            Render();
        }

        private void OrbitCamera_Click(object sender, RoutedEventArgs e)
        {
            double camX = ReadDoubleSafe(CamXBox, 0);
            double camY = ReadDoubleSafe(CamYBox, 2);
            double camZ = ReadDoubleSafe(CamZBox, 5);

            double targetX = ReadDoubleSafe(TargetXBox, 0);
            double targetY = ReadDoubleSafe(TargetYBox, 0);
            double targetZ = ReadDoubleSafe(TargetZBox, 0);

            double dx = camX - targetX;
            double dz = camZ - targetZ;
            double radius = Math.Sqrt(dx * dx + dz * dz);

            double currentAngle = Math.Atan2(dx, dz);

            double stepDegrees = ReadDoubleSafe(OrbitAngleBox, 15);
            double stepRadians = stepDegrees * Math.PI / 180.0;

            double newAngle = currentAngle + stepRadians;

            double newX = targetX + radius * Math.Sin(newAngle);
            double newZ = targetZ + radius * Math.Cos(newAngle);

            CamXBox.Text = newX.ToString("F2").Replace('.', ',');
            CamZBox.Text = newZ.ToString("F2").Replace('.', ',');

            Render();
        }

        private void LoadTexture_Click(object sender, RoutedEventArgs e)
        {
            var openFileDialog = new Microsoft.Win32.OpenFileDialog();
            openFileDialog.Filter = "Изображения (*.png;*.jpg;*.jpeg;*.bmp)|*.png;*.jpg;*.jpeg;*.bmp";
            openFileDialog.Title = "Выберите файл текстуры (Лаба 9)";
            if (openFileDialog.ShowDialog() == true)
            {
                try
                {
                    _renderer.LoadTexture(openFileDialog.FileName);
                    ModeSelector.SelectedIndex = 3;
                    if (BackfaceCullingCheckBox != null)
                        BackfaceCullingCheckBox.IsChecked = true;

                    Render();
                }
                catch (Exception ex)
                {
                    MessageBox.Show($"Ошибка загрузки текстуры: {ex.Message}", "Ошибка", MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
        }

        private void ApplyLight_Click(object sender, RoutedEventArgs e) { Render(); }

    }
}