// The address of a string literal as an argument of an outlined
// assumption: the base of the address is a STRING_CST, not a decl.
// { dg-do compile { target c++23 } }
// { dg-options "-O2" }

bool check (const char *);

static inline void
f (const char *s)
{
  [[assume (check (s))]];
  __builtin_printf ("%s\n", s);
}

void
g ()
{
  f ("message");
}

void
h ()
{
  const char *s = "m";
  [[assume (*s)]];
}
