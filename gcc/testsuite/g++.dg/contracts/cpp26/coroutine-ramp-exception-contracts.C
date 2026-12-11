// A coroutine's precondition is evaluated before its frame is allocated,
// and when the ramp exits by an exception -- from the frame allocation, the
// promise's constructor, or get_return_object -- its postcondition is not
// evaluated, and everything the ramp made is destroyed in order.  -O0, where
// the exception's landing pads are the least optimized.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep (test_ramp_exceptions in EricWF's coroutine-contracts.cpp), where
// the exception was resumed from a slot in the freed frame.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -O0" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <coroutine>
#include <contracts>
#include <cstring>
#include <string>

std::string events;
void ev (const char *e) { events += e; events += ';'; }
void handle_contract_violation (const std::contracts::contract_violation &)
{ ev ("violation"); }

const char *throw_at = "";
void step (const char *e) { ev (e); if (!strcmp (throw_at, e)) throw 42; }
bool check (const char *e) { ev (e); return true; }

struct Param
{
  bool is_copy = false;
  int value = 1;
  Param () { ev ("Param()"); }
  Param (Param &&o) : is_copy (true), value (o.value)
  { o.value = -1; ev ("Param(move)"); }
  ~Param () { ev (is_copy ? "~Param(copy)" : "~Param()"); }
};

struct Task
{
  struct promise_type
  {
    promise_type () { step ("promise()"); }
    ~promise_type () { ev ("~promise()"); }
    Task get_return_object ()
    {
      step ("get_return_object");
      return Task (std::coroutine_handle<promise_type>::from_promise (*this));
    }
    std::suspend_always initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
    void *operator new (std::size_t n)
    { step ("alloc"); return ::operator new (n); }
    void operator delete (void *p) { ev ("dealloc"); ::operator delete (p); }
  };
  std::coroutine_handle<promise_type> h;
  explicit Task (std::coroutine_handle<promise_type> h) : h (h)
  { ev ("Task()"); }
  Task (Task &&) = delete;
  ~Task () { ev ("~Task()"); if (h) h.destroy (); }
  bool valid () const { return (bool) h; }
};

__attribute__((noinline)) Task
lazy (Param p, const int &x)
  pre (check ("pre") && p.value == 1 && x == 1)
  post (r: check ("post") && r.valid () && x == 1)
{
  co_await std::suspend_always {};
}

void
run (const char *at, const char *expect)
{
  int one = 1;
  throw_at = at;
  events.clear ();
  try { Task t = lazy (Param (), one); ev ("returned"); }
  catch (int) { ev ("caught"); }
  throw_at = "";
  if (events != expect)
    __builtin_abort ();
}

int
main ()
{
  run ("alloc", "Param();pre;alloc;~Param();caught;");
  run ("promise()",
       "Param();pre;alloc;Param(move);promise();~Param(copy);dealloc;"
       "~Param();caught;");
  run ("get_return_object",
       "Param();pre;alloc;Param(move);promise();get_return_object;"
       "~promise();~Param(copy);dealloc;~Param();caught;");
  run ("",
       "Param();pre;alloc;Param(move);promise();get_return_object;Task();"
       "post;~Param();returned;~Task();~promise();~Param(copy);dealloc;");
}
