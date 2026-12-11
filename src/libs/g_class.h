#pragma once
#include "freeglut/include/GL/freeglut.h"

class G {
    private:
        inline static G* instance = nullptr;
        int FPS;
        static void timer(int value) {
            if (!instance) return;
            glutPostRedisplay();
            glutTimerFunc(1000 / instance->FPS, timer, 0);
        }
    public:
        G(int size_x, int size_y, int fps, const char* tittle, 
          void (*display)(), 
          void (*special)(int, int, int))   // <-- nowy parametr
        {
            instance = this;
            this->FPS = fps;
            int dummy_argc = 1;
            char* dummy_argv[] = { (char*)"my_program" };
            glutInit(&(dummy_argc), dummy_argv);
            glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
            glutInitWindowPosition(80, 80);
            glutInitWindowSize(size_x, size_y);
            glutCreateWindow(tittle);
            glutDisplayFunc(display);
            glutTimerFunc(0, timer, 0);
            glutSpecialFunc(special);   // <-- rejestracja
            glutMainLoop();
        }
};