#!/bin/sh
# run.sh [parity|crash|fault|kms]...: test the dwl built in this folder against the installed one.
# Every session is private and has no real screen or input: it never touches the running desktop.
#   parity  same input to both: screens, status, sizes, focus, clipboard, input method, capture
#   crash   rough random sessions, and badly behaved clients, in the new one
#   fault   a slow status reader, and a display that refuses a third of all frames, in the new one;
#           and make -B, which must leave config.h alone
#   kms     parity on two virtual displays with hardware cursors, in a VM (needs /dev/kvm)
# Default: parity crash fault. OLD= another binary to compare with. SEEDS="1 2" other random sessions.
set -u
case ${OLD:=/usr/local/bin/dwl} in /*) ;; *) OLD=$PWD/$OLD ;; esac
TESTS=$(cd "$(dirname "$0")" && pwd) && cd "$TESTS" || exit 1
export TESTS; unset WAYLAND_DISPLAY DISPLAY LD_LIBRARY_PATH
O=$TESTS/out bad=0

fresh() { rm -rf "${O:?}/${1:?}"; mkdir -p "$O/$1/shots" "$O/$1/run"; chmod 700 "$O/$1/run"; }

# session DWL NAME CLIENT ARGS...: run CLIENT in a private two-screen dwl, results in out/NAME
session() {
	d=$O/$1 o=$O/$2; fresh "$2"; shift 2
	cat >"$o/go" <<IN
exec 3<&0; cat <&3 >"$o/status" & exec 3<&-
sleep 0.3
"$O/"$* >"$o/log" 2>"$o/err"
kill -TERM \$PPID
IN
	env XDG_RUNTIME_DIR="$o/run" WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 \
		WLR_HEADLESS_OUTPUTS=2 STATUS="$o/status" SHOTS="$o/shots" ${ENV:-} \
		timeout --foreground -k 5 "${TMO:-120}" "$d" -s "exec sh '$o/go'" >/dev/null 2>"$o/dwl.err"
}
result() { # RC TEXT
	if [ "$1" = 0 ]; then echo "PASS $2"; else echo "FAIL $2"; bad=1; fi
}
compare() { # NAME...: old against new
	for n in "$@"; do
		case $n in capture) any=--any-order ;; *) any= ;; esac
		r=$(python3 compare.py $any "$O/$n-old" "$O/$n-new" 2>&1); result $? "$r"
	done
}
finished() { [ "$(tail -n 1 "$O/$1/log" 2>/dev/null)" = done ]; }

parity() {
	for v in old new; do
		session $v script-$v session 1 script & session $v x11-$v session 4 x80 &
		session $v ime-$v ime 1 x & session $v capture-$v capture & session $v clipboard-$v clipboard &
	done; wait
	l="script x11 ime capture"
	for s in ${SEEDS:-31 32}; do
		for v in old new; do
			session $v seed$s-$v session $s 100 & ENV=HARD=1 session $v rough$s-$v session $s 60 &
		done; wait; l="$l seed$s rough$s"
	done
	compare $l
	finished clipboard-new && ! grep -q 'SCREENSHOT FAILED' "$O/clipboard-new/log" &&
		cmp -s "$O/clipboard-old/log" "$O/clipboard-new/log"
	result $? "clipboard: $(grep -c '^--' "$O/clipboard-new/log") situations"
}
crash() {
	for s in ${SEEDS:-5 6 7}; do ENV=HARD=1 session new hard$s session $s x120 & done; wait
	for s in ${SEEDS:-5 6 7}; do
		finished hard$s; result $? "rough session $s: $(grep -c '^==' "$O/hard$s/log") steps"
	done
	cases=$("$O/abuse"); i=0; while [ $i -lt $cases ]; do
		TMO=25 session new abuse$i abuse $i & i=$((i + 1)); [ $((i % 8)) = 0 ] && wait
	done; wait
	i=0 dead=; while [ $i -lt $cases ]; do
		grep -qx alive "$O/abuse$i/log" || dead="$dead $i"; i=$((i + 1))
	done
	[ "${cases:-0}" -gt 0 ] && [ -z "$dead" ]; result $? "$cases badly behaved clients${dead:+, failed at$dead}"
}
fault() {
	fresh config; cp ../Makefile ../config.mk ../config.def.h "$O/config" && echo mine >"$O/config/config.h"
	make -s -B -C "$O/config" config.h && [ "$(cat "$O/config/config.h")" = mine ]
	result $? "make -B keeps config.h"
	fresh slow
	env OUT="$O/slow/log" XDG_RUNTIME_DIR="$O/slow/run" WLR_BACKENDS=headless \
		WLR_LIBINPUT_NO_DEVICES=1 \
		timeout --foreground -k 5 20 "$O/new" -s "exec python3 '$TESTS/status.py'" >/dev/null 2>"$O/slow/dwl.err"
	grep -q ' 0 torn lines, last title arrived' "$O/slow/log"
	result $? "slow status reader: $(cat "$O/slow/log")"
	session new refused-old session 31 60 &
	ENV="LD_PRELOAD=$O/refuse.so" session new refused-new session 31 60 & wait
	compare refused; n=$(sed -n 's/^refused //p' "$O/refused-new/dwl.err" | tail -n 1)
	[ "${n:-0}" -gt 0 ]; result $? "display refused ${n:-0} frames"
}
kms() {
	for v in old new; do fresh kms-$v; ./vm.sh $v kms-$v session 51 80 & done; wait
	compare kms
}

for c in grim wlr-randr wlopm wl-copy wl-paste Xwayland python3; do
	command -v $c >/dev/null || { echo "$c is missing"; exit 1; }
done
python3 -c 'import PIL' || exit 1
stop() { # all children of $1: freeze each, so that it starts nothing new, then its own, then kill
	for c in $(pgrep -P "$1"); do
		kill -STOP "$c"; (stop "$c"); kill -KILL "$c"
	done 2>/dev/null
}
trap 'trap "" INT TERM HUP; stop $$; exit 130' INT TERM HUP # ends the private sessions too

make -s -C .. dwl && make -s all || exit 1
cp "$OLD" out/old && cp ../dwl out/new || exit 1
for t in ${*:-parity crash fault}; do
	case $t in parity|crash|fault|kms) echo "-- $t"; $t ;; *) sed -n '2,8p' run.sh; exit 2 ;; esac
done
exit $bad
