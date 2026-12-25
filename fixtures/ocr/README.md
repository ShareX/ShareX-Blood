# OCR fixtures

- `paragraphs.png`: copied from `ShareX/ShareX-Canary` commit `09326ec4872f3ad53250a39ade933405d2e6ea6a`,
  `crates/sharex-ocr/tests/fixtures/paragraphs.png`.
- `paragraphs.txt`: what Canary's own example (`cargo run --release -p sharex-ocr --example ocr`) reads in it at that
  commit, with paragraphs apart.

The test needs ONNX Runtime and the models. `SHAREX_ONNX_LIB` names the library and `SHAREX_OCR_MODELS` the folder of
the two PP-OCRv6 models; without them the test only checks that the files are here.
