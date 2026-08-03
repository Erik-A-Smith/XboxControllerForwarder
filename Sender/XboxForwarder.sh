#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SELECTED_CONTROLLER_FILE="$SCRIPT_DIR/.selected_controller"

has_device_arg=false
has_config_arg=false
force_select=false
forwarded_args=()

for arg in "$@"; do
    case "$arg" in
        --device)
            has_device_arg=true
            forwarded_args+=("$arg")
            ;;
        --select)
            force_select=true
            ;;
        --config)
            has_config_arg=true
            forwarded_args+=("$arg")
            ;;
        *)
            forwarded_args+=("$arg")
            ;;
    esac
done

if [[ "$has_config_arg" == false && -r "$SCRIPT_DIR/controller.yaml" ]]; then
    forwarded_args=(--config "$SCRIPT_DIR/controller.yaml" "${forwarded_args[@]}")
fi

select_controller() {
    local devices=()
    shopt -s nullglob
    devices=(/dev/input/js*)
    shopt -u nullglob

    if [[ ${#devices[@]} -eq 0 ]]; then
        echo "No joystick devices found at /dev/input/js*." >&2
        echo "Connect a controller and try again." >&2
        exit 1
    fi

    echo "Available controllers:"
    local index=1
    local device
    for device in "${devices[@]}"; do
        local name_file="/sys/class/input/$(basename "$device")/device/name"
        local name="Unknown Controller"
        if [[ -r "$name_file" ]]; then
            name="$(<"$name_file")"
        fi

        echo "  $index) $device - $name"
        index=$((index + 1))
    done

    local selection
    read -rp "Select controller [1-${#devices[@]}]: " selection

    if ! [[ "$selection" =~ ^[0-9]+$ ]] || (( selection < 1 || selection > ${#devices[@]} )); then
        echo "Invalid selection: $selection" >&2
        exit 1
    fi

    local selected="${devices[$((selection - 1))]}"
    printf '%s\n' "$selected" > "$SELECTED_CONTROLLER_FILE"
    echo "Stored controller selection: $selected"
}

if [[ "$has_device_arg" == false ]]; then
    if [[ "$force_select" == true || ! -r "$SELECTED_CONTROLLER_FILE" ]]; then
        select_controller
    fi

    selected_controller="$(<"$SELECTED_CONTROLLER_FILE")"
    if [[ ! -e "$selected_controller" ]]; then
        echo "Stored controller no longer exists: $selected_controller" >&2
        select_controller
        selected_controller="$(<"$SELECTED_CONTROLLER_FILE")"
    fi

    forwarded_args=(--device "$selected_controller" "${forwarded_args[@]}")
fi

make -C "$SCRIPT_DIR"
"$SCRIPT_DIR/build/xbox-forwarder" "${forwarded_args[@]}"
