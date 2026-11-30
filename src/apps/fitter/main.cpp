#include "FittingCanvas.h"

int main(int argc, char** argv)
{
    static const int windowSize = 600;

    glutInit(&argc, argv);
    // The canvas lives until the program ends, which outlasts the event loop.
    FittingCanvas canvas;
    canvas.create(windowSize, windowSize, FittingCanvas::initialTitle());
    glutMainLoop();
    return 0;
}
