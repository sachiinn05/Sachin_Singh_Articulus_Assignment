#include "RasterizerCanvas.h"

int main(int argc, char** argv)
{
    static const int windowSize = 600;

    glutInit(&argc, argv);
    // The canvas lives until the program ends, which outlasts the event loop.
    RasterizerCanvas canvas;
    canvas.create(windowSize, windowSize, RasterizerCanvas::initialTitle());
    glutMainLoop();
    return 0;
}
