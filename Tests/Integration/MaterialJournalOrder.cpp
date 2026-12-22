#include "Integration/MaterialJournalOrder.h"
#include <cstdio>
#include <cstdlib>
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    std::int64_t a=0,b=0,c=0;constexpr std::int64_t max=3155378975999999999LL,now=639335682717660000LL;
    Check(MaterialJournal::NextTick(now,-1,max,a)&&a==now,"first receipt");
    Check(MaterialJournal::NextTick(now,a,max,b)&&b==a+1,"same clock tick must be ordered");
    Check(MaterialJournal::NextTick(now-1000,b,max,c)&&c==b+1,"clock rollback must not reverse order");
    Check(!MaterialJournal::NextTick(now,max,max,c),"reject exhausted time");
    Check(!MaterialJournal::NextTick(max+1,b,max,c),"reject invalid time");
    std::puts("PASS monotonic immutable receipt prefixes through same-tick and clock rollback");
}
