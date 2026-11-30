#ifndef FittingCanvas_h
#define FittingCanvas_h

#include <string>
#include <variant>

#include "GridCanvas.h"

//! Problem 2 and extra credit: toggle grid points and fit a circle or an ellipse to them.
class FittingCanvas : public GridCanvas
{
public:
    FittingCanvas() = default;

    //! Title shown when the window is created.
    static std::string initialTitle();

    void onMouseButton(int button, int state, int x, int y) override;
    void onKeyboard(unsigned char key, int x, int y) override;

protected:
    void drawOverlay() override;

private:
    //! The curve currently displayed, in grid units. std::monostate means none.
    using Curve = std::variant<std::monostate, geometry::Circle, geometry::Ellipse>;

    void showBestCircle();
    void showBestEllipse();
    //! Show a message in the title bar and on the console.
    void report(const std::string& message);

    Curve _curve;
};

#endif // FittingCanvas_h
