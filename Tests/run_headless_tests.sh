#!/bin/sh
# Builds the REAL Canvas / MyCanvas code of both problems against a recording fake of GLUT
# (Tests/Headless/stub_glut.h) and drives it with simulated mouse and keyboard events.
# No window or GPU needed. Usage: sh run_headless_tests.sh   (needs g++)
STATUS=0
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$HERE/.."
OUT="$(mktemp -d)"
for P in 1 2; do
  if [ $P = 1 ]; then DIR="$ROOT/Problem1_CircleRasterization"; else DIR="$ROOT/Problem2_BestFitCircle"; fi
  B="$OUT/p$P"; mkdir -p "$B"
  # Copy all shared sources EXCEPT the real (Windows) glut.h, then add the fake one.
  for f in "$ROOT"/Common/*.cpp "$ROOT"/Common/*.h; do
    [ "$(basename "$f")" = "glut.h" ] || cp "$f" "$B/"
  done
  cp "$DIR/MyCanvas.cpp" "$DIR/MyCanvas.h" "$B/"
  cp "$HERE/Headless/stub_glut.h" "$B/glut.h"
  cp "$HERE/Headless/headless_common.h" "$HERE/Headless/headless_p$P.cpp" "$B/"
  sed -i 's/#include "stub_glut.h"/#include "glut.h"/' "$B/headless_p$P.cpp"
  g++ -std=c++11 -Wall -Wextra -O1 -I"$B" "$B/headless_p$P.cpp" "$B/MyCanvas.cpp" "$B/Canvas.cpp" "$B/GeometryUtils.cpp" \
      "$B/LinearSolver.cpp" "$B/GridModel.cpp" "$B/CircleRasterizer.cpp" "$B/CircleFitter.cpp" "$B/EllipseFitter.cpp" \
      "$B/FitResult.cpp" -o "$B/headless_p$P"
  echo "=== Problem $P ==="
  "$B/headless_p$P" || STATUS=1
done
rm -rf "$OUT"
exit $STATUS
