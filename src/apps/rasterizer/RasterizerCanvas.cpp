#include "RasterizerCanvas.h"

namespace
{
    const Color userCircleColor = { 0, 0, 160 };
    const Color boundColor = { 255, 0, 0 };
    const double thickLine = 3.5;
    const double thinLine = 1.3;
    //! Circles smaller than this, in grid units, are treated as a click without a drag.
    const double smallestRadius = 0.05;
}

std::string RasterizerCanvas::initialTitle()
{
    return titleFor(rasterizer::Mode::Thin);
}

void RasterizerCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    if (state == GLUT_DOWN) {
        // A new drag restores the grid. The centre is kept exactly where the user clicked.
        grid().reset();
        _radii.reset();
        _circle = geometry::Circle{ toGrid(x, y), 0.0 };
        _dragging = true;
    } else if (_dragging) {
        onMouseDrag(x, y);
        _dragging = false;
        if (_circle->radius < smallestRadius) {
            _circle.reset();
        } else {
            rasterizeCircle();
        }
    }
    refresh();
}

void RasterizerCanvas::onMouseDrag(int x, int y)
{
    if (_dragging) {
        _circle->radius = geometry::distance(_circle->center, toGrid(x, y));
        refresh();
    }
}

void RasterizerCanvas::onKeyboard(unsigned char key, int x, int y)
{
    if (key == 'm' || key == 'M') {
        _mode = (_mode == rasterizer::Mode::Thin) ? rasterizer::Mode::Band : rasterizer::Mode::Thin;
        if (_circle && !_dragging) {
            rasterizeCircle();
        }
        setTitle(titleFor(_mode));
        refresh();
        return;
    }
    GridCanvas::onKeyboard(key, x, y);
}

void RasterizerCanvas::drawOverlay()
{
    if (!_circle) {
        return;
    }
    drawCircle(toPixels(*_circle), userCircleColor, thickLine);
    if (_radii) {
        for (const double radius : { _radii->inner, _radii->outer }) {
            drawCircle(toPixels(geometry::Circle{ _circle->center, radius }), boundColor, thinLine);
        }
    }
}

void RasterizerCanvas::rasterizeCircle()
{
    grid().reset();
    const auto points = rasterizer::rasterize(*_circle, grid(), _mode);
    for (const GridIndex& point : points) {
        grid().setHighlighted(point, true);
    }
    _radii = rasterizer::enclosingRadii(_circle->center, points);
}

std::string RasterizerCanvas::titleFor(rasterizer::Mode mode)
{
    const std::string name = (mode == rasterizer::Mode::Thin) ? "thin" : "band";
    return "Circle Rasterizer [" + name + "] - drag to draw, M: mode, Esc: quit";
}
