"""Validate the frozen, offline evaluation using only the standard library."""

from collections import Counter
from hashlib import sha256
from pathlib import Path
import json
import re
import unicodedata

ROOT = Path(__file__).resolve().parent
FILES = {"README.md", "cases.json", "key.json", "verify.py"}
LIMIT = 1024 * 1024
LANGUAGES = ("en", "zh", "ja")
ACTIONS = {"search", "read", "image", "video"}
DISTRIBUTION = Counter({
    frozenset(("image", "video")): 5,
    frozenset(("image",)): 3,
    frozenset(("video",)): 3,
    frozenset(("search",)): 5,
    frozenset(("read",)): 2,
    frozenset(("search", "image")): 2,
    frozenset(): 10,
})


def check(ok, message):
    if not ok:
        raise SystemExit("Validation failed. " + message)


def check_files():
    entries = list(ROOT.iterdir())
    check({p.name for p in entries} == FILES | {"SHA256SUMS"}, "Unexpected file list.")
    check(all(p.is_file() and not p.is_symlink() for p in entries), "Regular files required.")
    check(sum(p.stat().st_size for p in entries) <= LIMIT, "Directory exceeds size limit.")
    manifest = (ROOT / "SHA256SUMS").read_text(encoding="ascii").splitlines()
    calculated = [sha256((ROOT / f).read_bytes()).hexdigest() + "  " + f for f in sorted(FILES)]
    check(manifest == calculated, "Checksum mismatch.")


def unique_object(pairs):
    obj = dict(pairs)
    check(len(obj) == len(pairs), "Duplicate JSON field.")
    return obj


def load_rows(name, fields):
    data = json.loads((ROOT / name).read_text(encoding="utf-8"), object_pairs_hook=unique_object)
    check(type(data) is dict and set(data) == {"cases"}, "Invalid top-level object.")
    rows = data["cases"]
    check(type(rows) is list and len(rows) == 90, "Invalid record count.")
    result = {}
    for row in rows:
        check(type(row) is dict and set(row) == fields, "Invalid record fields.")
        uid = row["id"]
        check(type(uid) is str and re.fullmatch(r"[0-9a-f]{32}", uid), "Invalid identifier.")
        check(uid not in result, "Duplicate identifier.")
        result[uid] = row
    return result


def main():
    check_files()
    messages = load_rows("cases.json", {"id", "language", "question"})
    key = load_rows("key.json", {"id", "expected", "reason"})
    check(messages.keys() == key.keys(), "Mismatched identifiers.")
    check(list(messages) != list(key), "Identical file ordering.")
    observed = {lang: Counter() for lang in LANGUAGES}
    unique = set()
    for uid, msg in messages.items():
        lang, q = msg["language"], msg["question"]
        check(lang in LANGUAGES, "Invalid language.")
        check(type(q) is str and q and q == q.strip() and q.isprintable(), "Invalid question.")
        norm = " ".join(unicodedata.normalize("NFKC", q).casefold().split())
        check(norm not in unique, "Duplicate question.")
        unique.add(norm)
        labels, why = key[uid]["expected"], key[uid]["reason"]
        check(type(labels) is list and all(type(a) is str and a in ACTIONS for a in labels),
              "Invalid action array.")
        check(len(labels) == len(set(labels)), "Duplicate action.")
        check(type(why) is str and why == why.strip() and why.isascii() and why.isprintable()
              and 10 <= len(why) <= 200 and re.search("[A-Za-z]", why), "Invalid reason.")
        links = re.findall(r"https?://[^\s]+", q, re.I)
        check(links == (["https://example.org"] if "read" in labels else []), "Unexpected link.")
        check(not re.search(r"www\.|://", q.replace("https://example.org", "") + why, re.I),
              "Unexpected URL.")
        observed[lang][frozenset(labels)] += 1
    check(all(counts == DISTRIBUTION for counts in observed.values()), "Incorrect label counts.")
    print(len(messages), "messages,", len(key), "labels")
    print(", ".join(f"{lang} {sum(counts.values())}" for lang, counts in observed.items()))


if __name__ == "__main__":
    main()
