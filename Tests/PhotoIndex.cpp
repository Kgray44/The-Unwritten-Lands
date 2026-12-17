#include "../Source/UnwrittenLands/PhotoIndex.h"
#include <cassert>
#include <cstdio>

int main()
{
    using Unwritten::Photo::Next;
    for (int count=0;count<=100000;++count)
    {
        int reads=0;
        const auto exists=[&](int n) { ++reads; return n<count; };
        const int expected=count==100000 ? -1 : count;
        assert(Next(0,exists)==expected && reads<=18);
        reads=0;
        assert(Next(count,exists)==expected && (count==100000 || reads==1));
    }
    for (int step=2;step<257;++step)
    {
        const auto sparse=[&](int n) { return n<73000 && n%step!=1; };
        const int index=Next(0,sparse);
        assert(index>=0 && index<100000 && !sparse(index));
    }
    std::puts("PASS photo index, 100001 contiguous album sizes and 255 sparse cases");
}
