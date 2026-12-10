#ifndef SCREEN_HELP_H
#define SCREEN_HELP_H

#include "app.h"

struct ScreenHelpText
{
    const char *title;
    const char *text;
};

const ScreenHelpText *screenHelpText(Screen screen);
bool screenHelpVisible();
Screen screenHelpScreen();
void dismissScreenHelp();
// False passes an ordinary touch (or a dismissing navigation touch) to the page.
bool handleScreenHelpTouch(Screen screen, int x, int y);

#endif
