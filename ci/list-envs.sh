#!/usr/bin/env bash
# Prints a GitHub Actions matrix (JSON) with one entry per envs/<ENV>.
#
# Flags are marker files inside the env directory:
#   envs/<ENV>/.ci-optional   -> job runs, but a failure does not fail the workflow
#   envs/<ENV>/.ci-skip       -> env is not tested in CI at all
set -euo pipefail

cd "$(dirname "$0")/.."

entries=()
for dir in envs/*/; do
  [ -d "$dir" ] || continue
  env_name=$(basename "$dir")
  [ -e "$dir/.ci-skip" ] && continue
  optional=false
  [ -e "$dir/.ci-optional" ] && optional=true
  entries+=("$(jq -cn --arg env "$env_name" --argjson opt "$optional" \
    '{env: $env, optional: $opt}')")
done

if [ ${#entries[@]} -eq 0 ]; then
  echo "No environments found under envs/" >&2
  exit 1
fi

printf '%s\n' "${entries[@]}" | jq -sc '{include: .}'
