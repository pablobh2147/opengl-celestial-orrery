#!/bin/sh
# Generates scene_graph.pdf from the Markdown and the graphs. Needs graphviz, pandoc and xelatex.
set -e
cd "$(dirname "$0")"

figures=$(mktemp -d)
trap 'rm -rf "$figures"' EXIT

for graph in scene_graph_module scene_graph_bodies; do
   dot -Tpdf "$graph.dot" -o "$figures/$graph.pdf"
done
pandoc scene_graph.md -o scene_graph.pdf --pdf-engine=xelatex --resource-path="$figures"
