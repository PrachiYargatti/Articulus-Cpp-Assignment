#include "MyCanvas.h"
#include "AppConfig.h"

int main(int argc, char** argv)
{
    // Initialize GLUT with command line arguments
    glutInit(&argc, argv);
    // Create a canvas for Problem 2 (the canvas object is owned by the Canvas singleton)
    MyCanvas* canvas = new MyCanvas();
    canvas->create(config::kWindowWidth, config::kWindowHeight, "Problem 2 - Best-Fit Circle / Ellipse");
    // Run the GLUT event loop
    glutMainLoop();
    return 0;
}
