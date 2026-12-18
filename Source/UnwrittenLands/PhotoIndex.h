#pragma once

namespace Unwritten::Photo
{
// The album uses ScreenShotNNNNN.png. Find the next number in a dense
// sequence without a linear scan. In a sparse folder a gap may be skipped,
// but the returned number was always observed free. The caller rechecks
// it before handing the filename to the renderer.
template<class Exists>
int Next(int hint,Exists exists)
{
    constexpr int limit=100000;
    if (hint>=0 && hint<limit && !exists(hint)) return hint;
    int low=0,high=limit;
    while (low<high)
    {
        const int mid=low+(high-low)/2;
        if (exists(mid)) low=mid+1;
        else high=mid;
    }
    return low<limit ? low : -1;
}
}
