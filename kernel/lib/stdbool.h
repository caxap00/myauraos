#ifndef _STDBOOL_H
#define _STDBOOL_H

/* _Bool is a keyword in C99/C11/C17 and beyond; no typedef needed */
#ifndef __cplusplus
#define bool  _Bool
/* Do NOT define true/false here — doomtype.h defines them as enum values.
 * Defining them as macros would prevent the enum from using those names. */
#endif

#define __bool_true_false_are_defined 1

#endif /* _STDBOOL_H */
