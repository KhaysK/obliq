#include "core/tools/window_order.h"
#include <cstdio>
using namespace lume::tools;
int main(){
 const std::vector<NamedWindow> w{{L"Почта — Chrome", L"Google Chrome"}, {L"main.cpp", L"Visual Studio Code"}, {L"Телеграм", L"Telegram"}};
 for(auto q:{L"ntk",L"vsc",L"тел"}){ std::printf("other:");for(wchar_t c:OtherLayout(q))std::printf(" %x",(unsigned)c);
  for(auto&x:w)for(auto*n:{&x.title,&x.program}){std::printf(" | %d %d",Score(q,*n).value_or(-1),Score(OtherLayout(q),*n).value_or(-1));}
  std::printf(" =>");for(auto i:OrderWindows(w,q))std::printf(" %d",(int)i);std::printf("\n");}
}
