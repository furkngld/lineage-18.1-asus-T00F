#!/bin/sh
# Portable build environment helper for ASUS Zenfone 5 (T00F / T00J) LineageOS 18.1.
# Usage: . scripts/env.sh

export USE_CCACHE="${USE_CCACHE:-1}"
export CCACHE_DIR="${CCACHE_DIR:-$HOME/.ccache}"
if command -v ccache >/dev/null 2>&1; then
    CCACHE_EXEC="$(command -v ccache)"
    export CCACHE_EXEC
fi

if [ -d "$HOME/.local/bin" ]; then
    export PATH="$HOME/.local/bin:$PATH"
fi
