#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p tests/output

gcc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -pthread main.c race.c car.c scheduler.c display.c weather.c -o race

printf '3\n50\n35\n' | ./race > tests/output/normal_race.txt
printf '3\n100\n35\n' | ./race > tests/output/larger_quantum.txt
printf '3\n20\n8\n' | ./race > tests/output/short_finish.txt

for f in tests/output/*.txt; do
  grep -q 'FINAL RESULTS' "$f"
  grep -q 'WINNER:' "$f"
done
printf 'Smoke tests completed. Review the logs in tests/output/.\n'
