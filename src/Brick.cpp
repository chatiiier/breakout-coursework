#include "Brick.h"
#include <algorithm>

Brick::Brick(float x, float y, float width, float height, Color c) {
    rect = { x, y, width, height };
    active = true;
    color = c;
}

void Brick::Draw() {
    if (active) {
        // 主砖块颜色
        DrawRectangleRec(rect, color);
        
        // 顶部高光 - 营造立体感
        Color highlight = Color{
            (unsigned char)std::min(255, (int)(color.r * 1.3f)),
            (unsigned char)std::min(255, (int)(color.g * 1.3f)),
            (unsigned char)std::min(255, (int)(color.b * 1.3f)),
            255
        };
        DrawRectangle((int)rect.x, (int)rect.y, (int)rect.width, 4, highlight);
        
        // 底部阴影 - 增加深度
        Color shadow = Color{
            (unsigned char)(color.r * 0.7f),
            (unsigned char)(color.g * 0.7f),
            (unsigned char)(color.b * 0.7f),
            255
        };
        DrawRectangle((int)rect.x, (int)(rect.y + rect.height - 4), (int)rect.width, 4, shadow);
        
        // 边框 - 使用比原色稍深的颜色
        Color border = Color{
            (unsigned char)(color.r * 0.5f),
            (unsigned char)(color.g * 0.5f),
            (unsigned char)(color.b * 0.5f),
            255
        };
        DrawRectangleLinesEx(rect, 1, border);
    }
}
