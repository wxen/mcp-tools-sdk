"""Check the dataset structure and integrity using only the standard library."""
import hashlib
import json
from collections import Counter
from pathlib import Path
import re
import unicodedata

ROOT = Path(__file__).resolve().parent
PAYLOADS = {"README.md", "cases.json", "key.json", "verify.py"}
LANGUAGES = ("en", "zh", "ja")
LABELS = {"image", "video", "search", "read"}
COUNTS = Counter({
    ("image", "video"): 3,
    ("image",): 2,
    ("video",): 2,
    ("search",): 3,
    ("read",): 1,
    ("image", "search"): 1,
    (): 6,
})
TARGET = "https://example.org/"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check_files():
    files = PAYLOADS | {"SHA256SUMS"}
    for name in files:
        path = ROOT / name
        require(path.is_file() and not path.is_symlink(), f"Missing or linked file {name}")
    total = sum((ROOT / name).stat().st_size for name in files)
    require(total < 1024 ** 2, "Bundle size limit exceeded")
    checked = set()
    for line in (ROOT / "SHA256SUMS").read_text(encoding="ascii").splitlines():
        match = re.fullmatch(r"([a-f0-9]{64})  ([a-zA-Z0-9_.]+)", line)
        require(match, "Malformed manifest line")
        digest, name = match.groups()
        require(name in PAYLOADS and name not in checked, "Unexpected manifest entry")
        require(hashlib.sha256((ROOT / name).read_bytes()).hexdigest() == digest,
                f"Hash mismatch for {name}")
        checked.add(name)
    require(checked == PAYLOADS, "Incomplete manifest")
    return total


def unique_keys(pairs):
    result = {}
    for name, value in pairs:
        require(name not in result, "Duplicate JSON field")
        result[name] = value
    return result


def load_records(name, fields):
    data = json.loads((ROOT / name).read_text(encoding="utf-8"), object_pairs_hook=unique_keys)
    require(isinstance(data, dict) and set(data) == {"cases"}, f"Bad root in {name}")
    rows = data["cases"]
    require(isinstance(rows, list) and len(rows) == 54, f"Wrong row count in {name}")
    result = {}
    for row in rows:
        require(isinstance(row, dict) and set(row) == fields, f"Bad row fields in {name}")
        token = row["id"]
        require(isinstance(token, str) and re.fullmatch(r"[0-9a-f]{24}", token),
                f"Invalid ID in {name}")
        require(token not in result, f"Repeated ID in {name}")
        result[token] = row
    return result


def main():
    size = check_files()
    questions = load_records("cases.json", {"id", "language", "question"})
    answers = load_records("key.json", {"id", "expected", "reason"})
    require(questions.keys() == answers.keys(), "ID sets differ")
    require(list(questions) != list(answers), "Input and answer order coincide")
    counts = {lang: Counter() for lang in LANGUAGES}
    seen = set()
    for token, row in questions.items():
        lang, prompt = row["language"], row["question"]
        require(lang in LANGUAGES, "Unknown language")
        require(isinstance(prompt, str) and prompt and prompt.strip() == prompt,
                "Empty or untrimmed question")
        normalized = " ".join(unicodedata.normalize("NFKC", prompt).casefold().split())
        require(normalized not in seen, "Repeated question")
        seen.add(normalized)
        labels = answers[token]["expected"]
        require(isinstance(labels, list) and all(isinstance(x, str) and x in LABELS for x in labels),
                "Invalid label list")
        require(len(labels) == len(set(labels)), "Duplicate label")
        reason = answers[token]["reason"]
        require(isinstance(reason, str) and reason.isascii() and reason.strip() == reason
                and 1 <= len(reason) <= 160 and re.search("[A-Za-z]", reason),
                "Invalid rationale")
        if "read" in labels:
            require(prompt.count(TARGET) == 1, "Missing or repeated target page")
            prompt = prompt.replace(TARGET, "")
        require(not re.search(r"https?://", prompt, re.IGNORECASE), "Unexpected URL")
        counts[lang][tuple(sorted(labels))] += 1
    for lang in LANGUAGES:
        require(counts[lang] == COUNTS, f"Wrong label counts for {lang}")
    print(f"Verified {len(questions)} cases, {len(answers)} keys, {len(LANGUAGES)} languages, {size} bytes.")


if __name__ == "__main__":
    main()
