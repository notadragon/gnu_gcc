/* The address of a string literal as an argument of an outlined
   assumption: the base of the address is a STRING_CST, not a decl.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */

int check (const char *);

void
f1 (void)
{
  const char *s = "m";
  __attribute__((assume (*s)));
}

void
f2 (void)
{
  const char *s = "message";
  __attribute__((assume (check (s))));
}

void
f3 (void)
{
  const char *s = "message" + 2;
  __attribute__((assume (check (s))));
}

static inline void
f4 (const char *s)
{
  __attribute__((assume (check (s))));
  __builtin_printf ("%s\n", s);
}

void
f5 (void)
{
  f4 ("message");
}
