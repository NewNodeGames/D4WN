#!/bin/sh
# Fetches the pinned Tracktion Engine (3.5.0) with its JUCE into $1 (default: deps/tracktion_engine), shallow and quick.
set -e
DIR=${1:-deps/tracktion_engine}
SHA=a0d03c5d7f2c6c24c7c25f6e8ead39e7cccf2d99
mkdir -p "$DIR" && cd "$DIR"
[ -d .git ] || git init -q
git fetch -q --depth 1 https://github.com/Tracktion/tracktion_engine.git $SHA
git checkout -q FETCH_HEAD
git submodule init -q modules/juce
git config submodule.modules/juce.url https://github.com/juce-framework/JUCE.git   # the engine lists it as ssh
git submodule update -q --depth 1 modules/juce
