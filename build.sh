#!/bin/bash
# build.sh
#
# what this file does:
# this little script builds the project so nobody has to remember the cmake
# commands. running it with no arguments builds the app, running it with the
# word test also builds and runs our rule tests, and running it with the word
# clean throws the build folder away.
#
# how to use it:
#   ./build.sh          build the banking app
#   ./build.sh run      build the app and then start it
#   ./build.sh test     build and run the rule tests
#   ./build.sh clean    delete the build folder and start fresh

set -e
cd "$(dirname "$0")"

if [ "$1" == "clean" ]; then
    rm -rf build
    echo "the build folder is gone, run ./build.sh to build again"
    exit 0
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4

echo ""
echo "build finished, the program is at build/NovaBank"

if [ "$1" == "run" ]; then
    ./build/NovaBank
fi

if [ "$1" == "test" ]; then
    echo ""
    echo "running the rule tests"
    rm -rf build/testdata
    mkdir -p build/testdata
    cd build && ./NovaBankTests
fi
