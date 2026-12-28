#include "ceng-ui.h"

static CengUIRect button_rect(const CengUI *ui, size_t index)
{
    float width = ui->width - 40.0f; //float numberrr

    if (width < 0.0f){width = 0.0f;}

    return (CengUIRect){
        .x = 20.0f,
        .y = 20.0f + (float)index * 48.0f, //using linear equation to find y
        .width = width,
        .height = 40.0f
    };
}

static bool contains(CengUIRect rect, float x, float y)
{
    return x >= rect.x &&
           y >= rect.y &&
           x < rect.x + rect.width &&
           y < rect.y + rect.height;
}