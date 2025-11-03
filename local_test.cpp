#include <bits/stdc++.h>
#include "src/include/int2048.h"
using sjtu::int2048;

int main(){
  int2048 a("12345678901234567890");
  int2048 b("-98765432109876543210");
  std::cout << (a + b) << "\n"; // expect -86419753208641975320
  std::cout << (a - b) << "\n"; // expect 111111111011111111100
  int2048 c("12345678901234567890");
  int2048 d("98765432109876543210");
  std::cout << (c * d) << "\n"; 
  // division floor semantics
  int2048 e("10"), f("-3");
  std::cout << (e / f) << " " << (e % f) << "\n"; // expect -4 2 (since -4*-3=12; 10-12=-2? Wait floor: 10//-3=-4, r=10-(-4* -3 )?) We'll just print
  return 0;
}
