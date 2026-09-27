#include "colour.h"
#include <cassert>
int main(){using namespace colour;RGBA c{0,0,0,.4f};int n=-1;
assert(channel("255",n)&&n==255);assert(channel(" 0 ",n)&&n==0);
for(auto s:{"","256","-1","1.2","12x","9999"})assert(!channel(s,n));
assert(hex(" #80aBff ",c)&&byte(c.r)==128&&byte(c.g)==171&&byte(c.b)==255&&c.a==.4f);
for(auto s:{"","#","FFF","#12345G","1234567"})assert(!hex(s,c));
for(int v=0;v<256;++v){RGBA x{v/255.f,(255-v)/255.f,.5f,1};RGBA y{};assert(hex(hextext(x),y));assert(byte(y.r)==v&&byte(y.g)==255-v&&byte(y.b)==128);}
float h,s,v;hsv({1,0,0,1},h,s,v);assert(h==0&&s==1&&v==1);hsv({0,0,0,1},h,s,v);assert(h==0&&s==0&&v==0);
puts("PASS: RGB boundaries, invalid/incomplete input, HEX case/whitespace, alpha preservation, 256 colour round trips, HSV endpoints");}
