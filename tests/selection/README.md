# Built-in tool selection

The optional `builtin_intents` rule changes which of four available tool definitions the host can offer to a chat model. An offer is distinct from a call, a permission grant, a successful downstream operation or a completed piece of media. The library performs no I/O in these tests beyond the test application's pipes and local files.

## What was compared

The test asks for the exact expected subset of image generation, video generation, web search and reading a link. Every case enables all four unqualified definitions with a limit of ten and automatic filling off. A missing tool and an unnecessary definition both fail the case. Requests can require several actions. Text-only tasks should offer none of the four. No model answers or generated assets enter this score.

Four separate AI authors created original Chinese, English and Japanese test sets without reading the development code, earlier answers or prior test sets. Registrations were made locally. The [records](outcomes.json) include input digests, candidate revisions, local freeze times, the expected sets, every offered set and paired counts. Source revisions were retained in Git after evaluation. Local timestamps are not external preregistrations.

| Design | N | Original | First | Second | Third | Fourth |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [First](new-holdout/README.md) | 54 | 18 | **38** | 54 | 54 | 54 |
| [Confirmation](confirmation/README.md) | 54 | 18 | 36 | **43** | 54 | 54 |
| [Follow-up](last-check/README.md) | 90 | 40 | 70 | 78 | **83** | 90 |
| [Final screen](screen/README.md) | 60 | 18 | 44 | 47 | 49 | **49** |

Bold marks the first revision evaluated when each set was opened. Earlier sets informed later changes. Keep their perfect regression scores separate from previously unseen performance. The original ranker remains the default for callers that omit the flag.

The [first](plans/first.md), [second](plans/second.md), [third](plans/third.md) and [fourth](plans/fourth.md) plans use fresh cases for the main comparisons. The last two revisions tied on complete cases and text-only excess offers on the last screen. The fourth was selected for its stronger retention of earlier development cases. Tuning stopped at this tie. The later indexed implementation preserves its decisions.

On the final 60 tasks the selected policy gained 33 correct sets, lost two and tied 25 against the original. It passed 14 of 20 English, 18 of 20 Chinese and 17 of 20 Japanese cases. Exact two-media coverage rose from one to seven of nine. On the 24 text-only controls, eight original and 16 revised cases avoided all unnecessary offers. Total missing operations fell from 29 to three and excess offers from 27 to 11. The twelve tasks requiring search had one missed offer and four unnecessary search offers elsewhere. Identification of a recipient or consent must never depend on a language rule.

Unresolved examples include quoted instructions in a writing request, asking whether the client has a feature, unusual creative wording, and certain requests to locate public resources. The [full cases](screen/cases.json) and [labels](screen/key.json) preserve these errors. Small, balanced synthetic samples differ from real usage. No universal coverage claim follows from the comparison.

## Reproduction

From the repository root, run the [standard build](../../README.en.md) and use the resulting CLI. Python 3.11 or newer is recommended.

```sh
python3 -IB tests/selection/verify.py ./build/vey_tools_cli
```

The verifier checks the original file inventories and keys, recomputes baseline and released offers on 258 cases, and checks scores from the archived intermediate observations. To run a historical algorithm, build the CLI at the corresponding revision in a separate checkout. Set the two executable paths to the original revision and a candidate.

```sh
python3 -IB tests/selection/compare.py "$ORIGINAL" "$CANDIDATE" tests/selection/screen result.json
python3 -IB tests/selection/equivalence.py "$ORIGINAL" "$FOURTH" ./build/vey_tools_cli
```

For the second command the original revision is `7cea153`, the fourth is `8528533`. The run on 24 December 2026 UTC matched 4,096 prior default responses and 4,096 opt-in linear responses byte for byte. The workload includes control bytes in JSON strings, mixed writing systems, URLs, explicit limits, disabled definitions, duplicate names and text around the 4,096-byte boundary.

## Host cost

[bench.cpp](bench.cpp) measures the C function from entry through freeing the JSON response, using the nine built-in tools. Compile it with the same C++17 release flags, include directories and library as the CLI. Each condition uses 48 warm-ups followed by 2,000 alternating samples on an arm64 Mac with Apple Clang 21 and optimization level 2. The [linear](linear.tsv) and [indexed](indexed.tsv) files give workload number, opt-in flag, observations, median and 95th percentile in microseconds. The index is per call, applies from 128 bytes and uses at most 12 KiB of offset storage. Complete word and byte comparisons resolve collisions.

| Workload | Original median µs | Linear opt-in µs | Indexed opt-in µs | Indexed 95th percentile µs |
| --- | ---: | ---: | ---: | ---: |
| 0 · English two-output request | 49.7 | 62.3 | 61.3 | 83.9 |
| 1 · Chinese search and image | 48.6 | 69.8 | 68.5 | 78.1 |
| 2 · 4,096 repeated ASCII bytes | 96.5 | 1,341.5 | 130.6 | 144.5 |
| 3 · 4,096 mixed UTF-8 bytes | 86.4 | 1,337.8 | 110.7 | 132.6 |

The baseline column comes from the same process as the indexed condition. These are local microbenchmarks excluding any provider, screen updates and network delays. Release and sanitizer configurations each passed 4,067 contract assertions and the 258-case replay. The release build also passed a separate C11 linkage check and a run of 2,200 malformed inputs.
