import sys
p = sys.argv[1]
s = open(p).read()
s = s.replace("  subalign: 2\n", "  subalign: 2\n  ld_align_section_vram_end: False\n  ld_align_segment_vram_end: False\n  ld_bss_is_noload: True\n")
open(p, 'w').write(s)
