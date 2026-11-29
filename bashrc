ESCAN_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

escan() {
    local binary="$ESCAN_ROOT/build/escan"

    if [ ! -x "$binary" ]; then
        binary="$ESCAN_ROOT/escan"
    fi

    if [ ! -x "$binary" ]; then
        printf 'escan: binary not found, build it first: cmake -S %s -B %s/build && cmake --build %s/build\n' "$ESCAN_ROOT" "$ESCAN_ROOT" "$ESCAN_ROOT" >&2
        return 127
    fi

    "$binary" "$@"
}
