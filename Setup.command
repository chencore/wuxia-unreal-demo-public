#!/bin/zsh
set -e
cd "${0:A:h}"
python3 Tools/project.py setup "$@"
