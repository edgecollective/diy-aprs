#!/usr/bin/env bash
# Flashes ready-made firmware onto the Heltec V3. Needs no internet connection.
#   ./flash.sh                    choose from the saved firmware
#   ./flash.sh NAME               flash the firmware in the folder NAME
#   ./flash.sh --list             show what is available
#   ./flash.sh --erase [NAME]     wipe the whole board first, including settings
#   ./flash.sh --port /dev/ttyUSB1 [NAME]
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
TOOL=${ESPTOOL:-./tool/esptool}
[ -x "$TOOL" ] || TOOL=$(command -v esptool || true)
name=; port=; erase=no

die() { echo "$*" >&2; exit 1; }

while [ $# -gt 0 ]; do
  case $1 in
    --list) for d in */SHA256SUMS; do [ -f "$d" ] || die "No firmware saved here yet."; d=${d%/*}; echo "$d"; sed 's/^/    /' "$d/about.txt" 2>/dev/null || true; done; exit ;;
    --erase) erase=yes ;;
    --port) [ $# -gt 1 ] || die "--port needs a name, such as /dev/ttyUSB0"; port=$2; shift ;;
    -h|--help) sed -n '2,7s/^# \{0,1\}//p' "$0"; exit ;;
    -*) die "Unknown option $1. Try ./flash.sh --help" ;;
    *) name=${1%/} ;;
  esac
  shift
done

[ -n "$TOOL" ] || die "esptool is missing. Put it in the tool folder next to this script."
if [ -z "$name" ]; then
  names=()
  for d in */SHA256SUMS; do [ ! -f "$d" ] || names+=("${d%/*}"); done
  case ${#names[@]} in
    0) die "No firmware saved here yet." ;;
    1) name=${names[0]} ;;
    *) for i in "${!names[@]}"; do
         echo "$((i + 1))) ${names[i]}"
         sed 's/^/       /' "${names[i]}/about.txt" 2>/dev/null || true
       done
       read -r -p "Which one? [1-${#names[@]}] " n || true
       [[ ${n:-} =~ ^[1-9]$ ]] && ((n <= ${#names[@]})) || die "Nothing was flashed."
       name=${names[n - 1]}; echo ;;
  esac
fi
[ -f "$name/SHA256SUMS" ] || die "No firmware called '$name'. Try ./flash.sh --list"
for f in bootloader partitions boot_app0 firmware; do
  [ -f "$name/$f.bin" ] || die "$name/$f.bin is missing. Nothing was flashed."
done
(cd "$name" && sha256sum --check --strict --quiet SHA256SUMS) || die "The files in '$name' are damaged. Nothing was flashed."

if [ -z "$port" ]; then
  shopt -s nullglob
  ports=(/dev/ttyUSB* /dev/ttyACM*)
  case ${#ports[@]} in
    0) die "No board found. Plug in the Heltec with a USB cable that carries data, then try again." ;;
    1) port=${ports[0]} ;;
    *) echo "More than one USB device is connected:"; ls -l /dev/serial/by-id 2>/dev/null | sed -n 's/.* \(.*\) -> .*\/\(.*\)/  \/dev\/\2  \1/p'
       die "Choose one, for example: ./flash.sh --port ${ports[0]} $name" ;;
  esac
fi
[ -e "$port" ] || die "$port isn't there. Is the Heltec plugged in?"
[ -w "$port" ] || die "You don't have permission to use $port. Run: sudo usermod -aG dialout \$USER   then log out and back in."

echo "Firmware: $name"
sed 's/^/    /' "$name/about.txt" 2>/dev/null || true
echo "Board:    $port"
echo
echo "This replaces the firmware on that board."
[ $erase = no ] || echo "It also ERASES everything else on it, including saved settings."
echo "Unplug the headset from the radio first."
read -r -p "Flash it? [y/N] " answer || true
[[ ${answer:-} == [yY]* ]] || die "Nothing was flashed."

# Another program reading the port ruins a flash. Some, such as Reticulum's rnsd,
# only open it every few seconds, so watch for a while.
port_user() {
  local i pid
  command -v fuser >/dev/null || return 0
  for ((i = 0; i < 32; i++)); do
    pid=$(fuser "$port" 2>/dev/null | awk '{print $1}') || true
    if [ -n "$pid" ]; then ps -o comm= -p "$pid" || echo "process $pid"; return 0; fi
    sleep 0.25
  done
}
echo "Checking that nothing else is using $port..."
user=$(port_user)
if [ -n "$user" ]; then
  [ "$user" != rnsd ] || echo "Reticulum is using the Heltec. To stop it: systemctl --user stop reticulum" >&2
  die "The program '$user' is using $port. Close it and try again. Nothing was flashed."
fi

run() { "$TOOL" --chip esp32s3 --port "$port" --baud 460800 "$@"; }
args=(); [ $erase = no ] || args=(--erase-all)
if run write-flash "${args[@]}" 0x0 "$name/bootloader.bin" 0x8000 "$name/partitions.bin" \
     0xe000 "$name/boot_app0.bin" 0x10000 "$name/firmware.bin"; then
  echo; echo "Done. The Heltec is restarting with $name."
else
  echo
  die "Flashing FAILED. Close any program using $port. Then hold PRG, tap RST, release PRG, and run this again."
fi
