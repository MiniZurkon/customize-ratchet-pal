set -e
rm -f csrc/a.bin
gcc -Os -mabi=ms -ffreestanding -fpie -fvisibility=hidden -mno-red-zone -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -Wall -Wextra -Isrc/OpenRAC/sdk/include -c csrc/courier_armor.c -o csrc/a.o -fno-builtin
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/courier_eyewear.c -o csrc/b.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/more_looks.c -o csrc/c.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/scarf.c -o csrc/d.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/sway.c -o csrc/e.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/cane.c -o csrc/f.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/files.c -o csrc/g.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -O2 -fno-tree-loop-distribute-patterns -c csrc/figure.c -o csrc/h.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -O2 -fno-tree-loop-distribute-patterns -c csrc/wardrobe.c -o csrc/i.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/void.c -o csrc/j.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/dusk.c -o csrc/k.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/cape.c -o csrc/l.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/sleeves.c -o csrc/m.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/vow.c -o csrc/n.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/stoke.c -o csrc/o.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/clock.c -o csrc/p.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/wings.c -o csrc/q.o
gcc $(grep -oE '\-Os.*include ' csrc/build.sh | head -1) -fno-builtin -c csrc/monkey.c -o csrc/r.o
for o in a b c d e f g h i j k l m n o p q r; do if readelf -r csrc/$o.o | grep -E 'R_X86_64_32'; then echo ABSOLUTE ADDRESS; exit 1; fi; done
ld -static -q -T csrc/link.ld csrc/a.o csrc/b.o csrc/c.o csrc/d.o csrc/e.o csrc/f.o csrc/g.o csrc/h.o csrc/i.o csrc/j.o csrc/k.o csrc/l.o csrc/m.o csrc/n.o csrc/o.o csrc/p.o csrc/q.o csrc/r.o -o csrc/a.elf 2>&1 | grep -v "RWX\|executable stack\|NOTE" || true
if readelf -S -W csrc/a.elf | sed 's/^ *\[ *[0-9]*\] *//' | awk '$1 ~ /^\.(data|got)/ && $5 != "000000" {f=1} END {exit !f}'; then echo STRAY DATA; rm -f csrc/a.bin; exit 1; fi
objcopy -O binary -j .text csrc/a.elf csrc/a.bin; nm csrc/a.elf; ls -l csrc/a.bin; readelf -S csrc/a.elf | grep -E "text|bss|data|got"; readelf -r csrc/a.elf
