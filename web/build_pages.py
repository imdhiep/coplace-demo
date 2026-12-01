"""Assembles the demo page from web/page_template.html.

docs/                     the site served by GitHub Pages: index.html with colo.wasm
                          and the data files beside it.
build/CoPlace_demo.html   (with --standalone) one file with Leaflet, the core and the
                          data inlined, which also opens straight from disk.

Run from the repository root after web/wasm/build.sh:  python3 web/build_pages.py [--standalone]
"""
import argparse
import base64
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB = ROOT / "web"
DATA = ROOT / "data"
DATA_FILES = ["venues.tsv", "snapshots.tsv", "features.tsv", "origin.tsv"]
LEAFLET_CDN = '<script src="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.js"></script>'
DOCUMENT_HEAD = ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
                 '<meta name="viewport" content="width=device-width, initial-scale=1">\n')


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def fill_template(leaflet_script: str, inline_data: str) -> str:
    page = read(WEB / "page_template.html")
    page = page.replace("/*LEAFLET_CSS*/", read(WEB / "vendor" / "leaflet.css"))
    page = page.replace("/*COLO_JS*/", read(WEB / "colo.js"))
    page = page.replace("<!--LEAFLET_JS-->", leaflet_script)
    return page.replace("<!--INLINE_DATA-->", inline_data)


def as_document(page: str) -> str:
    """Moves the template's <title> into a <head> and wraps the rest in <body>."""
    title_end = page.index("</title>") + len("</title>")
    return f"{DOCUMENT_HEAD}{page[:title_end]}\n</head>\n<body>\n{page[title_end:]}\n</body>\n</html>\n"


def build_site(out: Path) -> None:
    out.mkdir(parents=True, exist_ok=True)
    (out / "index.html").write_text(as_document(fill_template(LEAFLET_CDN, "")), encoding="utf-8")
    shutil.copyfile(WEB / "colo.wasm", out / "colo.wasm")
    for name in DATA_FILES:
        shutil.copyfile(DATA / name, out / name)
    (out / ".nojekyll").write_text("", encoding="utf-8")  # serve files as they are


def build_standalone(out: Path) -> None:
    blocks = [f'<script type="text/plain" id="data-{Path(n).stem}">{read(DATA / n)}</script>' for n in DATA_FILES]
    wasm = base64.b64encode((WEB / "colo.wasm").read_bytes()).decode()
    blocks.append(f'<script type="text/plain" id="data-wasm">{wasm}</script>')
    leaflet = f"<script>{read(WEB / 'vendor' / 'leaflet.js')}</script>"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(as_document(fill_template(leaflet, "\n".join(blocks))), encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--standalone", action="store_true", help="also write build/CoPlace_demo.html")
    args = parser.parse_args()
    build_site(ROOT / "docs")
    print("written docs/")
    if args.standalone:
        build_standalone(ROOT / "build" / "CoPlace_demo.html")
        print("written build/CoPlace_demo.html")


if __name__ == "__main__":
    main()
