"""Apply the GCCDBG fprintf instrumentation to a pristine gcc-2.8.1 or
gcc-2.7.2.3 tree (argv[1])."""
import os, sys
os.chdir(sys.argv[1])


def sub(fn, old, new, cnt=1):
    s = open(fn).read()
    assert s.count(old) == cnt, (fn, old[:60], s.count(old))
    s = s.replace(old, new)
    open(fn, 'w').write(s)


HDR = r'''
#include <stdlib.h>
extern char *current_function_name;
#define DBG_ON(c) (getenv ("GCCDBG") && strchr (getenv ("GCCDBG"), c) \
  && (!getenv ("GCCDBG_FN") || !strcmp (getenv ("GCCDBG_FN"), current_function_name)))
'''
for fn in ['global.c', 'local-alloc.c', 'sched.c']:
    sub(fn, '#include "config.h"\n', '#include "config.h"\n#include <string.h>' + HDR)

sub('global.c', '''	      find_reg (allocno_order[i], HARD_CONST (0), 1, 0, 0);
	  }
    }
''', r'''	      find_reg (allocno_order[i], HARD_CONST (0), 1, 0, 0);
	  }
      if (DBG_ON ('g'))
	{
	  fprintf (stderr, "GLOBAL %s: ord pseudo refs live calls size pri -> hard\n",
		   current_function_name);
	  for (i = 0; i < max_allocno; i++)
	    {
	      int a = allocno_order[i], r = allocno_reg[a];
	      int pri = (((double) (floor_log2 (allocno_n_refs[a]) * allocno_n_refs[a])
			  / allocno_live_length[a]) * 10000 * allocno_size[a]);
	      fprintf (stderr, "  G%-3d r%-4d refs=%-3d live=%-4d calls=%-2d sz=%d pri=%-7d -> %d%s\n",
		       i, r, allocno_n_refs[a], allocno_live_length[a],
		       allocno_calls_crossed[a], allocno_size[a], pri,
		       reg_renumber[r],
		       REG_LIVE_LENGTH (r) < 0 ? " (skip)" : "");
	    }
	}
    }
''')

sub('local-alloc.c', '''  /* Now propagate the register assignments
     to the pseudo regs belonging to the qtys.  */
''', r'''  if (DBG_ON ('l') && next_qty > 0)
    {
      fprintf (stderr, "LOCAL %s block %d: ord qty regs refs birth death calls sz sugg/copysugg pri -> hard\n",
	       current_function_name, b);
      for (i = 0; i < next_qty; i++)
	{
	  int r;
	  q = qty_order[i];
	  fprintf (stderr, "  L%-3d q%-3d regs=", i, q);
	  for (r = qty_first_reg[q]; r >= 0; r = reg_next_in_qty[r])
	    fprintf (stderr, "r%d,", r);
	  fprintf (stderr, " refs=%d birth=%d death=%d calls=%d sz=%d sugg=%d/%d pri=%d -> %d\n",
		   qty_n_refs[q], qty_birth[q], qty_death[q],
		   qty_n_calls_crossed[q], qty_size[q],
		   qty_phys_num_sugg[q], qty_phys_num_copy_sugg[q],
		   (int) QTY_CMP_PRI (q), qty_phys_reg[q]);
	}
    }

  /* Now propagate the register assignments
     to the pseudo regs belonging to the qtys.  */
''')

PRI = r'''#define QTY_CMP_PRI(q)		\
  ((int) (((double) (floor_log2 (qty_n_refs[q]) * qty_n_refs[q] * qty_size[q]) \
	  / (qty_death[q] - qty_birth[q])) * 10000))
'''
if PRI in open('local-alloc.c').read():
    sub('local-alloc.c', PRI + '\nstatic int\nqty_compare (', '\nstatic int\nqty_compare (')
# (2.7.2 has no QTY_CMP_PRI; qty_compare computes the same value inline)
sub('local-alloc.c', 'static void\nblock_alloc (b)', PRI + '\nstatic void\nblock_alloc (b)')

sub('sched.c', '''      n_ready = new_ready;
      last_scheduled_insn = insn = ready[0];
''', r'''      n_ready = new_ready;
      if (DBG_ON ('s'))
	{
	  fprintf (stderr, "SCHED%d %s b%d T-%d pick %d | ready:", reload_completed ? 2 : 1, current_function_name, b, clock,
		   INSN_UID (ready[0]));
	  for (i = 0; i < n_ready; i++)
	    {
	      rtx t = ready[i], lk;
	      int cls = 0;
	      if (last_scheduled_insn)
		{
		  lk = find_insn_list (t, LOG_LINKS (last_scheduled_insn));
		  if (lk == 0 || insn_cost (t, lk, last_scheduled_insn) == 1)
		    cls = 3;
		  else if (REG_NOTE_KIND (lk) == 0)
		    cls = 1;
		  else
		    cls = 2;
		}
	      fprintf (stderr, " %d(p%d c%d l%d)", INSN_UID (t), INSN_PRIORITY (t),
		       cls, INSN_LUID (t));
	    }
	  fprintf (stderr, "\n");
	}
      last_scheduled_insn = insn = ready[0];
''')
# GCC 2.7.2 has the reg_live_length array instead of the REG_LIVE_LENGTH macro
# (the other anchors and names are the same in 2.7.2.3 and 2.8.1)
if 'define REG_LIVE_LENGTH' not in open('regs.h').read():
    sub('global.c', 'REG_LIVE_LENGTH (r) < 0', 'reg_live_length[r] < 0')
print("patched")
