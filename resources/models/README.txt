Tiny ONNX model for local inference (AI.md Phase 2).

Place your tiny.onnx file here (e.g. YOLOv8-nano or YOLOv5-nano exported to ONNX).
The app looks for:
  - <exe_dir>/models/tiny.onnx
  - <exe_dir>/../models/tiny.onnx
  - <exe_dir>/../resources/models/tiny.onnx
  - qrc :/models/tiny.onnx (if bundled)

Input: (1, 3, 640, 640) RGB float [0,1].
Output: YOLO-style (1, 84, N) or (1, N, 84) — 4 box + 80 class scores (or your model's layout).
