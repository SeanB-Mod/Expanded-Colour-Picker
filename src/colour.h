#pragma once
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdio>
namespace colour {
struct RGBA{float r,g,b,a;};
inline std::string trim(std::string s){auto b=s.find_first_not_of(" \t\r\n");if(b==s.npos)return {};return s.substr(b,s.find_last_not_of(" \t\r\n")-b+1);}
inline bool channel(std::string s,int& v){s=trim(s);if(s.empty()||s.size()>3)return false;int n=0;for(char c:s){if(c<'0'||c>'9')return false;n=n*10+c-'0';}if(n>255)return false;v=n;return true;}
inline bool hex(std::string s,RGBA& out){s=trim(s);if(!s.empty()&&s[0]=='#')s.erase(0,1);if(s.size()!=6)return false;unsigned n=0;for(char c:s){unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;if(d>15)return false;n=(n<<4)|d;}out.r=((n>>16)&255)/255.f;out.g=((n>>8)&255)/255.f;out.b=(n&255)/255.f;return true;}
inline int byte(float v){return static_cast<int>(std::lround(std::clamp(v,0.f,1.f)*255));}
inline std::string hextext(RGBA c){char b[8];snprintf(b,sizeof(b),"#%02X%02X%02X",byte(c.r),byte(c.g),byte(c.b));return b;}
inline void hsv(RGBA c,float& h,float& s,float& v){v=std::max({c.r,c.g,c.b});float low=std::min({c.r,c.g,c.b}),d=v-low;s=v>0?d/v:0;h=0;if(d>0){h=v==c.r?(c.g-c.b)/d:v==c.g?2+(c.b-c.r)/d:4+(c.r-c.g)/d;h/=6;if(h<0)h+=1;}}
}
