# BoardCheck

Tests whether an AI model runs on a board that you do not have at hand. Choose the board, open the
model and click **Test**: BoardCheck tells you whether it fits in memory, whether the board runs
every operation and how long it should take.

![BoardCheck demo](docs/demo.gif)

[Watch the video, in higher definition](docs/demo.mp4)

- [How to use](#how-to-use)
- [How to get the model file](#how-to-get-the-model-file)
- [How to get the board's config](#how-to-get-the-boards-config)
- [How it works](#how-it-works)
- [What has been checked](#what-has-been-checked)
- [Building](#building)
- [Code](#code)

## How to use

1. [Build the program](#building) and open `boardcheck`, which is in `build/bin`. There is no ready
   package in **Releases** yet.
2. Choose the board in the list.
3. Click **Model** and open the file, or drag it to the window.
4. Click **Test**.

| Boards that come with the program | Model | What you get |
|---|---|---|
| Raspberry Pi 3 B+, 4, 5 and Zero 2 W | `.onnx` | RAM, time per image and, with Docker, a run on the emulated processor |
| ESP32, ESP32-S3, STM32F446RE, F746ZG and F767ZI | `.tflite` | Flash, RAM, accepted operations and time. Energy on the first two STM32 |

The result is split into tabs:

| Tab | Shows |
|---|---|
| **Test** | The verdict and the reason for each item |
| **Board** | What the config says about the board and where the measurements came from |
| **Layers** | Each operation of the model, with its multiply-accumulate operations (MACs), memory and, on a calibrated board, time |
| **Memory** | How much the model takes and which layer has the peak |
| **Speed** | The predicted time range and where the work is |

**Emulate the processor** is optional. It needs Docker Desktop running, the `arm64` folder described
in [Building](#building) and, the first time, an internet connection. **Report** saves everything to
a text file.

## How to get the model file

### `.onnx`, for Raspberry Pi

From Ultralytics (YOLO):

```bash
yolo export model=model.pt format=onnx
```

From PyTorch, after `pip install onnx onnxscript`. Replace 224 with the image size that your model
uses:

```python
example = torch.zeros(1, 3, 224, 224)
torch.onnx.export(model.eval(), example, "model.onnx", external_data=False)
```

### `.tflite`, for ESP32 and STM32

The model must be in int8, the format in which the times of the boards were measured. From Keras:

```python
def examples():
    for image in training_images[:100]:
        yield [image[None].astype("float32")]

converter = tf.lite.TFLiteConverter.from_keras_model(model)
converter.optimizations = [tf.lite.Optimize.DEFAULT]
converter.representative_dataset = examples
converter.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
converter.inference_input_type = tf.int8
converter.inference_output_type = tf.int8
open("model.tflite", "wb").write(converter.convert())
```

To try the program without a model of your own, use `tests/models/micro_speech_quantized.tflite`,
which is in this repository.

## How to get the board's config

The config is a `.yaml` file that describes the board. The ones that come with the program are in the
[`boards`](boards) folder, with the origin of their values. For another board, there are three ways:

| You have | Way | Result |
|---|---|---|
| The board at hand, with 64-bit ARM Linux | [Measure on the board](#1-measure-on-the-board) | A prediction per operation, the best one |
| Only the data sheet | [The New button](#2-create-it-in-the-window) | Everything except the time |
| The data sheet and the time of some model on the board | [Write the file](#3-write-the-file) | Everything, with a wide time range |

When the file is ready, click **Import** or drag it to the window. The board joins the list and stays
there the next times. To take it out, use **Board > Remove**.

### 1. Measure on the board

The `boardcheck-calibrate` program runs on the board and writes the config. [Build it](#building) on
the board itself, with `-DBOARDCHECK_GUI=OFF -DBOARDCHECK_MICRO=OFF` in place of
`-DBOARDCHECK_TESTS=ON`.

Close the other programs on the board, and run the calibration with the board's name. It writes the
config to `raspberry-pi-4-4-gb.yaml`, in the current folder:

```bash
./build/bin/boardcheck-calibrate "Raspberry Pi 4 (4 GB)"
```

Then bring the file to the PC, to import it into BoardCheck. Replace `pi@raspberrypi.local` with the
address of your board:

```bash
scp pi@raspberrypi.local:BoardCheck/raspberry-pi-4-4-gb.yaml .
```

The calibration took 70 seconds on a PC, and should take longer on the board.

To compare the prediction with the real time of your models, run on the board:

```bash
./build/bin/boardcheck-calibrate --check raspberry-pi-4-4-gb.yaml model.onnx
```

The Windows package also brings the program, in its `arm64` folder. That version needs glibc 2.34 or
newer (Raspberry Pi OS Bookworm onwards).

### 2. Create it in the window

Click **New** and fill in the fields. The table in the next item says where to find each value.

### 3. Write the file

Copy the most similar file from the `boards` folder and change its values.

A board with Linux:

```yaml
kind: linux
name: Raspberry Pi 4
cpu: cortex-a72
ram_options_mb: [1024, 2048, 4096, 8192]
system_reserved_mb: 512
speed:
  method: references
  source: Where the times came from.
  margin: 1.2
  references:
    - {model: ResNet18, million_macs: 1814, milliseconds: 166}
```

A microcontroller:

```yaml
kind: microcontroller
name: My board
flash_kb: 1024
firmware_flash_kb: 128
ram_kb: 320
firmware_ram_kb: 8
external_ram_kb: 0
accelerator_scratch_kb: 0
active_power_mw: 442
```

The last three fields of the microcontroller are optional. So is the `speed` block, which is the same
for both kinds of board.

| Field | Where to find it |
|---|---|
| `cpu` | The `lscpu` command on the board. Accepts `cortex-a35`, `a53`, `a55`, `a57`, `a72`, `a76` and `neoverse-n1` |
| `ram_options_mb` | Data sheet: the RAM versions in which the board is sold |
| `system_reserved_mb` | The `free -m` command on the board: `total` minus `available`, with your program open |
| `flash_kb`, `ram_kb` | The chip's data sheet |
| `firmware_flash_kb`, `firmware_ram_kb` | The size that the compiler shows after building your program, without the model |
| `external_ram_kb` | The module's data sheet, if it has PSRAM |
| `accelerator_scratch_kb` | Documentation of the vendor's library, such as ESP-NN |
| `active_power_mw` | Power measured with the model running. Without it, there is no energy prediction |
| `million_macs` | The **MACs** field of the **Layers** tab, after testing the model on any board |
| `milliseconds` | The time of that model on the board, measured by you or published |
| `margin` | Slack of the range when there are few references: 1.2 if they are varied, 2.0 if there is only one |

If a field is missing or wrong, BoardCheck says which one. Did you measure a board? Send the `.yaml`
in a pull request: it is the contribution that helps the project the most.

## How it works

![The BoardCheck method, in five parts](docs/method.png)

**a**, The model and the board's config come in. **b**, The model runs on the PC with the same library
as the board: the layers are read after fusion and the memory is measured. With Docker, it also runs
on the emulated processor, and the answers are compared. **c**, The predicted time is a fixed cost
plus the sum of the operations, and comes out as a range. **d**, The verdict is the worst item.
**e**, The calibration measures the board once and produces the config. The charts use real
measurements, made on a PC: the memory is from `person_detect`, the times in **c** are from
MobileNetV2 and the points in **e** are from a complete calibration.

| Decision | Source |
|---|---|
| Total time = fixed cost + sum of the predicted time of each operation, with a Lasso regression of nonnegative weights | [Li, Paolieri and Golubchik, 2024](https://doi.org/10.1016/j.peva.2024.102429) |
| Predict after the library fuses the layers, and not from the original design of the network | [Zhang et al., 2021 (nn-Meter)](https://doi.org/10.1145/3458864.3467882) |
| Time range taken from the errors on networks left out of the fit | [Angelopoulos and Bates, 2023](https://doi.org/10.1561/2200000101) |
| On microcontrollers, time proportional to the operations and energy proportional to time | [Banbury et al., 2021 (MicroNets)](https://arxiv.org/abs/2010.11267) |
| Microcontroller memory measured in the library itself, split into fixed and reused | [David et al., 2021 (TensorFlow Lite Micro)](https://arxiv.org/abs/2010.08678) |
| Repeat the measurement and use the median | [Banbury et al., 2021 (MLPerf Tiny)](https://arxiv.org/abs/2106.07597) |

### How much to trust each answer

| Item | How it is obtained | Confidence |
|---|---|---|
| Memory | Measured on the PC, with the same library as the board | High on microcontrollers and good on the Raspberry Pi. The space for the system and for your program is an assumption that you adjust in the config |
| Accepted operations | The model is loaded by the board's library. On the Raspberry Pi, the emulation also checks the processor's instructions | High |
| Time | Prediction. The PC has no way to measure the speed of another board | A range, not an exact number |
| Energy | The board's measured power times the predicted time | Inherits the error of the time |

- The boards that come with the program were not calibrated: they use times published by third parties
  and a calculation based only on the number of operations. That is why their ranges are wide.
- The guarantee of the range holds for networks similar to those of the calibration. A very different
  architecture may fall outside it.
- BoardCheck does not measure accuracy (the inputs are random) and does not consider GPU, NPU, heating
  or other programs open on the board.

## What has been checked

| What was compared | Result |
|---|---|
| RAM of `person_detect` on the 32-bit probe × value from the TensorFlow Lite Micro paper | 82.25 KB × 81.79 KB |
| RAM of 9 `.onnx` models: the Windows program's figure (on Wine) × emulated ARM64 | Between 0.97 and 1.13 times. On a PC with Linux, between 1.17 and 1.55 times, that is, with room to spare |
| Time of `person_detect` on the STM32F746ZG × published value, which was left out of the config | 100 ms, range of 44 to 227 ms × 108 ms |
| Calibration per operation × measured time, 10 known networks in 3 rounds | 29 of 30 inside the range, mean error of 14.7% |
| The same on an emulated Cortex-A72, 7 networks in 1 round | 7 of 7 inside the range, mean error of 21% |

The last two rows come from a shared x86 PC and from an emulator, not from an ARM board: they show
that the method works, not the error on your Raspberry Pi. The network that fell outside was
ViT-B/16, in a round in which it took almost twice as long as in the other two.

**A physical board has yet to be checked.** Built on Windows 11, the program passed its tests and ran
`.tflite` and `.onnx` models, the latter also on the emulated processor. The Windows package, which is
built on Linux, ran the same kinds of model on Windows 11. It measures microcontrollers with a 32-bit
probe (`boardcheck-micro32.exe`). If that probe does not open, BoardCheck uses the 64-bit one, which
counts a little more memory.

## Building

You need Git, CMake 3.24 or newer, Ninja and a C++20 compiler:

- **On Linux**, also install the X11 headers (`libx11-dev libxft-dev libxinerama-dev libxcursor-dev
  libxrender-dev libxfixes-dev`).
- **On Windows**, `winget install BrechtSanders.WinLibs.POSIX.UCRT` brings the compiler, CMake and
  Ninja. Open the terminal again after installing it.

```bash
git clone https://github.com/ariwired/BoardCheck.git
cd BoardCheck
cmake -S . -B build -G Ninja -DBOARDCHECK_TESTS=ON
cmake --build build
./build/bin/boardcheck-tests
./build/bin/boardcheck
```

The libraries are downloaded automatically, in fixed versions, and the first build takes several
minutes. If the download fails on Windows with an SSL certificate error, add the certificates that
come with Git to the first `cmake` command:
`-DCMAKE_TLS_CAINFO="C:/Program Files/Git/usr/ssl/certs/ca-bundle.crt"`.

This build does not create the `arm64` folder, used to emulate the processor. To create it, build on
a 64-bit ARM Linux, with `-DBOARDCHECK_GUI=OFF -DBOARDCHECK_MICRO=OFF` in place of
`-DBOARDCHECK_TESTS=ON`, and copy the contents of `build/bin` to a folder named `arm64` next to
`boardcheck`.

The Windows package, which already has that folder, is built on Linux by `scripts/build-windows.sh`.
Run it with `--help` to see what it needs.

## Code

The documentation of the code is in docstrings (`///`, in the Doxygen format), at the top of each
file, type and function. Start with `src/core/verification.hpp`: `verify()` tells the whole test in a
few steps.

| Folder | Contents |
|---|---|
| `src/core` | The rules. Knows neither the window nor the AI libraries |
| `src/gui` | The window, with one file per tab |
| `src/onnx` | What the probe and the calibrator share to use ONNX Runtime |
| `src/probe` | `boardcheck-probe`: runs an `.onnx` and measures memory and layers |
| `src/micro` | `boardcheck-micro`: loads a `.tflite` with TensorFlow Lite Micro |
| `src/calibrate` | `boardcheck-calibrate`: runs on the board and writes the config |
| `boards` | The configs of the boards |
| `tests` | The tests |

In `src/core`, each file takes care of one subject:

| File | Subject |
|---|---|
| `verification` | The order of the test, on boards with Linux and on microcontrollers |
| `checks` | The rules of each verdict |
| `emulation` | Docker and QEMU |
| `helper_programs`, `process` | Opening the probes and reading what they measure |
| `board`, `model`, `report` | The config, the model and the result |
| `speed`, `statistics` | The time prediction and its math |
| `text`, `temporary` | Text for the screen and temporary files |

The probes are separate programs so that a broken model crashes the probe, and not the window.

## License

MIT. The libraries used are in [THIRD_PARTY.md](THIRD_PARTY.md).
