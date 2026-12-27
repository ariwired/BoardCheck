# Bibliotecas de terceiros

No pacote do Windows, o texto completo de cada licença está na pasta `licenses`.

| Biblioteca | Uso | Licença | Onde vem |
|---|---|---|---|
| [FLTK 1.4.5](https://www.fltk.org) | Janela | LGPL 2 com exceção para ligação estática | Dentro de `boardcheck.exe` |
| [ONNX Runtime 1.23.2](https://github.com/microsoft/onnxruntime) | Rodar modelos `.onnx` | MIT | `onnxruntime.dll` e `arm64/libonnxruntime.so.1` |
| [TensorFlow Lite Micro](https://github.com/espressif/esp-tflite-micro) | Rodar modelos `.tflite` | Apache 2.0 | Dentro de `boardcheck-micro*.exe` |
| [FlatBuffers](https://github.com/google/flatbuffers) e [KISS FFT](https://github.com/mborgerding/kissfft) | Vêm com o TensorFlow Lite Micro | Apache 2.0 e BSD | Dentro de `boardcheck-micro*.exe` |
| [yaml-cpp 0.9.0](https://github.com/jbeder/yaml-cpp) | Ler as configs | MIT | Dentro de `boardcheck.exe` e `boardcheck-calibrate` |
| [JSON for Modern C++ 3.11.3](https://github.com/nlohmann/json) | Conversa entre os programas | MIT | Dentro de todos os programas |
| [doctest 2.4.12](https://github.com/doctest/doctest) | Testes | MIT | Só no código-fonte |

`tests/models/micro_speech_quantized.tflite` vem dos exemplos do TensorFlow Lite Micro (Apache 2.0).
