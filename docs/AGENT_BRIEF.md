# Worker brief (decompilation agents)

Project: /home/user/umihara — matching decompilation of Umihara Kawase Shun
Second Edition (SLPS_025.49, PS1, MIPS R3000, GCC 2.8.1 + ASPSX emulation).
Read docs/DECOMP_GUIDE.md first.

Rules:
- Edit only the TUs you were given (`src/<tu>.c`) and their
  `asm/nonmatchings/<tu>/` dirs. Never edit tools/, include/, docs/, Makefile,
  funcs.txt, tus.txt, ref/, other TUs. Never run make or git.
- Scratch files: your own dir under /tmp/claude-0/s/384386846328/scratchpad/<agent>/.
- Verify: from /home/user/umihara, `python3 tools/fdiff.py <func> src/<tu>.c`
  must print MATCH with no "RODATA DIFF".
  `python3 tools/nmdiff.py src/<tu>.c <func>` diffs the C inside a
  `#ifdef NON_MATCHING` block (fdiff alone tests the asm branch there).
  `python3 tools/promote.py src/<tu>.c` promotes NON_MATCHING blocks that now
  match and deletes their .s files.
- A file may only contain matching C, `#ifdef NON_MATCHING <C> #else
  INCLUDE_ASM(...) #endif`, or INCLUDE_ASM. Never leave non-matching C active
  (it shifts the whole binary). Delete the .s of every function you match,
  and of rodata your C now emits.
- Before finishing: fdiff every function in your TUs.
- Library objects (`src/lib/<lib>_<addr>.c`) build with the library profile
  automatically (GCC 2.7.2 -O2 -G0, as -O2, 16-byte object padding; see
  docs/LIBS.md, which has matching C for 15 functions). Hand-written asm
  objects (BIOS stubs, syscalls, src/lib/asm/*.s) stay asm. Library rodata
  is still in asm/lib/rodata.s: a function whose C would emit rodata
  (strings, switch tables, const tables) can only be matched by referencing
  the existing symbol (`extern char D_xxx[]`), not by a literal.
- Final report (short): matched functions, remaining with reason, new tricks
  and struct layouts worth adding to the guide.
