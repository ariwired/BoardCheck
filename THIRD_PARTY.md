# Third-party libraries

In the Windows package, the full text of each license is in the `licenses` folder.

| Library | Use | License | Where it is |
|---|---|---|---|
| [FLTK 1.4.5](https://www.fltk.org) | Window | LGPL 2 with an exception for static linking | Inside `boardcheck.exe` |
| [ONNX Runtime 1.23.2](https://github.com/microsoft/onnxruntime) | Running `.onnx` models | MIT | `onnxruntime.dll` and `arm64/libonnxruntime.so.1` |
| [TensorFlow Lite Micro](https://github.com/espressif/esp-tflite-micro) | Running `.tflite` models | Apache 2.0 | Inside `boardcheck-micro*.exe` |
| [FlatBuffers](https://github.com/google/flatbuffers) and [KISS FFT](https://github.com/mborgerding/kissfft) | Come with TensorFlow Lite Micro | Apache 2.0 and BSD | Inside `boardcheck-micro*.exe` |
| [yaml-cpp 0.9.0](https://github.com/jbeder/yaml-cpp) | Reading the configs | MIT | Inside `boardcheck.exe` and `boardcheck-calibrate` |
| [JSON for Modern C++ 3.11.3](https://github.com/nlohmann/json) | Communication between the programs | MIT | Inside every program |
| [doctest 2.4.12](https://github.com/doctest/doctest) | Tests | MIT | Only in the source code |

`tests/models/micro_speech_quantized.tflite` comes from the TensorFlow Lite Micro examples (Apache 2.0).
