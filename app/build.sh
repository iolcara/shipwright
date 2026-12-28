#!/bin/bash
# Tests the crew, the measuring and the app, then builds Shipwright.app next to this file. Run: ./build.sh && open Shipwright.app
set -e
cd "$(dirname "$0")"
parts="../meter.cpp ../crew.cpp ../contest.cpp canvas.cpp art.cpp scene.cpp app.cpp"
flags="-std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -pthread"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT  # clean up, even if something fails
c++ $flags ../meter.cpp ../crew.cpp ../contest.cpp ../test.cpp -o "$work/core_test"
"$work/core_test"
c++ $flags $parts test_app.cpp -o "$work/app_test"
"$work/app_test"

# Build it out of sight, so a failed build never leaves half an app behind
new="$work/Shipwright.app/Contents"
mkdir -p "$new/MacOS" "$new/Resources"
c++ $flags -fobjc-arc $parts main.mm -framework Cocoa -o "$new/MacOS/Shipwright"
cp Info.plist "$new/"
cp Shipwright.icns "$new/Resources/"
rm -rf Shipwright.app
mv "$work/Shipwright.app" .
echo "Built Shipwright.app"
