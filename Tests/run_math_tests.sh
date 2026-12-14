#!/bin/sh
# Builds and runs the GL-free unit tests with g++ (Linux/macOS/MinGW). Usage: sh run_math_tests.sh
set -e
cd "$(dirname "$0")"
C=../Common
g++ -std=c++11 -Wall -Wextra -O1 -I$C MathTests.cpp $C/GeometryUtils.cpp $C/LinearSolver.cpp $C/GridModel.cpp \
    $C/CircleRasterizer.cpp $C/CircleFitter.cpp $C/EllipseFitter.cpp $C/FitResult.cpp -o MathTests
./MathTests
