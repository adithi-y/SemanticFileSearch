# SemanticFileSearch

A compact C++ tool for indexing files and running semantic queries against local content.

## What this project does

- Crawls a directory tree and watches for file changes on Windows.
- Stores file metadata and embeddings in a local SQLite database.
- Uses a tokenizer plus optional ONNX Runtime model for semantic embeddings.
- Supports cosine-similarity search over stored file vectors.

## Requirements

- CMake 3.15 or newer
- C++17-capable compiler
- SQLite3 development files installed
- Windows + Visual Studio or MinGW/MSYS2 environment
- Optional: ONNX Runtime for embedding generation

## Project layout

- `src/` — application sources and headers
- `tokenizer.json`, `vocab.txt`, `model.onnx` — tokenizer/model assets
- `file_index.db` — runtime SQLite database file

## Build

1. Create a build directory:

   ```powershell
   mkdir build
   cd build
   ```

2. Generate the build system:

   ```powershell
   cmake ..
   ```

3. Build the project:

   ```powershell
   cmake --build . --config Release
   ```

## Run

From the `build` directory:

```powershell
.\Release\semanticfilesearch.exe
```

The program currently points at a sample path under `C:\temp\files`. Update `src/main.cpp` if you want to index a different folder.

## Tests

This repo includes a basic CMake test target. Build and run tests with:

```powershell
cmake --build build --config Release
cd build
ctest --output-on-failure
```

## CI

GitHub Actions is configured in `.github/workflows/ci.yml` to:

- checkout the repository
- configure the project with CMake
- build `semanticfilesearch`
- run the test executable

## Notes

- Embeddings are optional. If ONNX Runtime is not found during configuration, it prints a status message and semantic search will not run.
