# After each step in the VM: hardware cursor positions, and the CRC of what each display shows
D=/sys/kernel/debug/dri/0
awk '/^plane/{n++} /crtc=/{c=$1} /crtc-pos/&&n%2==0{print "hwcursor", c, (c ~ /null/ ? "" : $1)}' $D/state
for i in 0 1; do
	echo "crc$i $(timeout 0.4 dd if=$D/crtc-$i/crc/data bs=4096 count=2 2>/dev/null | tr -d '\0' |
		grep 0x | tail -n 1 | cut -d' ' -f2)"
done
