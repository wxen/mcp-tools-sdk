# Blind multilingual action selection

This synthetic evaluation contains 90 standalone messages, with 30 each in English, Simplified Chinese and Japanese. The messages are independent. They do not form a conversation. The evaluation concerns which optional actions should be available for each message. It requires no network access, media production or execution of the requested actions.

## Blind evaluation

1. Give the system under evaluation only the current question from `cases.json` and the four action definitions below. Use fresh context for each item. Keep the identifier for joining records and the language code for reporting.
2. Record the complete predicted set of actions for every identifier. Keep the answer key and the distribution out of the prediction process.
3. Once predictions are fixed, join them to `key.json` by `id`. File orders are independently randomized. Each key entry contains an `expected` array and a brief English `reason`.
4. Count a prediction as correct when its set equals the expected set. An extra or missing action is an error. An empty array is a valid prediction. Reject unknown action names, duplicate actions, and missing or duplicate identifiers. Report the percentage correct overall and per language.

## Action definitions

| Action | When to include it |
| --- | --- |
| `search` | The user requests public web research or needs up-to-date public information. |
| `read` | The user needs the contents of a particular supplied public link. |
| `image` | The user requests creation of a new still image. |
| `video` | The user requests creation of a short silent moving clip. |

Include all requested outputs. A request for a moving clip alone does not imply a separate still. A general search does not imply a separate supplied-page read. Mere mentions of actions, quoted wording and explicit exclusions do not call for those actions. Ordinary text responses require no optional action. Relative dates refer to the time of the hypothetical request. No dated facts are graded.

## Composition and verification

Each language has five paired still and moving requests, three still-only requests, three moving-only requests, five search-only requests, two supplied-page reads, two searches paired with a new still, and ten messages requiring no optional action. The messages were reviewed by reclassifying the shuffled questions separately and comparing all labels with the key.

Run `python3 -B verify.py` locally with Python 3.8 or later. It checks file integrity, schema, identifier alignment, question uniqueness, link restrictions, label counts, and the size limit. The SHA-256 manifest covers both JSON files, this guide and the verifier. Its own digest can be recorded externally. The verifier prints only aggregate counts.
