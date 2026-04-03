#!/usr/bin/env python3
"""
download_wikipedia.py
─────────────────────
Downloads the Wikipedia Summary Dataset from the tscheepers/Wikipedia-Summary-Dataset
repository and converts it to the TSV format expected by the search engine:

    <title>\t<body>\n

Usage:
    python3 scripts/download_wikipedia.py [--out data/wiki.tsv] [--limit 50000]

Requirements:
    pip install requests tqdm
"""

import argparse
import csv
import gzip
import io
import os
import sys

try:
    import requests
    from tqdm import tqdm
except ImportError:
    print("Missing dependencies. Run:  pip install requests tqdm", file=sys.stderr)
    sys.exit(1)


# Primary download URL (GitHub releases / raw).
DATASET_URL = (
    "https://github.com/tscheepers/Wikipedia-Summary-Dataset"
    "/raw/master/data/wikipedia.csv.gz"
)

# Fallback: smaller sample for testing.
SAMPLE_URL = (
    "https://raw.githubusercontent.com/tscheepers/Wikipedia-Summary-Dataset"
    "/master/data/wikipedia_sample.csv"
)


def download(url: str, dest_path: str) -> None:
    """Stream-download `url` to `dest_path` with a progress bar."""
    print(f"Downloading {url} …")
    resp = requests.get(url, stream=True, timeout=60)
    resp.raise_for_status()

    total = int(resp.headers.get("content-length", 0))
    chunk_size = 1 << 16  # 64 KB

    with open(dest_path, "wb") as f, tqdm(
        total=total, unit="B", unit_scale=True, desc=os.path.basename(dest_path)
    ) as bar:
        for chunk in resp.iter_content(chunk_size=chunk_size):
            f.write(chunk)
            bar.update(len(chunk))
    print(f"Saved to {dest_path}")


def convert_to_tsv(src_path: str, out_path: str, limit: int) -> int:
    """
    Read the Wikipedia CSV (columns: id, url, title, summary) and write
    a TSV of  <title>\t<summary>  rows.
    """
    print(f"Converting to TSV → {out_path} (limit={limit}) …")

    opener = gzip.open if src_path.endswith(".gz") else open
    count = 0

    with opener(src_path, "rt", encoding="utf-8", errors="replace") as csvfile, \
         open(out_path, "w", encoding="utf-8") as tsvfile:

        reader = csv.DictReader(csvfile)
        for row in reader:
            title   = row.get("title",   "").strip().replace("\t", " ")
            summary = row.get("summary", "").strip().replace("\t", " ").replace("\n", " ")

            if not title or not summary:
                continue

            tsvfile.write(f"{title}\t{summary}\n")
            count += 1

            if count % 10_000 == 0:
                print(f"  {count:,} records written …")

            if count >= limit:
                break

    print(f"Done. {count:,} documents written to {out_path}")
    return count


def main() -> None:
    parser = argparse.ArgumentParser(description="Download Wikipedia Summary Dataset as TSV")
    parser.add_argument("--out",   default="data/wiki.tsv",  help="Output TSV path")
    parser.add_argument("--limit", default=100_000, type=int, help="Max documents to export")
    parser.add_argument("--sample", action="store_true",
                        help="Download small sample instead of full dataset")
    args = parser.parse_args()

    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    tmp = args.out + (".gz" if not args.sample else ".csv")

    url = SAMPLE_URL if args.sample else DATASET_URL

    try:
        download(url, tmp)
    except Exception as e:
        print(f"Download failed: {e}", file=sys.stderr)
        sys.exit(1)

    convert_to_tsv(tmp, args.out, args.limit)

    # Clean up the raw download
    os.remove(tmp)
    print(f"\nAll done! Corpus at: {args.out}")
    print(f"\nNext step:")
    print(f"  ./build/search_engine --data {args.out} --limit {args.limit}")


if __name__ == "__main__":
    main()