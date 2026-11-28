# Quirewise Vector

Vector provider for Quirewise: SVG, SVGZ, DXF and DWG.

CMake target: `Quirewise::Vector`
Public header: `quirewise/vector/vector.h`

## Build

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DQUIREWISE_CORE_SOURCE_DIR=../quirewise-core `
  -DQUIREWISE_BASE_SOURCE_DIR=../quirewise-base `
  -DQUIREWISE_DATA_SOURCE_DIR=../quirewise-data `
  -DQUIREWISE_IMAGE_SOURCE_DIR=../quirewise-image
cmake --build build
ctest --test-dir build --output-on-failure
```

Part of the Quirewise 15-package source tree. See the workspace README for the full build and release instructions.
