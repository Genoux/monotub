#include "domain/duty_rest.h"

#include <cassert>
#include <cstdio>

int main() {
  assert(ventRestRemainingMs(5000, 0, 90) == 0);
  assert(ventRestRemainingMs(100000, 100000, 90) == 90000);
  assert(ventRestRemainingMs(150000, 100000, 90) == 40000);
  assert(ventRestRemainingMs(190000, 100000, 90) == 0);
  assert(ventRestRemainingMs(500000, 100000, 90) == 0);
  // millis() wraps after ~49.7 days of uptime.
  assert(ventRestRemainingMs(10000, 0xFFFFFFFFU - 9999U, 90) == 70000);

  std::puts("duty_rest_test: ok");
  return 0;
}
