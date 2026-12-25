#pragma once

struct Panel {
    virtual ~Panel() = default;
    virtual void Draw(float inset) = 0;
};
