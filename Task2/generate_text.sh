#!/usr/bin/env bash
# Prints <number_of_lines> random lines from a word list, to make test input
# for mscopier:
#   ./generate_text.sh 50000 > input.txt
#   ./generate_text.sh 50000 my_words.txt > input.txt
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "Usage: $0 <number_of_lines> [word_list]" >&2
    exit 1
fi

lines=$1
dictionary=${2:-"$(dirname "$0")/dictionary.txt"}

if [ ! -f "$dictionary" ]; then
    echo "Word list not found: $dictionary" >&2
    exit 1
fi

# --repeat lets the output be longer than the word list
shuf --repeat -n "$lines" "$dictionary"
