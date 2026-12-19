#!/usr/bin/env bash

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
elif [ -d "/mnt/SDCARD/Emus/h700/PORTS.pak/PortMaster/" ]; then
  controlfolder="/mnt/SDCARD/Emus/h700/PORTS.pak/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"

get_controls

GAMEDIR=/$directory/ports/th08
BINARY=th08.${DEVICE_ARCH}

cd "$GAMEDIR" || exit 1

> "$GAMEDIR/launch.log" && exec > >(tee "$GAMEDIR/launch.log") 2>&1

mkdir -p "$GAMEDIR/cache"

missing=""
for f in th08.dat thbgm.dat; do
  [ -f "$GAMEDIR/$f" ] || missing="$missing $f"
done

if [ -n "$missing" ]; then
  pm_message "Missing Touhou 8 data files:$missing. Copy th08.dat and thbgm.dat from your own Touhou 8 v1.00d installation into $GAMEDIR."
  sleep 6
  pm_finish
  exit 1
fi

font=""
for f in fonts/NotoSansJP-Regular.ttf fonts/msgothic.ttc NotoSansJP-Regular.ttf msgothic.ttc; do
  if [ -f "$GAMEDIR/$f" ]; then
    font=1
    break
  fi
done

if [ -z "$font" ]; then
  pm_message "No Japanese font found. Put NotoSansJP-Regular.ttf in $GAMEDIR/fonts/ (or msgothic.ttc in $GAMEDIR/fonts/)."
  sleep 6
  pm_finish
  exit 1
fi

export LD_LIBRARY_PATH="$GAMEDIR/libs.${DEVICE_ARCH}:$LD_LIBRARY_PATH"
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

# Optional for builds with TH08_USE_FONTCONFIG=ON; the H700 release build
# resolves fonts/NotoSansJP-Regular.ttf (or fonts/msgothic.ttc) directly.
export FONTCONFIG_FILE="$GAMEDIR/fonts.conf"
export FONTCONFIG_PATH="$GAMEDIR"

if [ -n "$GPTOKEYB2" ]; then
  # Menu (Guide)+Start exits through the game's own clean-shutdown path
  # (guide=F12, start=Esc) so th08.cfg is written. Start and Back both map to
  # Esc (pause/menu). Keep gptokeyb2's force-kill hotkey away from Back.
  HOTKEY=l3 $GPTOKEYB2 "$BINARY" -c "$GAMEDIR/th08.ini" &
fi

pm_platform_helper "$GAMEDIR/$BINARY"

./"$BINARY"

pm_finish
