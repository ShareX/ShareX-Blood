# Clipboard Viewer fixtures

`canary.json` records what ShareX Canary `eeed78a2729cb8668c70b5257b222263434f28da` shows: the order and names of its four
formats, its count and detail strings, how it joins a file list, and that character counts are Unicode scalar values
(not bytes, not UTF-16 units). The values were derived by reading Canary's source, not by running Canary.

Canary writes its `{0:N0}` counts with no thousands separators, so this tool does the same.
