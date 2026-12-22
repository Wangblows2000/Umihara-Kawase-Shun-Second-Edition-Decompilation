"""Replace the lvalue casts in GCC's obstack.h, which modern host compilers
reject (used by build_gcc.sh).   patch_obstack.py OBSTACK.h"""
import sys
p = sys.argv[1]
s = open(p).read()
reps = [
    ("*((void **)__o->next_free)++ = ((void *)datum);",
     "{ void **__p = (void **)__o->next_free; *__p = (void *)(datum); __o->next_free = (char *)(__p + 1); }"),
    ("*((int *)__o->next_free)++ = ((int)datum);",
     "{ int *__p = (int *)__o->next_free; *__p = (int)(datum); __o->next_free = (char *)(__p + 1); }"),
    ("(*((void **)(h)->next_free)++ = (void *)aptr)",
     "(*(void **)(h)->next_free = (void *)aptr, (h)->next_free += sizeof(void *))"),
    ("(*((int *)(h)->next_free)++ = (int)aint)",
     "(*(int *)(h)->next_free = (int)aint, (h)->next_free += sizeof(int))"),
    ("(*((char **)(h)->next_free)++ = (char *)aptr)",
     "(*(char **)(h)->next_free = (char *)aptr, (h)->next_free += sizeof(char *))"),
]
n = 0
for a, b in reps:
    n += s.count(a)
    s = s.replace(a, b)
open(p, 'w').write(s)
print(p, n, 'replacements')
