#!/bin/sh
# Build the vym manual from Markdown with Pandoc.
#
#   doc/manual/build.sh [pdf|html|all] [LANG...]
#
# Examples:
#   doc/manual/build.sh                 # PDF for all languages
#   doc/manual/build.sh html en         # HTML for English only
#   OUTDIR=/tmp/out doc/manual/build.sh # different output directory
#
# Requirements: pandoc >= 3.1, and for PDF xelatex with the DejaVu fonts.
# The pandoc/extra Docker image provides all of this, so CI can run:
#   docker run --rm -v "$PWD:/data" --entrypoint /bin/sh pandoc/extra \
#       doc/manual/build.sh
# Output goes to tmp/manual/ (git ignored, not picked up by CMake install).

set -eu

MANUAL=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$MANUAL/../.." && pwd)
OUTDIR=${OUTDIR:-$ROOT/tmp/manual}
# Images still live next to the old LaTeX sources; paths in the Markdown
# are relative to this directory.
IMAGES=${IMAGES:-$ROOT/tex}

FORMAT=${1:-pdf}
[ $# -gt 0 ] && shift
LANGS=${*:-$(cd "$MANUAL" && for d in */metadata.yaml; do dirname "$d"; done)}

VERSION=$(sed -n 's/.*__VYM_VERSION "\(.*\)".*/\1/p' "$ROOT/src/version.h" 2>/dev/null || true)

mkdir -p "$OUTDIR"

build() {
    lang=$1 fmt=$2
    # vym.pdf for English, vym_es.pdf etc. like the old LaTeX build
    name=vym; [ "$lang" = en ] || name=vym_$lang
    out="$OUTDIR/$name.$fmt"
    set -- --from markdown \
        --metadata-file "$MANUAL/metadata.yaml" \
        --metadata-file "$MANUAL/$lang/metadata.yaml" \
        --metadata date="Version ${VERSION:-unknown}" \
        --toc --toc-depth=3 \
        --lua-filter "$MANUAL/filters/vym.lua" \
        --resource-path "$IMAGES:$MANUAL/$lang:$MANUAL" \
        --output "$out"
    case $fmt in
        pdf)  set -- "$@" --pdf-engine=xelatex --include-in-header "$MANUAL/latex-header.tex" ;;
        html) set -- "$@" --standalone --embed-resources --css "$MANUAL/html.css" ;;
    esac
    # run from the image directory so raw LaTeX (title logo) finds images/
    (cd "$IMAGES" && pandoc "$@" "$MANUAL/$lang"/[0-9]*.md)
    echo "built $out"
}

for lang in $LANGS; do
    case $FORMAT in
        pdf|html) build "$lang" "$FORMAT" ;;
        all) build "$lang" pdf; build "$lang" html ;;
        *) echo "usage: $0 [pdf|html|all] [LANG...]" >&2; exit 1 ;;
    esac
done
