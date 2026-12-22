#ifndef VARIABLES_H
#define VARIABLES_H

/* Globals shared across TUs. Keep sorted by address.
 *
 * gp-relative addressing rule (ASPSX): a variable is accessed via $gp only
 * in a TU that DEFINES it (tentative definition `T name;` -> .comm, size <= 8).
 * Everywhere else it is `extern` and accessed via %hi/%lo. So: never put a
 * definition in a header; TUs that use gp for a symbol define it locally. */

extern OTBUF gOrderingTables[];          /* ordering tables, 0x140 each */
extern DRAWENV gDrawEnvs[2];       /* draw environments (double buffer) */
extern DISPENV gDispEnvs[2];       /* display environments (double buffer) */

#endif /* VARIABLES_H */
