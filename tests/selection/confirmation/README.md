# Multilingual tool selection check

This set contains 54 independently written, single-turn requests in English, Chinese and Japanese. Each language contributes 18 requests. All inputs are synthetic. No live lookup or media generation is needed to evaluate a routing decision.

## Running the check

Run `python3 verify.py` from this directory or pass the full path to the script. It uses the Python standard library. It checks the manifest, file sizes, JSON structure, IDs, alignment, question uniqueness, URL usage and label counts. The checks cover structure and integrity. They cannot establish semantic accuracy.

## Evaluation

Use only `cases.json` for inference. Keep `key.json` out of the model context and freeze predictions before inspecting the key. Both JSON files contain a single array under `cases`. The files were shuffled independently. Match rows by the opaque random `id` field.

Each input row provides a `language` code and one `question`. Each answer row provides an `expected` list and a brief English `reason`. Compare the predicted and expected sets for exact equality. Ignore order and treat an empty array as a decision to answer directly.

The four possible labels describe generating a new still (`image`), generating a moving visual (`video`), looking up public information (`search`) and opening a supplied page (`read`). The labels represent the work the user requests. A reference to an output format in quoted text alone does not require creating that output.

## Files

`SHA256SUMS` covers both JSON files, this guide and the verifier. The manifest excludes itself. To check the hashes independently, run `shasum -a 256 -c SHA256SUMS` from this directory.
