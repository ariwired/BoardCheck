BOARDCHECK
Tests whether an AI model runs on a board that you do not have at hand.

HOW TO USE
1. Open boardcheck.exe. There is nothing to install.
2. Choose the board in the list.
3. Click Model and open an .onnx (Raspberry Pi) or .tflite (ESP32, STM32) file.
   You can also drag the file to the window.
4. Click Test.

To check that the board runs every instruction of the model, select "Emulate the processor".
This needs Docker Desktop running. Everything else works without it.

HOW TO GET THE CONFIG OF ANOTHER BOARD
- With the board at hand (64-bit ARM Linux): copy the arm64 folder to it and, there, run
     chmod +x boardcheck-calibrate
     ./boardcheck-calibrate "Board name"
  Bring the .yaml file that it creates to the PC and click Import.
- With only the data sheet: click New and fill in the fields.
- Writing the file: copy an example from the boards folder, change its values and click Import.
The project's README says where to find each value.

IF WINDOWS WARNS THAT THE PROGRAM IS UNKNOWN
The program has no digital signature. Click "More info" and "Run anyway", or build it yourself from
the source code.

IF THE .ONNX TEST DOES NOT OPEN
Install the "Microsoft Visual C++ Redistributable" (x64), from Microsoft's site. ONNX Runtime
depends on it.
