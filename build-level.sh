#!/bin/sh
# The whole level again: the mod's numbers, the .smsworld, the mod for the tests. ./build-level.sh   (first: python3 tools/creatures.py)
set -e
cd "$(dirname "$0")/tools" && mkdir -p /tmp/body/rec
[ -f ../src/level_data.h ] || true
python3 -W ignore data.py
python3 -W ignore export.py ../working-files/template.smsworld ../levels/foreign-body.smsworld
cd .. && g++ -std=c++11 -O2 -Isdk/include tests/play.cpp src/mp3.cpp -o /tmp/body/play
/tmp/body/play /tmp/body/ground.bin /tmp/body/rec reach
/tmp/body/play /tmp/body/ground.bin /tmp/body/rec
