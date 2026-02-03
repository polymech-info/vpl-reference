// example_blocks.cpp
// Build: link against libavoid (and its includes)
// g++ example_blocks.cpp -o example_blocks -I/path/to/libavoid/include -L/path/to/libavoid/lib -lavoid

#include <cstdio>
#include <vector>
#include "libavoid/libavoid.h"

// callback prints connector id and polyline
static void connCallback(void* ptr)
{
    Avoid::ConnRef* connRef = (Avoid::ConnRef*)ptr;

    printf("Connector %u needs rerouting!\n", connRef->id());

    const Avoid::PolyLine& route = connRef->displayRoute();
    printf("New path: ");
    for (size_t i = 0; i < route.ps.size(); ++i)
    {
        printf("%s(%f, %f)", (i > 0) ? "-" : "",
            route.ps[i].x, route.ps[i].y);
    }
    printf("\n");
}

// helper: create a rectangle polygon (clockwise or ccw doesn't matter to libavoid)
Avoid::Polygon makeRect(double x, double y, double w, double h)
{
    // x,y is bottom-left corner. Return polygon with 4 points.
    Avoid::Polygon p(4);
    p.ps[0] = Avoid::Point(x, y);
    p.ps[1] = Avoid::Point(x + w, y);
    p.ps[2] = Avoid::Point(x + w, y + h);
    p.ps[3] = Avo
