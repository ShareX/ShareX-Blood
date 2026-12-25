# Background Remover fixtures

- `make.py` writes `source.png` and two tiny models with a known answer: `first.onnx` (channels first, 40 x 60, raw
  output) and `last.onnx` (channels last, 72 x 128, sigmoid output). They cut nothing out in earnest: they only prove that
  resizing, normalising and the mask are the same as in Canary.
- `first.png` and `last.png` are what Canary's own example (`remove_background`, on the processor) writes for them at
  `ShareX/ShareX-Canary` commit `09326ec4872f3ad53250a39ade933405d2e6ea6a`.

The test needs ONNX Runtime (`SHAREX_ONNX_LIB`); without it, it only checks that the files are here.
