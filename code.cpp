#include <string>
#include <cmath>

// ==== BEGIN int2048.h ====
#pragma once
#ifndef SJTU_BIGINTEGER
#define SJTU_BIGINTEGER

// Integer 1:
// Implement a signed big integer class that only needs to support simple addition and subtraction

// Integer 2:
// Implement a signed big integer class that supports addition, subtraction, multiplication, and division, and overload related operators

// Do not use any header files other than the following
#include <complex>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>
#include <cstdint>

// Do not use "using namespace std;"

namespace sjtu {
class int2048 {
  // Internal representation: sign and little-endian base 1e9 digits
  // The value zero is always stored with sign=false and digits.size()==1 && digits[0]==0
private:
  bool negative;
  std::vector<uint32_t> digits;

  // helpers on absolute values
  static int compareAbs(const int2048 &a, const int2048 &b);
  static void addAbsTo(int2048 &a, const int2048 &b);     // a = |a| + |b|
  static void subAbsTo(int2048 &a, const int2048 &b);     // a = |a| - |b|, requires |a|>=|b|
  static int2048 mulSimple(const int2048 &a, const int2048 &b);
  static int2048 mulFFT(const int2048 &a, const int2048 &b);
  static void trim(int2048 &x);
  static bool isZero(const int2048 &x);
  static int2048 divMod(const int2048 &a, const int2048 &b, int2048 &rem);

public:
  // Constructors
  int2048();
  int2048(long long);
  int2048(const std::string &);
  int2048(const int2048 &);

  // The parameter types of the following functions are for reference only, you can choose to use constant references or not
  // If needed, you can add other required functions yourself
  // ===================================
  // Integer1
  // ===================================

  // Read a big integer
  void read(const std::string &);
  // Output the stored big integer, no need for newline
  void print();

  // Add a big integer
  int2048 &add(const int2048 &);
  // Return the sum of two big integers
  friend int2048 add(int2048, const int2048 &);

  // Subtract a big integer
  int2048 &minus(const int2048 &);
  // Return the difference of two big integers
  friend int2048 minus(int2048, const int2048 &);

  // ===================================
  // Integer2
  // ===================================

  int2048 operator+() const;
  int2048 operator-() const;

  int2048 &operator=(const int2048 &);

  int2048 &operator+=(const int2048 &);
  friend int2048 operator+(int2048, const int2048 &);

  int2048 &operator-=(const int2048 &);
  friend int2048 operator-(int2048, const int2048 &);

  int2048 &operator*=(const int2048 &);
  friend int2048 operator*(int2048, const int2048 &);

  int2048 &operator/=(const int2048 &);
  friend int2048 operator/(int2048, const int2048 &);

  int2048 &operator%=(const int2048 &);
  friend int2048 operator%(int2048, const int2048 &);

  friend std::istream &operator>>(std::istream &, int2048 &);
  friend std::ostream &operator<<(std::ostream &, const int2048 &);

  friend bool operator==(const int2048 &, const int2048 &);
  friend bool operator!=(const int2048 &, const int2048 &);
  friend bool operator<(const int2048 &, const int2048 &);
  friend bool operator>(const int2048 &, const int2048 &);
  friend bool operator<=(const int2048 &, const int2048 &);
  friend bool operator>=(const int2048 &, const int2048 &);
};
} // namespace sjtu

#endif
// ==== END int2048.h ====

// ==== BEGIN int2048.cpp IMPLEMENTATION ====
// Removed #include "int2048.h" and kept the implementation here
namespace {
static const uint32_t BASE = 1000000000u; // 1e9
static const uint32_t BASE_DIGS = 9u;
}

namespace sjtu {

static inline uint32_t toUint32(char c) { return static_cast<uint32_t>(c - '0'); }

void int2048::trim(int2048 &x) {
  while (x.digits.size() > 1 && x.digits.back() == 0) x.digits.pop_back();
  if (x.digits.size() == 1 && x.digits[0] == 0) x.negative = false;
}

bool int2048::isZero(const int2048 &x) {
  return x.digits.size() == 0 || (x.digits.size() == 1 && x.digits[0] == 0);
}

int int2048::compareAbs(const int2048 &a, const int2048 &b) {
  if (a.digits.size() != b.digits.size())
    return a.digits.size() < b.digits.size() ? -1 : 1;
  for (std::size_t i = a.digits.size(); i-- > 0;) {
    if (a.digits[i] != b.digits[i]) return a.digits[i] < b.digits[i] ? -1 : 1;
  }
  return 0;
}

void int2048::addAbsTo(int2048 &a, const int2048 &b) {
  const std::size_t n = a.digits.size();
  const std::size_t m = b.digits.size();
  std::size_t len = n > m ? n : m;
  a.digits.resize(len + 1, 0);
  uint64_t carry = 0;
  for (std::size_t i = 0; i < len; ++i) {
    uint64_t s = carry;
    if (i < n) s += a.digits[i];
    if (i < m) s += b.digits[i];
    a.digits[i] = static_cast<uint32_t>(s % BASE);
    carry = s / BASE;
  }
  a.digits[len] = static_cast<uint32_t>(carry);
  trim(a);
}

void int2048::subAbsTo(int2048 &a, const int2048 &b) {
  const std::size_t n = a.digits.size();
  const std::size_t m = b.digits.size();
  int64_t carry = 0;
  for (std::size_t i = 0; i < n; ++i) {
    int64_t cur = static_cast<int64_t>(a.digits[i]) - (i < m ? b.digits[i] : 0) + carry;
    if (cur < 0) { cur += BASE; carry = -1; } else { carry = 0; }
    a.digits[i] = static_cast<uint32_t>(cur);
  }
  trim(a);
}

int2048 int2048::mulSimple(const int2048 &a, const int2048 &b) {
  int2048 res; res.negative = a.negative ^ b.negative;
  res.digits.assign(a.digits.size() + b.digits.size(), 0);
  for (std::size_t i = 0; i < a.digits.size(); ++i) {
    uint64_t carry = 0, ai = a.digits[i];
    for (std::size_t j = 0; j < b.digits.size() || carry; ++j) {
      uint64_t cur = res.digits[i + j] + ai * (j < b.digits.size() ? b.digits[j] : 0ULL) + carry;
      res.digits[i + j] = static_cast<uint32_t>(cur % BASE);
      carry = cur / BASE;
    }
  }
  trim(res); if (isZero(res)) res.negative = false; return res;
}

struct Complex { double re, im; Complex(double r=0.0,double i=0.0):re(r),im(i){}
  Complex operator+(const Complex&o)const{return Complex(re+o.re,im+o.im);} 
  Complex operator-(const Complex&o)const{return Complex(re-o.re,im-o.im);} 
  Complex operator*(const Complex&o)const{return Complex(re*o.re-im*o.im,re*o.im+im*o.re);} };

static void fft(std::vector<Complex> &a, bool invert){
  std::size_t n=a.size();
  for(std::size_t i=1,j=0;i<n;++i){std::size_t bit=n>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j){Complex t=a[i];a[i]=a[j];a[j]=t;}}
  const double PI=3.141592653589793238462643383279502884; 
  for(std::size_t len=2;len<=n;len<<=1){double ang=2*PI/((double)len)*(invert?-1.0:1.0);Complex wlen(std::cos(ang),std::sin(ang));
    for(std::size_t i=0;i<n;i+=len){Complex w(1.0,0.0);for(std::size_t j=0;j<(len>>1);++j){Complex u=a[i+j];Complex v=a[i+j+(len>>1)]*w;a[i+j]=u+v;a[i+j+(len>>1)]=u-v;double nw_re=w.re*wlen.re-w.im*wlen.im;double nw_im=w.re*wlen.im+w.im*wlen.re;w.re=nw_re;w.im=nw_im;}}}
  if(invert){for(std::size_t i=0;i<n;++i){a[i].re/=n;a[i].im/=n;}}
}

int2048 int2048::mulFFT(const int2048 &a, const int2048 &b){
  std::vector<uint32_t> A3;A3.reserve(a.digits.size()*3);
  for(std::size_t i=0;i<a.digits.size();++i){uint32_t x=a.digits[i];A3.push_back(x%1000u);x/=1000u;A3.push_back(x%1000u);x/=1000u;A3.push_back(x);} 
  std::vector<uint32_t> B3;B3.reserve(b.digits.size()*3);
  for(std::size_t i=0;i<b.digits.size();++i){uint32_t x=b.digits[i];B3.push_back(x%1000u);x/=1000u;B3.push_back(x%1000u);x/=1000u;B3.push_back(x);} 
  std::size_t n1=A3.size(),n2=B3.size();std::size_t n=1;while(n<n1+n2)n<<=1;std::vector<Complex> fa(n),fb(n);
  for(std::size_t i=0;i<n1;++i)fa[i].re=A3[i];for(std::size_t i=n1;i<n;++i)fa[i].re=0.0;for(std::size_t i=0;i<n2;++i)fb[i].re=B3[i];for(std::size_t i=n2;i<n;++i)fb[i].re=0.0;fft(fa,false);fft(fb,false);for(std::size_t i=0;i<n;++i)fa[i]=fa[i]*fb[i];fft(fa,true);
  std::vector<uint64_t> c3(n);for(std::size_t i=0;i<n;++i)c3[i]=(uint64_t)(fa[i].re+0.5);uint64_t carry=0;for(std::size_t i=0;i<c3.size();++i){uint64_t cur=c3[i]+carry;c3[i]=cur%1000ull;carry=cur/1000ull;}while(carry){c3.push_back(carry%1000ull);carry/=1000ull;}
  int2048 res;res.negative=a.negative^b.negative;res.digits.assign((c3.size()+2)/3,0);for(std::size_t i=0;i<c3.size();++i){std::size_t block=i/3,pos=i%3;uint64_t add=c3[i];if(pos==0)res.digits[block]+=(uint32_t)add;else if(pos==1)res.digits[block]+=(uint32_t)(add*1000ull);else res.digits[block]+=(uint32_t)(add*1000000ull);if(res.digits[block]>=BASE){uint64_t t=res.digits[block];res.digits[block]=(uint32_t)(t%BASE);uint64_t cr=t/BASE;if(block+1>=res.digits.size())res.digits.push_back(0);uint64_t nxt=res.digits[block+1]+cr;res.digits[block+1]=(uint32_t)(nxt%BASE);if(nxt>=BASE){if(block+2>=res.digits.size())res.digits.push_back(0);res.digits[block+2]+=1;}}}
  trim(res);if(isZero(res))res.negative=false;return res;
}

int2048 int2048::divMod(const int2048 &a, const int2048 &b, int2048 &rem){
  int2048 dividend=a;dividend.negative=false;trim(dividend);int2048 divisor=b;divisor.negative=false;trim(divisor);
  int2048 q;q.negative=false;q.digits.assign(dividend.digits.size(),0);rem.negative=false;rem.digits.assign(1,0);
  auto mulSmall=[](const int2048 &x,uint32_t k){int2048 r;r.negative=false;r.digits.assign(x.digits.size()+1,0);uint64_t carry=0;for(std::size_t i=0;i<x.digits.size();++i){uint64_t cur=(uint64_t)x.digits[i]*k+carry;r.digits[i]=(uint32_t)(cur%BASE);carry=cur/BASE;}r.digits[x.digits.size()]=(uint32_t)carry;trim(r);return r;};
  auto cmpAbsVec=[](const std::vector<uint32_t>&A,const std::vector<uint32_t>&B){if(A.size()!=B.size())return A.size()<B.size()?-1:1;for(std::size_t i=A.size();i-- > 0;) if(A[i]!=B[i]) return A[i]<B[i]?-1:1;return 0;};
  auto subAbsVec=[](std::vector<uint32_t>&A,const std::vector<uint32_t>&B){int64_t borrow=0;for(std::size_t i=0;i<A.size();++i){int64_t cur=(int64_t)A[i]-(i<B.size()?B[i]:0)-borrow;if(cur<0){cur+=BASE;borrow=1;}else borrow=0;A[i]=(uint32_t)cur;}while(A.size()>1&&A.back()==0)A.pop_back();};
  if(compareAbs(dividend,divisor)<0){rem=dividend;trim(rem);q.digits.assign(1,0);return q;}
  for(std::size_t i=dividend.digits.size();i-- > 0;){rem.digits.insert(rem.digits.begin(),dividend.digits[i]);trim(rem);uint32_t low=0,high=BASE-1,best=0;while(low<=high){uint32_t mid=(uint32_t)(((uint64_t)low+high)>>1);int2048 prod=mulSmall(divisor,mid);int cmp=cmpAbsVec(prod.digits,rem.digits);if(cmp<=0){best=mid;low=mid+1;}else{if(mid==0)break;high=mid-1;}}q.digits[i]=best;if(best){int2048 prod=mulSmall(divisor,best);subAbsVec(rem.digits,prod.digits);}}
  trim(q);trim(rem);return q;
}

// Constructors
int2048::int2048():negative(false),digits(1,0){}
int2048::int2048(long long v):negative(false),digits(1,0){ if(v<0){negative=true;v=-v;} uint64_t x=(uint64_t)v; digits.clear(); while(x){digits.push_back((uint32_t)(x%BASE)); x/=BASE;} if(digits.empty()) digits.push_back(0);} 
int2048::int2048(const std::string &s):negative(false),digits(1,0){ read(s); }
int2048::int2048(const int2048 &o):negative(o.negative),digits(o.digits){}

void int2048::read(const std::string &s){ negative=false; digits.clear(); std::size_t i=0; while(i<s.size() && (s[i]==' '||s[i]=='\n'||s[i]=='\t'||s[i]=='\r')) ++i; if(i<s.size() && (s[i]=='+'||s[i]=='-')) {negative=(s[i]=='-'); ++i;} while(i<s.size() && s[i]=='0') ++i; if(i==s.size() || s[i]<'0' || s[i]>'9'){digits.assign(1,0); negative=false; return;} std::vector<uint32_t> parts; for(std::size_t j=s.size(); j>i;){ std::size_t start = (j>=BASE_DIGS)? j-BASE_DIGS:0; if(start<i) start=i; uint32_t chunk=0; for(std::size_t k=start;k<j;++k) chunk = chunk*10u + (uint32_t)(s[k]-'0'); parts.push_back(chunk); j = start; } digits.assign(parts.size(),0); for(std::size_t p=0;p<parts.size();++p) digits[p]=parts[p]; trim(*this); if(isZero(*this)) negative=false; }

void int2048::print(){ if(isZero(*this)){ std::cout<<0; return; } if(negative) std::cout<<'-'; std::size_t i = digits.size()-1; std::cout<<digits[i]; for(; i-- > 0;){ char buf[16]; std::snprintf(buf,sizeof(buf),"%09u",digits[i]); std::cout<<buf; } }

int2048 &int2048::add(const int2048 &other){ if(other.digits.size()==1 && other.digits[0]==0) return *this; if(digits.size()==1 && digits[0]==0){ *this=other; return *this; } if(negative==other.negative){ addAbsTo(*this,other); } else { int cmp=compareAbs(*this,other); if(cmp==0){ digits.assign(1,0); negative=false; } else if(cmp>0){ subAbsTo(*this,other);} else { int2048 tmp=other; subAbsTo(tmp,*this); *this=tmp; this->negative=other.negative; } } return *this; }

int2048 add(int2048 a, const int2048 &b){ return a.add(b); }

int2048 &int2048::minus(const int2048 &other){ if(other.digits.size()==1 && other.digits[0]==0) return *this; int2048 negOther=other; if(!isZero(negOther)) negOther.negative = !negOther.negative; return this->add(negOther); }

int2048 minus(int2048 a, const int2048 &b){ return a.minus(b); }

int2048 int2048::operator+() const { return *this; }
int2048 int2048::operator-() const { int2048 r(*this); if(!isZero(r)) r.negative = !r.negative; return r; }
int2048 &int2048::operator=(const int2048 &o){ if(this==&o) return *this; negative=o.negative; digits=o.digits; return *this; }
int2048 &int2048::operator+=(const int2048 &o){ return this->add(o);} 
int2048 operator+(int2048 a, const int2048 &b){ return a+=b; }
int2048 &int2048::operator-=(const int2048 &o){ return this->minus(o);} 
int2048 operator-(int2048 a, const int2048 &b){ return a-=b; }
int2048 &int2048::operator*=(const int2048 &o){ if(isZero(*this)||isZero(o)){ negative=false; digits.assign(1,0); return *this;} std::size_t n=digits.size(), m=o.digits.size(); int2048 res = (n+m<128)? mulSimple(*this,o) : mulFFT(*this,o); *this=res; return *this; }
int2048 operator*(int2048 a, const int2048 &b){ return a*=b; }
int2048 &int2048::operator/=(const int2048 &o){ int2048 rem; int2048 q = divMod(*this,o,rem); q.negative = (this->negative ^ o.negative); if(!isZero(rem)){ if(this->negative ^ o.negative){ q = q - int2048(1LL); } } if(isZero(q)) q.negative=false; *this=q; return *this; }
int2048 operator/(int2048 a, const int2048 &b){ return a/=b; }
int2048 &int2048::operator%=(const int2048 &o){ int2048 rem; int2048 q = divMod(*this,o,rem); bool signsDifferent = (this->negative ^ o.negative); if(!isZero(rem) && signsDifferent){ int2048 ab=o; ab.negative=false; int2048 tmp=ab; subAbsTo(tmp,rem); rem=tmp; } rem.negative = o.negative && !isZero(rem); *this=rem; return *this; }
int2048 operator%(int2048 a, const int2048 &b){ return a%=b; }
std::istream &operator>>(std::istream &is, int2048 &x){ std::string s; is>>s; x.read(s); return is; }
std::ostream &operator<<(std::ostream &os, const int2048 &x){ if(int2048::isZero(x)){ os<<0; return os; } if(x.negative) os<<'-'; std::size_t i=x.digits.size()-1; os<<x.digits[i]; for(; i-- > 0;){ char buf[16]; std::snprintf(buf,sizeof(buf),"%09u",x.digits[i]); os<<buf; } return os; }
bool operator==(const int2048 &a, const int2048 &b){ return a.negative==b.negative && a.digits==b.digits; }
bool operator!=(const int2048 &a, const int2048 &b){ return !(a==b); }
bool operator<(const int2048 &a, const int2048 &b){ if(a.negative!=b.negative) return a.negative; int cmp=int2048::compareAbs(a,b); return a.negative ? (cmp>0) : (cmp<0); }
bool operator>(const int2048 &a, const int2048 &b){ return b<a; }
bool operator<=(const int2048 &a, const int2048 &b){ return !(b<a); }
bool operator>=(const int2048 &a, const int2048 &b){ return !(a<b); }

} // namespace sjtu
// ==== END int2048.cpp IMPLEMENTATION ====
