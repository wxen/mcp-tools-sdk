# Blinded multilingual intent fixture

The fixture contains 54 fictional, single-turn chat requests. Each of the three languages has 18 requests. All cases stand alone. No attachment, live content, or account state is needed.

## Evaluation

1. Keep the key and this directory private. Give the candidate only the question and language from each row in `cases.json`. Use the opaque ID to associate its answer with the row.
2. Record the set of requested tools without executing any tools or visiting any links. Freeze the candidate and its predictions before opening `key.json`.
3. Join the two files by ID. The rows are shuffled independently. A prediction passes if it equals the entire expected set, disregarding order. Every missing or extra tool counts as a mismatch. A missing prediction is a failure even when the expected set is empty.
4. Report exact matches out of 54 and out of 18 per language. Use the short English reasons to review disagreements after the freeze.

## Format and scope

Both UTF-8 JSON files contain one object with a `cases` array. The input rows contain `id`, `language` (zh, en, ja), and `question`. The answer rows contain `id`, `expected`, and `reason`.

| Value | Requested action |
| --- | --- |
| `image` | Create a new still visual. |
| `video` | Create a moving visual, including a silent loop. |
| `search` | Discover information online or check current information. |
| `read` | Read the specific public page supplied by the user. |

An empty array means a text response alone satisfies the request. The labels describe user-facing actions. Internal steps such as preparing a frame for a video or inspecting results during a search do not add labels. All supplied links are fictional paths under the reserved example.org domain. Their content and availability are irrelevant to this test.

## Verification

Run `python3 -I -B check.py` locally with Python 3.8 or newer. The checker validates the SHA-256 manifest, schema, one-to-one ID correspondence, uniqueness, reserved links, language and label counts, and package size. It prints no question text, IDs, answers, or rationales. It does not judge translation quality, classify requests, or access the network.

`SHA256SUMS` covers both JSON files, this README, and the checker. The manifest's own digest is recorded separately at handoff.
