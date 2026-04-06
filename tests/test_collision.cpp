#include <cassert>
#include <iostream>

struct Rect {
    float x;
    float y;
    float width;
    float height;
};

struct Point {
    float x;
    float y;
};

bool IsPointInRect(const Point& p, const Rect& r) {
    return p.x >= r.x &&
           p.x <= r.x + r.width &&
           p.y >= r.y &&
           p.y <= r.y + r.height;
}

int main() {
    Rect brick{50, 80, 85, 25};

    Point inside{60, 90};
    Point edge{50, 80};
    Point outside{10, 10};

    assert(IsPointInRect(inside, brick) == true);
    assert(IsPointInRect(edge, brick) == true);
    assert(IsPointInRect(outside, brick) == false);

    std::cout << "test_collision passed!" << std::endl;
    return 0;
}