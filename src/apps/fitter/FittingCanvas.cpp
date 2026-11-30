#include "FittingCanvas.h"

#include <cctype>
#include <iostream>

#include "CircleFit.h"
#include "EllipseFit.h"

namespace
{
    const Color circleColor = { 220, 0, 0 };
    const Color ellipseColor = { 0, 140, 0 };
    const double curveLineWidth = 2.0;
    //! A click toggles a point only if it is this close to it, in grid units.
    const double pickRadius = 0.5;
    const char* const instructions = "G: circle, E: ellipse, C: clear, Esc: quit";
}

std::string FittingCanvas::initialTitle()
{
    return std::string("Curve Fitter - click points, ") + instructions;
}

void FittingCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }
    const geometry::Vec2 click = toGrid(x, y);
    const GridIndex nearest = Grid::nearestIndex(click);
    if (grid().contains(nearest) &&
        geometry::distance(click, Grid::positionOf(nearest)) <= pickRadius) {
        grid().toggle(nearest);
        // A curve fitted to the old selection would be misleading.
        _curve = std::monostate{};
        report(instructions);
        refresh();
    }
}

void FittingCanvas::onKeyboard(unsigned char key, int x, int y)
{
    switch (std::tolower(key)) {
    case 'g':
        showBestCircle();
        break;
    case 'e':
        showBestEllipse();
        break;
    case 'c':
        grid().reset();
        _curve = std::monostate{};
        report(instructions);
        break;
    default:
        GridCanvas::onKeyboard(key, x, y);
        return;
    }
    refresh();
}

void FittingCanvas::drawOverlay()
{
    if (const auto* circle = std::get_if<geometry::Circle>(&_curve)) {
        drawCircle(toPixels(*circle), circleColor, curveLineWidth);
    } else if (const auto* ellipse = std::get_if<geometry::Ellipse>(&_curve)) {
        drawEllipse(toPixels(*ellipse), ellipseColor, curveLineWidth);
    }
}

void FittingCanvas::showBestCircle()
{
    const auto points = grid().highlightedPositions();
    if (const auto circle = circlefit::fit(points)) {
        _curve = *circle;
        report("Best fit circle");
    } else {
        _curve = std::monostate{};
        report("A circle needs at least 3 points that are not on one line");
    }
}

void FittingCanvas::showBestEllipse()
{
    const auto points = grid().highlightedPositions();
    if (const auto ellipse = ellipsefit::fit(points)) {
        _curve = *ellipse;
        report("Best fit ellipse");
    } else {
        _curve = std::monostate{};
        report("No ellipse: select at least 5 well spread points");
    }
}

void FittingCanvas::report(const std::string& message)
{
    setTitle("Curve Fitter - " + message);
    std::cout << message << std::endl;
}
