#ifndef RasterizerCanvas_h
#define RasterizerCanvas_h

#include <optional>
#include <string>

#include "CircleRasterizer.h"
#include "GridCanvas.h"

//! Problem 1: drag out a circle and see the grid points that represent it.
class RasterizerCanvas : public GridCanvas
{
public:
    RasterizerCanvas() = default;

    //! Title shown when the window is created.
    static std::string initialTitle();

    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseDrag(int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

protected:
    void drawOverlay() override;

private:
    //! Highlight the points representing the finished circle.
    void rasterizeCircle();
    //! Window title naming the mode and listing the controls.
    static std::string titleFor(rasterizer::Mode mode);

    //! The circle chosen by the user, in grid units. Empty before the first click.
    std::optional<geometry::Circle> _circle;
    //! Radii of the inner and outer circles. Present once the points are highlighted.
    std::optional<rasterizer::RadiusRange> _radii;
    bool _dragging = false;
    rasterizer::Mode _mode = rasterizer::Mode::Thin;
};

#endif // RasterizerCanvas_h
