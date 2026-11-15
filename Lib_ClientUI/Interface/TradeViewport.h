#pragma once
namespace TradeViewport
{
    inline int Rows(int requested, int capacity)
    {
        // BasicScrollThumbFrame supports at least two visible rows.
        if(requested<2) requested=2;
        return requested>capacity ? capacity : requested;
    }
    inline int Start(float percent,int total,int visible)
    {
        int movable=total-visible;
        if(movable<=0 || !(percent>0.0f)) return 0; // includes NaN
        if(percent>=1.0f) return movable;
        return (int)(percent*movable);
    }
    inline int End(int start,int requestedEnd,int total,int capacity)
    {
        if(start<0 || start>=total) return start;
        int remaining=total-start;
        if(remaining>capacity) remaining=capacity;
        int end=start+remaining;
        return requestedEnd<end ? requestedEnd : end;
    }
}
