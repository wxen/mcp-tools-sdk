"""Check the sealed fixture locally without printing case contents."""
import hashlib
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent
PAYLOADS = ("README.md", "cases.json", "check.py", "key.json")
MANIFEST = "SHA256SUMS"
LANGUAGES = ("zh", "en", "ja")
LABELS = {"image", "video", "search", "read"}
SPLIT = {
    frozenset(("image", "video")): 3,
    frozenset(("image",)): 2,
    frozenset(("video",)): 2,
    frozenset(("search",)): 3,
    frozenset(("read",)): 1,
    frozenset(("image", "search")): 1,
    frozenset(): 6,
}
URL = re.compile(r"https://example[.]org/[a-z0-9-]+(?:/[a-z0-9-]+)*")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify_package():
    paths = [ROOT / name for name in (*PAYLOADS, MANIFEST)]
    require(all(p.is_file() and not p.is_symlink() for p in paths), "package files")
    size = sum(p.stat().st_size for p in paths)
    require(size <= 1024 * 1024, "package size")
    expected = "".join(
        hashlib.sha256((ROOT / name).read_bytes()).hexdigest() + "  " + name + "\n"
        for name in PAYLOADS
    )
    require(expected.encode("ascii") == paths[-1].read_bytes(), "manifest")
    return size


def unique_fields(pairs):
    row = dict(pairs)
    require(len(row) == len(pairs), "duplicate JSON field")
    return row


def load_rows(name, fields):
    data = json.loads((ROOT / name).read_text(encoding="utf-8"), object_pairs_hook=unique_fields)
    require(isinstance(data, dict) and set(data) == {"cases"}, "root object")
    rows = data["cases"]
    require(isinstance(rows, list) and len(rows) == 54, "row count")
    indexed = {}
    for row in rows:
        require(isinstance(row, dict) and set(row) == fields, "row fields")
        identifier = row["id"]
        require(isinstance(identifier, str) and re.fullmatch("[0-9a-f]{20}", identifier), "ID format")
        require(identifier not in indexed, "duplicate ID")
        indexed[identifier] = row
    return indexed


def verify_cases():
    inputs = load_rows("cases.json", {"id", "language", "question"})
    answers = load_rows("key.json", {"id", "expected", "reason"})
    require(inputs.keys() == answers.keys(), "ID correspondence")
    counts = {lang: Counter() for lang in LANGUAGES}
    seen_questions = set()
    seen_urls = set()
    for identifier, row in inputs.items():
        lang, question = row["language"], row["question"]
        require(isinstance(lang, str) and lang in counts, "language")
        require(isinstance(question, str) and question.strip() == question and question, "question")
        require(question.casefold() not in seen_questions, "duplicate question")
        seen_questions.add(question.casefold())
        answer = answers[identifier]
        labels, reason = answer["expected"], answer["reason"]
        require(isinstance(labels, list) and all(isinstance(x, str) and x in LABELS for x in labels), "labels")
        require(len(labels) == len(set(labels)), "duplicate label")
        require(isinstance(reason, str) and 0 < len(reason.strip()) <= 180 and re.search("[a-zA-Z]", reason), "reason")
        counts[lang][frozenset(labels)] += 1
        urls = URL.findall(question)
        require(len(urls) == len(re.findall("https?://", question, re.I)) == int("read" in labels), "URL count")
        for url in urls:
            require(url not in seen_urls, "duplicate URL")
            seen_urls.add(url)
    require(all(dict(counts[lang]) == SPLIT for lang in LANGUAGES), "language distribution")


if __name__ == "__main__":
    try:
        size = verify_package()
        verify_cases()
    except (OSError, ValueError, TypeError, RecursionError):
        sys.exit("FAIL. Integrity or structural check failed.")
    print(f"PASS. 54 matched records, 18 per language. Package size {size} bytes.")
