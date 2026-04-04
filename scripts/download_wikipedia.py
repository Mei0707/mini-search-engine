#!/usr/bin/env python3
"""
download_wikipedia.py
─────────────────────
Downloads a Wikipedia summary dataset and converts it to the TSV format
expected by the search engine:

    <title>\t<body>\n

Usage:
    python3 scripts/download_wikipedia.py [--out data/wiki.tsv] [--limit 50000]

Requirements:
    pip install requests tqdm
"""

import argparse
import os
import sys

try:
    import requests
    from tqdm import tqdm
except ImportError:
    print("Missing dependencies. Run:  pip install requests tqdm", file=sys.stderr)
    sys.exit(1)


ROWS_API_URL = "https://datasets-server.huggingface.co/rows"
FULL_DATASET = "jordiclive/wikipedia-summary-dataset"
SAMPLE_DATASET = "WillzWayn/wikipedia-summary-dataset-15k"


def clean_field(value: str) -> str:
    return value.strip().replace("\t", " ").replace("\n", " ")


def download_rows_to_tsv(dataset: str, out_path: str, limit: int, page_size: int = 100) -> int:
    """Fetch rows from the dataset server and write title/summary TSV."""
    print(f"Downloading dataset '{dataset}' → {out_path} (limit={limit}) …")

    count = 0
    offset = 0

    with open(out_path, "w", encoding="utf-8") as tsvfile, tqdm(
        total=limit, unit="docs", desc="wiki rows"
    ) as bar:
        while count < limit:
            length = min(page_size, limit - count)
            resp = requests.get(
                ROWS_API_URL,
                params={
                    "dataset": dataset,
                    "config": "default",
                    "split": "train",
                    "offset": offset,
                    "length": length,
                },
                timeout=60,
            )
            resp.raise_for_status()
            payload = resp.json()
            rows = payload.get("rows", [])

            if not rows:
                break

            wrote_this_page = 0
            for item in rows:
                row = item.get("row", {})
                title = clean_field(row.get("title", ""))
                body = clean_field(row.get("summary", "") or row.get("full_text", ""))

                if not title or not body:
                    continue

                tsvfile.write(f"{title}\t{body}\n")
                count += 1
                wrote_this_page += 1
                bar.update(1)

                if count >= limit:
                    break

            if wrote_this_page == 0:
                break

            offset += len(rows)

    print(f"Done. {count:,} documents written to {out_path}")
    return count


def main() -> None:
    parser = argparse.ArgumentParser(description="Download Wikipedia Summary Dataset as TSV")
    parser.add_argument("--out", default="data/wiki.tsv", help="Output TSV path")
    parser.add_argument("--limit", default=100_000, type=int, help="Max documents to export")
    parser.add_argument(
        "--sample",
        action="store_true",
        help="Download a smaller sample dataset instead of the larger corpus",
    )
    args = parser.parse_args()

    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    dataset = SAMPLE_DATASET if args.sample else FULL_DATASET

    try:
        count = download_rows_to_tsv(dataset, args.out, args.limit)
    except Exception as e:
        print(f"Download failed: {e}", file=sys.stderr)
        sys.exit(1)

    print(f"\nAll done! Corpus at: {args.out}")
    print(f"\nNext step:")
    print(f"  ./build/search_engine --data {args.out} --limit {count}")


if __name__ == "__main__":
    main()
