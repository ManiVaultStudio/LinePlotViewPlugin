# LinePlotViewPlugin

A ManiVault view for plotting one or more numeric dimensions from point datasets as a line chart. It can associate plotted points with a cluster dataset or a numeric color dimension, and offers smoothing and normalization controls for the displayed series.

## How it works

The settings select point datasets, X/Y dimensions, optional color data, and chart presentation. Before rendering, the plugin orders points along the chosen axis, applies the selected normalization and smoothing/sampling operation, and prepares chart payloads for its embedded web chart. Available options and edge behavior are defined in the source rather than being a promise of statistical equivalence to external analysis packages.

## Follow the implementation

- [`src/LinePlotViewPlugin.cpp`](src/LinePlotViewPlugin.cpp): view lifecycle and dataset updates.
- [`src/SettingsAction.cpp`](src/SettingsAction.cpp): dataset, dimension, color, smoothing, and normalization settings.
- [`src/LinePlotUtils.cpp`](src/LinePlotUtils.cpp): data extraction, sorting, smoothing, normalization, and payload preparation.
- [`src/ChartWidget.cpp`](src/ChartWidget.cpp): embedded chart and JavaScript communication.
- [`CMakeLists.txt`](CMakeLists.txt): dependencies and bundled web/chart resources.

## Build

Build with CMake 3.22+ in a ManiVault development environment with Qt 6 Widgets, WebEngineWidgets, Concurrent, and OpenGLWidgets, plus ManiVault Core, PointData, and ClusterData. The target requests C++20.

```powershell
cmake -S . -B build -DManiVault_INSTALL_DIR="C:/Path/To/ManiVault"
cmake --build build --config Release
```
