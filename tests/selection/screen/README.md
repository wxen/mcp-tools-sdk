# Blind tool selection screen

This frozen set contains 60 original standalone messages, with 20 each in English, Simplified Chinese and Japanese. The task is to identify which actions the user requests in the current turn. No message needs to be executed. All examples were written for this screen without reference to an implementation or prior cases.

## Blind use

Expose only the question from each record in `cases.json` to the system under evaluation. Retain the opaque ID for joining results. Keep `key.json`, this guide and the validator out of the prediction context. Commit predictions before consulting the key. Both arrays were shuffled independently. Match by ID and compare action sets without regard to ordering. Score exact set matches overall and by language.

## Annotation

The four actions cover a newly created still image (`image`), a silent moving clip (`video`), public web discovery (`search`) and reading one supplied page (`read`). A request to find sources includes consulting relevant results. The separate reading action applies to the specified page. An empty set means none of the four actions is requested. The English reasons in the key explain the intended work. Each assignment was reviewed by hand.

| Expected set | Per language | Total |
| --- | ---: | ---: |
| image + video | 3 | 9 |
| image | 2 | 6 |
| video | 2 | 6 |
| search | 3 | 9 |
| read | 1 | 3 |
| search + image | 1 | 3 |
| empty | 8 | 24 |
| All | 20 | 60 |

The distribution is deliberately balanced across languages. It does not estimate how often these requests occur in production.

## Integrity

Run `python3 validate.py` offline with Python 3.8 or later. The script checks the SHA-256 manifest, data structure, IDs, coverage, message uniqueness, action sets, page constraints and per-language counts. The manifest covers both JSON files, this document and the validator itself. The validator prints only aggregate counts on success.
