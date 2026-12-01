#!/bin/sh
# T00F build environment — source this in every build shell.
# Usage: . ~/android/t00f/env.sh

# LineageOS 15.1 (AOSP 8.1) requires OpenJDK 8; the system default JDK stays
# untouched (archlinux-java).  LineageOS 18.1 ships its own prebuilt JDK 11,
# so this is only needed for the 15.1 baseline tree.
if [ -d /usr/lib/jvm/java-8-openjdk ]; then
    export JAVA_HOME=/usr/lib/jvm/java-8-openjdk
    export PATH=$JAVA_HOME/bin:$PATH
fi

# ccache across both trees.
export USE_CCACHE=1
export CCACHE_DIR=/home/furkan/android/t00f/ccache
command -v ccache >/dev/null 2>&1 && export CCACHE_EXEC=$(command -v ccache)

# 2019-era build scripts may choke on python 3.14; keep the shim dir first in
# PATH once a python3.10 shim binary exists there.
if [ -x /home/furkan/android/t00f/bin/python ]; then
    export PATH=/home/furkan/android/t00f/bin:$PATH
fi

# repo launcher
export PATH=/home/furkan/.local/bin:$PATH
