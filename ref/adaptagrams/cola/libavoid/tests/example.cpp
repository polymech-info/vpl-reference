// example_blocks_recreate_conn_fixed_delete.cpp
// Build: g++ example_blocks_recreate_conn_fixed_delete.cpp -o example_blocks_recreate_conn_fixed_delete \
//        -I/path/to/libavoid/include -L/path/to/libavoid/lib -lavoid

#include <cstdio>
#include <vector>
#include <cmath>
#include <algorithm>
#include "libavoid/libavoid.h"

static const double EPS = 1e-3;
struct P { double x, y; };

static void connCallback(void* ptr)
{
    Avoid::ConnRef* connRef = (Avoid::ConnRef*)ptr;
    printf("Connector %u needs rerouting!\n", connRef->id());
    const Avoid::PolyLine& route = connRef->displayRoute();
    printf("New path: ");
    for (size_t i = 0; i < route.ps.size(); ++i) {
        printf("%s(%f, %f)", (i > 0) ? "-" : "", route.ps[i].x, route.ps[i].y);
    }
    printf("\n");
}

static double cross(const P& a, const P& b) { return a.x * b.y - a.y * b.x; }
static P sub(const P& a, const P& b) { return P{ a.x - b.x, a.y - b.y }; }

bool segIntersectsSeg(const P& a1, const P& a2, const P& b1, const P& b2) {
    P r = sub(a2, a1), s = sub(b2, b1);
    double rxs = cross(r, s);
    double qpxr = cross(sub(b1, a1), r);
    if (fabs(rxs) < 1e-12 && fabs(qpxr) < 1e-12) {
        double r2 = r.x * r.x + r.y * r.y;
        if (r2 == 0.0) return false;
        double t0 = ((b1.x - a1.x) * r.x + (b1.y - a1.y) * r.y) / r2;
        double t1 = ((b2.x - a1.x) * r.x + (b2.y - a1.y) * r.y) / r2;
        if (t0 > t1) std::swap(t0, t1);
        return !(t0 > 1.0 || t1 < 0.0);
    }
    if (fabs(rxs) < 1e-12 && fabs(qpxr) >= 1e-12) return false;
    double t = cross(sub(b1, a1), s) / rxs;
    double u = cross(sub(b1, a1), r) / rxs;
    return (t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0);
}

bool segmentIntersectsPolygon(const P& a, const P& b, const std::vector<P>& poly) {
    size_t n = poly.size();
    for (size_t i = 0; i < n; i++) {
        P v1 = poly[i];
        P v2 = poly[(i + 1) % n];
        if (segIntersectsSeg(a, b, v1, v2)) return true;
    }
    return false;
}

bool polylineIntersectsAnyShape(const Avoid::PolyLine& pline, const std::vector<std::vector<P>>& shapes) {
    for (const auto& shape : shapes) {
        for (size_t i = 0; i + 1 < pline.ps.size(); ++i) {
            P a{ pline.ps[i].x, pline.ps[i].y };
            P b{ pline.ps[i + 1].x, pline.ps[i + 1].y };
            if (segmentIntersectsPolygon(a, b, shape)) return true;
        }
    }
    return false;
}

std::vector<P> rectPoly(double x, double y, double w, double h) {
    return { P{x,y}, P{x + w,y}, P{x + w,y + h}, P{x,y + h} };
}

P nudgePointOutsideRect(const P& pt, const std::vector<P>& rect) {
    double cx = 0, cy = 0;
    for (auto& v : rect) { cx += v.x; cy += v.y; }
    cx /= rect.size(); cy /= rect.size();
    double dx = pt.x - cx, dy = pt.y - cy;
    double len = std::hypot(dx, dy);
    if (len < 1e-6) { dx = 1.0; dy = 0.0; len = 1.0; }
    dx /= len; dy /= len;
    return P{ pt.x + dx * (EPS * 10.0), pt.y + dy * (EPS * 10.0) };
}

int main() {
    Avoid::Router* router = new Avoid::Router(Avoid::PolyLineRouting);

    // Create shapes (rectangles)
    double leftSmall_x = 1.0, leftSmall_y = 4.0, leftSmall_w = 1.0, leftSmall_h = 1.0;
    std::vector<P> leftSmallRect = rectPoly(leftSmall_x, leftSmall_y, leftSmall_w, leftSmall_h);
    Avoid::Polygon leftSmallPoly(4);
    for (size_t i = 0; i < 4; i++) leftSmallPoly.ps[i] = Avoid::Point(leftSmallRect[i].x, leftSmallRect[i].y);
    Avoid::ShapeRef* leftSmall = new Avoid::ShapeRef(router, leftSmallPoly);

    double leftBig_x = 0.5, leftBig_y = 1.0, leftBig_w = 2.5, leftBig_h = 2.0;
    std::vector<P> leftBigRect = rectPoly(leftBig_x, leftBig_y, leftBig_w, leftBig_h);
    Avoid::Polygon leftBigPoly(4);
    for (size_t i = 0; i < 4; i++) leftBigPoly.ps[i] = Avoid::Point(leftBigRect[i].x, leftBigRect[i].y);
    Avoid::ShapeRef* leftBig = new Avoid::ShapeRef(router, leftBigPoly);

    double center_x = 3.0, center_y = 3.8, center_w = 1.2, center_h = 1.2;
    std::vector<P> centerRect = rectPoly(center_x, center_y, center_w, center_h);
    Avoid::Polygon centerPoly(4);
    for (size_t i = 0; i < 4; i++) centerPoly.ps[i] = Avoid::Point(centerRect[i].x, centerRect[i].y);
    Avoid::ShapeRef* centerShape = new Avoid::ShapeRef(router, centerPoly);

    double rightBig_x = 6.0, rightBig_y = 2.5, rightBig_w = 2.0, rightBig_h = 2.5;
    std::vector<P> rightBigRect = rectPoly(rightBig_x, rightBig_y, rightBig_w, rightBig_h);
    Avoid::Polygon rightBigPoly(4);
    for (size_t i = 0; i < 4; i++) rightBigPoly.ps[i] = Avoid::Point(rightBigRect[i].x, rightBigRect[i].y);
    Avoid::ShapeRef* rightBig = new Avoid::ShapeRef(router, rightBigPoly);

    router->processTransaction();

    std::vector<std::vector<P>> shapePolys = { leftSmallRect, leftBigRect, centerRect, rightBigRect };

    // endpoints
    P src = { leftSmall_x + leftSmall_w * 0.5, leftSmall_y - 0.0 };
    src = nudgePointOutsideRect(src, leftSmallRect);
    P dstA = { leftBig_x + leftBig_w * 0.5, leftBig_y + leftBig_h };
    dstA = nudgePointOutsideRect(dstA, leftBigRect);
    P dstB = { rightBig_x, rightBig_y + rightBig_h * 0.5 };
    dstB = nudgePointOutsideRect(dstB, rightBigRect);

    Avoid::Point srcPt(src.x, src.y);
    Avoid::Point dstPtA(dstA.x, dstA.y);
    Avoid::Point dstPtB(dstB.x, dstB.y);

    Avoid::ConnRef* connA = new Avoid::ConnRef(router, srcPt, dstPtA);
    connA->setCallback(connCallback, connA);
    Avoid::ConnRef* connB = new Avoid::ConnRef(router, srcPt, dstPtB);
    connB->setCallback(connCallback, connB);

    router->processTransaction();
    printf("\n--- initial routes computed ---\n\n");

    const Avoid::PolyLine& routeA = connA->displayRoute();
    const Avoid::PolyLine& routeB = connB->displayRoute();

    bool intersectsA = polylineIntersectsAnyShape(routeA, shapePolys);
    bool intersectsB = polylineIntersectsAnyShape(routeB, shapePolys);

    if (intersectsA || intersectsB) {
        printf("One or more connectors intersect obstacles; attempting to fix by nudging endpoints.\n");

        // Nudge source and recreate connectors if needed
        if (intersectsA || intersectsB) {
            src = nudgePointOutsideRect(src, centerRect);
            srcPt = Avoid::Point(src.x, src.y);

            // IMPORTANT: use Router::deleteConnector instead of delete conn
            if (connA) { router->deleteConnector(connA); connA = nullptr; }
            if (connB) { router->deleteConnector(connB); connB = nullptr; }

            // create new connectors with new source
            connA = new Avoid::ConnRef(router, srcPt, dstPtA);
            connA->setCallback(connCallback, connA);
            connB = new Avoid::ConnRef(router, srcPt, dstPtB);
            connB->setCallback(connCallback, connB);

            router->processTransaction();
        }

        // Re-check and adjust destination if necessary (setDestEndpoint is valid)
        const Avoid::PolyLine& routeA2 = connA->displayRoute();
        const Avoid::PolyLine& routeB2 = connB->displayRoute();
        bool intersectsA2 = polylineIntersectsAnyShape(routeA2, shapePolys);
        bool intersectsB2 = polylineIntersectsAnyShape(routeB2, shapePolys);

        if (intersectsB2) {
            dstB = nudgePointOutsideRect(dstB, centerRect);
            dstPtB = Avoid::Point(dstB.x, dstB.y);
            connB->setDestEndpoint(dstPtB);
            router->processTransaction();
        }
    }

    auto printRoute = [](Avoid::ConnRef* c) {
        const Avoid::PolyLine& r = c->displayRoute();
        for (size_t i = 0; i < r.ps.size(); ++i) {
            printf("%s(%.6f, %.6f)", (i > 0) ? "-" : "", r.ps[i].x, r.ps[i].y);
        }
        printf("\n");
        };

    printf("\nFinal routes (manual query):\n");
    printf("Connector A: "); printRoute(connA);
    printf("Connector B: "); printRoute(connB);

    router->outputDiagram("output/example_blocks_recreate_conn_fixed_delete");

    delete router;
    printf("\nDone.\n");
    return 0;
}
