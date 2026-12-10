# GradientSurferPlugin

GradientSurfer is a ManiVault view for comparing expression data from two datasets. The view combines dataset and cluster selections with linked charts and derived data to support exploration of genes and cell groups across the selected inputs.

## How it works

The UI is centered on two point-dataset inputs and their associated embedding/cluster data. The computation layer coordinates gene selection, common-gene handling, expression summaries, coloring, and PCA-related analysis; it can request ManiVault's PCA Analysis plugin for embeddings used by the view. The repository includes sample projects and data under [`sample_projects/`](sample_projects/) and [`raw_data/`](raw_data/), which provide concrete examples of the expected workspace structure.

## Follow the implementation

- [`src/GradientSurferPlugin.cpp`](src/GradientSurferPlugin.cpp): view lifecycle, dataset loading, and UI integration.
- [`src/SettingsAction.cpp`](src/SettingsAction.cpp): dataset selectors and view options.
- [`src/Computation.cpp`](src/Computation.cpp): comparative analysis, derived datasets, and coordination with PCA.
- [`src/ComputationUtils.cpp`](src/ComputationUtils.cpp): shared computation helpers.
- [`CMakeLists.txt`](CMakeLists.txt): Qt, ManiVault, and OpenGL dependencies.

## Build

Build with CMake 3.22+ in a ManiVault development environment. The configured dependencies are Qt 6 Widgets, WebEngineWidgets, Concurrent, and OpenGLWidgets; ManiVault Core, PointData, and ClusterData; and OpenGL. The target requests C++20.

```powershell
cmake -S . -B build -DManiVault_INSTALL_DIR="C:/Path/To/ManiVault"
cmake --build build --config Release
```

For a runnable example, open one of the `.mv` projects in [`sample_projects/`](sample_projects/) with a ManiVault installation that has this plugin and the plugins required by that project.

## Build and test

This plugin is built from the source workspace with ManiVault Core and its declared Qt and data-plugin dependencies. Enable the workspace test option to build its GoogleTest suite and register it with CTest.

```powershell
cmake -S source -B build -DMV_BUILD_TESTING=ON
cmake --build build --config Release --target GradientSurferPlugin
ctest --test-dir build -R GradientSurferPluginStreamingApiGTest --output-on-failure
```

The streaming API contract test checks row-major view layout, row stride, and payload lifetime.

Run `cmake --build build --target lint_streaming_api` to check that requested plugin sources do not use legacy random-access point reads. The workspace `.clang-format` file defines the C++ formatting policy.

## License

This project is distributed under the GNU Lesser General Public License, version 3. See [LICENSE.txt](LICENSE.txt).
