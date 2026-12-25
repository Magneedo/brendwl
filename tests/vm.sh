#!/bin/sh
# vm.sh old|new NAME CLIENT ARGS...: like session() in run.sh, but as root in a VM that runs this
# machine's kernel with two virtual KMS displays. run.sh has emptied out/NAME and set $TESTS.
d=$TESTS/out/$1 o=$TESTS/out/$2; shift 2; mkdir -p "$o/root/bin" "$o/root/mod"
f=$(find "/usr/lib/modules/$(uname -r)/kernel" -name 'vkms.ko*' | head -n 1)
case $f in *.zst) zstd -qdf "$f" -o "$o/root/mod/vkms.ko" ;; *) cp "$f" "$o/root/mod/" ;; esac
cp /usr/bin/busybox "$o/root/bin/"; cp vm-init "$o/root/init"
printf 'TESTS="%s" o="%s" d="%s" client="%s"\n' "$TESTS" "$o" "$d" "$*" >"$o/root/env"
(cd "$o/root" && find . | cpio -o -H newc 2>/dev/null | gzip) >"$o/init.gz"
cd "$o" || exit 1 # a socket's full path could be too long
/usr/lib/virtiofsd --socket-path=usr.sock --shared-dir /usr --sandbox none --readonly 2>/dev/null & a=$!
/usr/lib/virtiofsd --socket-path=tests.sock --shared-dir "$TESTS" --sandbox none 2>/dev/null & b=$!
i=0; while [ ! -S usr.sock ] || [ ! -S tests.sock ]; do
	sleep 0.05; i=$((i + 1)); [ $i -lt 100 ] || break
done
timeout --foreground -k 5 100 qemu-system-x86_64 -enable-kvm -cpu host -smp 2 -m 2G \
	-nographic -no-reboot -nodefaults -serial file:"$o/console" \
	-object memory-backend-memfd,id=m,size=2G,share=on -numa node,memdev=m \
	-chardev socket,id=c1,path=usr.sock -device vhost-user-fs-pci,chardev=c1,tag=usr \
	-chardev socket,id=c2,path=tests.sock -device vhost-user-fs-pci,chardev=c2,tag=tests \
	-kernel "${KERNEL:-/boot/vmlinuz-linux}" -initrd "$o/init.gz" -append 'console=ttyS0 quiet panic=-1'
kill $a $b 2>/dev/null; wait
