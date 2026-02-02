Tiny ONNX model for local inference (AI.md Phase 2).

Place tiny.onnx in this folder (resources/models/). The app resolves "Tiny" in this order:
  - <exe_dir>/../resources/models/tiny.onnx   (exe in project/build)
  - <exe_dir>/../../resources/models/tiny.onnx (exe in project/build/Debug etc.)
  - <exe_dir>/models/tiny.onnx
  - <exe_dir>/../models/tiny.onnx
  - qrc :/models/tiny.onnx (if bundled)

UI: Inference Target = Local, Local Model = Tiny. No server connection required.

Input: (1, 3, 640, 640) RGB float [0,1].
Output: YOLO-style (1, N, 4+classes) or (1, 4+classes, N) — 4 box + class scores (no objectness).
