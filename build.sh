#!/bin/bash

set -e
set -x
BUILD_DIR="build"

if [ ! -d "$BUILD_DIR" ]; then
    mkdir "$BUILD_DIR"
fi

pushd "$BUILD_DIR"
cmake ..

cmake --build .

popd