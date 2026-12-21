#!/bin/sh
cd "$(dirname "$0")/.." || exit 1
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
export HOME="$D/home" DISPLAY=:77
mkdir -p "$HOME/watched/deep" "$HOME/Desktop" "$D/fb" "$D/share" "$D/o"
echo hello > "$D/share/hello.txt"
touch "$HOME/Desktop/film.mp4"
bad=0
want() {
    i=0
    while ! grep -qxF "$1" "$D/log" && [ $i -lt 16 ]; do sleep 0.05; i=$((i + 1)); done
    if grep -qxF "$1" "$D/log"; then echo "ok    $1"; else echo "FAIL  $1"; bad=1; fi
}
at() { xdotool mousemove $((X + $1)) $((Y + $2)); sleep 0.05; }
click() { at "$1" "$2"; xdotool click 1; sleep 0.1; }
key() { xdotool key "$1"; sleep 0.1; }
same() {
    rm -f "$HOME/canvas.png"
    xdotool mousemove 990 690
    key ctrl+s
    sleep 0.3
    if r=$("$D/app" --screen "$D/fb/Xvfb_screen0" "$HOME/canvas.png" "$X" "$Y"); then echo "ok    $1: $r"; else echo "FAIL  $1: $r"; bad=1; fi
}
ls ./*.c linux/*.c tests/linux.c | xargs -P 6 -I{} sh -c 'cc -std=c11 -O2 '"$FLAGS"' -I. -DAPP_NAME="\"nessc Test\"" -c {} -o '"$D"'/o/$(basename {}).o' || exit 1
cc $FLAGS "$D"/o/*.o -o "$D/app" -lm -lpthread || exit 1
Xvfb :77 -screen 0 1000x700x24 -fbdir "$D/fb" $XARGS >/dev/null 2>&1 &
XV=$!
sleep 1
openbox >/dev/null 2>&1 &
sleep 0.5
$RUNNER "$D/app" > "$D/log" 2>&1 &
want ready
X=0 Y=0 i=0
while [ "$X$Y" = 00 ] && [ $i -lt 50 ]; do
    sleep 0.1
    i=$((i + 1))
    W=$(xdotool search --name '^nessc Test$' | tail -1)
    [ -z "$W" ] || eval "$(xdotool getwindowgeometry --shell "$W")"
done
sleep 0.3
echo "      window at $X,$Y"
want "trash 0"
want "trash again -1"
[ -f "$HOME/.local/share/Trash/files/old file é.txt" ] && grep -q '^Path=/.*/old%20file%20%C3%A9.txt$' "$HOME/.local/share/Trash/info/old file é.txt.trashinfo" && echo "ok    the file is in the trash" || { echo "FAIL  the file is not in the trash"; bad=1; }
want "resource 1"
want "jpeg 640x361"
same "first frame"
click 60 80; want "count 1"
click 60 80; want "count 2"
at 66 126; xdotool mousedown 1; at 116 126; xdotool mouseup 1; want "level 0.50"
same "after clicks and a slider"
key ctrl+n; want "menu 1"
key ctrl+BackSpace; want "menu 3"
key ctrl+shift+j; want "menu 9"
click 24 12; click 60 60; want "menu 2"
key F10; key Down; key Return; [ "$(grep -c '^menu 1$' "$D/log")" = 2 ] && echo "ok    F10 opens the menu bar" || { echo "FAIL  F10"; bad=1; }
key ctrl+c; key ctrl+v; want "pasted 400000 xxxxxxxxxxxxxxxxxxxx"
[ "$(xclip -selection clipboard -o | wc -c)" = 400000 ] && echo "ok    another app reads 400000 bytes" || { echo "FAIL  another app reads the clipboard"; bad=1; }
key ctrl+p; key ctrl+t; want "picture 640x361"
xclip -selection clipboard -t image/png -o > "$D/other.png"; cmp -s "$D/other.png" "$HOME/clip.png" && echo "ok    another app reads the picture" || { echo "FAIL  another app reads the picture"; bad=1; }
head -c 900000 /dev/zero | tr '\0' 'y' | xclip -selection clipboard; key ctrl+v; want "pasted 900000 yyyyyyyyyyyyyyyyyyyy"
xclip -selection clipboard -t image/png "$D/other.png"; rm "$HOME/clip.png"; key ctrl+t; [ "$(grep -c '^picture 640x361$' "$D/log")" = 2 ] && echo "ok    a picture from another app" || { echo "FAIL  a picture from another app"; bad=1; }
xdotool type 'ab'; key Greek_alpha; key Return; want "typed abα"; want "key insertNewline:"
touch "$HOME/watched/deep/a"; want "files changed"
click 160 80; sleep 0.2; key Escape; want "alert 1"
click 160 80; sleep 0.2; key Return; want "alert 0"
click 260 80; sleep 0.3; key Down; key Return; key Down; key Return; want "open film.mp4"
same "after dialogs"
xdotool windowsize "$W" 620 420; sleep 0.4
same "after resizing"
A=$(pgrep -f "$D/app" | head -1); a=$(cut -d' ' -f14,15 "/proc/$A/stat"); sleep 3; b=$(cut -d' ' -f14,15 "/proc/$A/stat"); [ "$a" = "$b" ] && echo "ok    no processor time in 3 idle seconds" || { echo "FAIL  idle time went from $a to $b ticks"; bad=1; }
key ctrl+e; sleep 0.8; [ "$(pgrep -f "$D/app" | wc -l)" = 2 ] && echo "ok    a second window" || { echo "FAIL  a second window"; bad=1; }
xdotool search --name '^nessc Test$' | while read -r w; do xdotool windowfocus "$w"; sleep 0.2; xdotool key ctrl+w; sleep 0.2; done
sleep 0.3
pgrep -f "$D/app" >/dev/null && { echo "FAIL  the windows did not close"; bad=1; } || echo "ok    the windows closed"
grep -iE "sanitizer|runtime error" "$D/log" && bad=1
kill $XV
[ $bad = 0 ] || { echo "--- log"; cat "$D/log"; }
exit $bad
