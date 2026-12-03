#!/usr/bin/env bash
# Install the firmware on a Digilent Pmod ESP32.  Usage: ./flash_esp32_bin.sh [serial_port]
# Without a port, it lists the /dev/ttyUSB* devices and asks which to use.
set -euo pipefail

# On any exit, report a failure and pause so the message can be read.
finish() {
    status=$?
    if (( status != 0 )); then
        echo "FAILED (exit code $status). See the messages above." >&2
    fi
    sleep 5
}
trap finish EXIT

DIR="$(cd "$(dirname "$0")" && pwd)"
PORT="${1:-}"

IMAGE="$DIR/firmware_full.bin"
[[ -f "$IMAGE" ]] || { echo "Missing $IMAGE" >&2; exit 1; }

if [[ -z "$PORT" ]]; then
    shopt -s nullglob
    PORTS=(/dev/ttyUSB*)
    shopt -u nullglob

    if (( ${#PORTS[@]} == 0 )); then
        echo "No /dev/ttyUSB* devices found. Plug in the adapter, or run: $0 <port>" >&2
        exit 1
    fi

    echo "Serial ports found:"
    for i in "${!PORTS[@]}"; do
        dev="${PORTS[$i]}"
        # USB vendor, model and serial number from udev, if available.
        info="$(udevadm info --query=property --name="$dev" 2>/dev/null |
            grep -E '^ID_(VENDOR_FROM_DATABASE|VENDOR|MODEL|SERIAL_SHORT)=' |
            cut -d= -f2- | paste -sd ' ' - || true)"
        # No USB info: show the ls listing instead.
        [[ -n "$info" ]] || info="$(ls -l "$(dirname "$dev")" | grep -w "$(basename "$dev")" || true)"
        echo "$((i + 1))) $dev  [$info]"
    done

    while read -rp "Enter the number of the port to use: " choice; do
        if [[ "$choice" =~ ^[1-9][0-9]*$ ]] && (( choice <= ${#PORTS[@]} )); then
            PORT="${PORTS[choice - 1]}"
            break
        fi
        echo "Invalid choice, try again." >&2
    done
    [[ -n "$PORT" ]] || { echo "No port selected." >&2; exit 1; }
fi

if [[ ! -e "$PORT" ]]; then
    echo "No serial port at $PORT. Plug in the adapter, or run: $0 <port>" >&2
    exit 1
fi

# Use the .venv next to this script, creating it or installing esptool if needed.
PYTHON="$DIR/.venv/bin/python"
[[ -x "$PYTHON" ]] || python3 -m venv "$DIR/.venv"
if ! "$PYTHON" -m esptool write-flash --help > /dev/null 2>&1; then
    "$PYTHON" -m pip install 'esptool>=5'
fi

echo "Using $IMAGE"
echo "Connect the adapter to header J2. Set SW1.2 (BOOT) to ON, then press BTN1."
read -rp "Press [Enter] to flash..."

"$PYTHON" -m esptool --chip esp32 --port "$PORT" --baud 115200 \
    --before no-reset --after no-reset \
    write-flash 0x0 "$IMAGE"

echo "SUCCESS. Set SW1.2 (BOOT) to OFF, then press BTN1."
