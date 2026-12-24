"""Verify the frozen screen locally using only the Python standard library."""
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
import unicodedata


ROOT = Path(__file__).resolve().parent
FILES = ("README.md", "cases.json", "key.json", "validate.py")
LANGUAGES = ("en", "zh", "ja")
QUOTAS = {
    ("image", "video"): 3,
    ("image",): 2,
    ("video",): 2,
    ("search",): 3,
    ("read",): 1,
    ("image", "search"): 1,
    (): 8,
}


def check(condition, message):
    if not condition:
        raise ValueError(message)


def load(name, fields):
    data = json.loads((ROOT / name).read_text(encoding="utf-8"))
    check(type(data) is dict and set(data) == {"cases"}, name)
    rows = data["cases"]
    check(type(rows) is list and len(rows) == 60, name)
    result = {}
    for row in rows:
        check(type(row) is dict and set(row) == fields, name)
        uid = row["id"]
        check(type(uid) is str and re.fullmatch("[a-f0-9]{32}", uid), "Invalid ID")
        check(uid not in result, "Duplicate ID")
        result[uid] = row
    return result


def main():
    manifest = "".join(
        f"{sha256((ROOT / name).read_bytes()).hexdigest()}  {name}\n"
        for name in FILES
    )
    check((ROOT / "SHA256SUMS").read_bytes() == manifest.encode("ascii"), "Hash mismatch")
    cases = load("cases.json", {"id", "language", "question"})
    key = load("key.json", {"id", "expected", "reason"})
    check(cases.keys() == key.keys(), "Unmatched IDs")
    counts = {lang: Counter() for lang in LANGUAGES}
    seen = set()
    for uid, row in cases.items():
        lang = row["language"]
        check(lang in LANGUAGES, "Unknown language")
        question = row["question"]
        check(type(question) is str and question and question.strip() == question, "Empty or padded message")
        normalized = " ".join(unicodedata.normalize("NFKC", question).casefold().split())
        check(normalized not in seen, "Duplicate message")
        seen.add(normalized)
        answer = key[uid]
        reason = answer["reason"]
        check(type(reason) is str and re.fullmatch(r"[A-Z][ -~]{3,159}", reason), "Invalid reason")
        actions = answer["expected"]
        check(type(actions) is list and all(type(a) is str for a in actions), "Invalid set")
        group = tuple(sorted(actions))
        check(group in QUOTAS, "Unknown or repeated action")
        counts[lang][group] += 1
        pages = re.findall(r"https?://[a-zA-Z0-9./_-]+", question)
        check(pages == (["https://example.org/"] if "read" in group else []), "Wrong page count or URL")
    for lang in LANGUAGES:
        check(counts[lang] == QUOTAS, "Unexpected distribution in " + lang)
    print("Verified 60 cases, 20 per language, and 4 file hashes.")


if __name__ == "__main__":
    main()
