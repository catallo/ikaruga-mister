#!/bin/sh
# port/sdkcase: Sega's headers by lower-case names (they include each other in any case, as on Windows), for
# the native build: the build searches port/include, match/include, the SDK's include.kn, then these.
K=${KUNOICHI:-${IKA_SDK:-$HOME/Downloads/romhacks/sdk}/x_kunoichi202/kunoichi202}
D=$(cd "$(dirname "$0")" && pwd)/sdkcase
mkdir -p "$D"
for d in include.kn include; do
    for f in "$K/$d"/*; do
        [ -f "$f" ] || continue
        l=$(basename "$f" | tr A-Z a-z)
        [ -e "$D/$l" ] || ln -s "$f" "$D/$l"
    done
done
