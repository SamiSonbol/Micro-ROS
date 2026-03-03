#!/bin/bash

#exit immediately on error
set -e

#get absolute path of script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

#check if the enviroment variable PICO_SDK_PATH is set in our bashrc file
if [ -z "$PICO_SDK_PATH" ]; then
    echo "Error: PICO_SDK_PATH is not set. Please export it before running the script."
    exit 1
fi

#check if the enviroment variable PICO_TOOLCHAIN_PATH is set in our bashrc file
if [ -z "$PICO_TOOLCHAIN_PATH" ]; then
    echo "Warning: PICO_TOOLCHAIN_PATH is not set, default GCC from system PATH will be used. Micro-ROS precompiled library is compiled using arm-none-eabi-gcc 9.3.1. Using a newer GCC version might cause compilation warnings."
fi

#check if the enviroment variable PICO_SDK_TOOLCHAIN_FILE is set in our bashrc file
if [ -z "$PICO_SDK_TOOLCHAIN_FILE" ]; then
    echo "Error: PICO_SDK_TOOLCHAIN_FILE is not set! This is the path to the file which tells the compiler how to build the code for the pi pico. This file is used as an argument when calling cmake and without it the project cannot be built."
    exit 1
fi

#prompt if build directory exists
if [ -d "$BUILD_DIR" ]; then
    read -p "Build directory '$BUILD_DIR' exists. Clean and rebuild? (y/n): " -n 1 -r
    echo
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        rm -rf "$BUILD_DIR"
    else
        echo "Build cancelled."
        exit 0
    fi
fi

#create and enter build directory
mkdir "$BUILD_DIR"
cd "$BUILD_DIR"

#run cmake and make
cmake .. -DCMAKE_TOOLCHAIN_FILE="$PICO_SDK_TOOLCHAIN_FILE"
make -j$(nproc)

echo "Build complete."
