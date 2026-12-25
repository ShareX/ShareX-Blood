# `pkg/onnx`

Runs ONNX models with ONNX Runtime on Linux, macOS, and Windows. The library is loaded dynamically (`dlopen` on Linux/macOS, `LoadLibraryExW` on Windows) when the program runs, so the program also starts without it.

- `load(path)` loads the library once per program from an explicit absolute or directory-qualified relative path (resolved via `realpath` / `GetFullPathNameW`; bare library names are refused). `library_name()` is its file name on this system (`libonnxruntime.so`, `libonnxruntime.dylib`, `onnxruntime.dll`).
- `open(path)` gives a `Session`, `input_shape(session)` the size it asks for (-1 where it is free),
  `run(session, values, shape)` one `Tensor { shape, values }` (output capped at `MAX_OUTPUT_ELEMENTS` = 64M floats / 256 MiB), and `close(session)` frees it.
- ONNX Runtime 1.23 or newer is needed. Numbers are `f32`, with one input and one output. Models run on the processor.
- `message(e)` is an `Error` for people.

A user of the package declares `Dep { name: "onnx", allow_ffi: true }` and provides `onnx.OnnxSys` in `main`. A session
belongs to one thread at a time. Used by `ocr` and `background-remover`.

Platform status: Linux x86-64 verified against live ONNX Runtime; Windows Win32 (`LoadLibraryExW` + `SRWLOCK`) and macOS loaders are implemented in `onnx_shim.c` and compiled/linked via `package.blood` (not yet live-tested on Windows/macOS).
