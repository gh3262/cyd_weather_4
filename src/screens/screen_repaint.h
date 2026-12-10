#ifndef SCREEN_REPAINT_H
#define SCREEN_REPAINT_H

// Repaint retained page state without running its entry-time initialization.
class ScreenRepaintScope
{
public:
    ScreenRepaintScope() : previous(flag()) { flag() = true; }
    ~ScreenRepaintScope() { flag() = previous; }
    static bool active() { return flag(); }

    ScreenRepaintScope(const ScreenRepaintScope &) = delete;
    ScreenRepaintScope &operator=(const ScreenRepaintScope &) = delete;

private:
    static bool &flag()
    {
        static bool repainting = false;
        return repainting;
    }
    bool previous;
};

#endif
