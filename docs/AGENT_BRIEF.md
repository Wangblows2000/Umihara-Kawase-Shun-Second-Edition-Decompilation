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
- Final report (short): matched functions, remaining with reason, new tricks
  and struct layouts worth adding to the guide.
