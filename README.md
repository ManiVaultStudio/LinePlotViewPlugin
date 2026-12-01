# LinePlotViewPlugin

A ManiVault view for plotting two numeric dimensions from a point dataset as a line chart. It can color points from a related cluster dataset or numeric point dimension, and offers sorting, smoothing, and normalization controls.

## How it works

The settings select a point dataset, X/Y dimensions, optional color data, and chart presentation. Before rendering, the plugin orders points along the chosen axis, applies normalization and smoothing or sampling, then passes the prepared data to the native Qt chart widget. Available options and edge behavior are defined in the source rather than being a promise of statistical equivalence to external analysis packages.

## Follow the implementation

- [`src/LinePlotViewPlugin.cpp`](src/LinePlotViewPlugin.cpp): view lifecycle and dataset updates.
- [`src/SettingsAction.cpp`](src/SettingsAction.cpp): dataset, dimension, color, smoothing, and normalization settings.
- [`src/LinePlotUtils.cpp`](src/LinePlotUtils.cpp): data extraction, sorting, smoothing, normalization, and payload preparation.
- [`libs/LineChartLib/LineChartWidget.cpp`](libs/LineChartLib/LineChartWidget.cpp): native chart rendering and interaction.
- [`CMakeLists.txt`](CMakeLists.txt): plugin sources and build dependencies.

## Build

Build with CMake 3.22+ in a ManiVault development environment with Qt 6 Widgets, Network, and WebEngineWidgets, plus ManiVault Core, PointData, and ClusterData. The plugin uses the Qt modules exposed by ManiVault's public headers. The target requests C++20.

```powershell
cmake -S . -B build -DManiVault_INSTALL_DIR="C:/Path/To/ManiVault"
cmake --build build --config Release
```
