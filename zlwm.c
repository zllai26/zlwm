#include <X11/Xlib.h>
#include <unistd.h>

#define MAX(a, b) (((a) > (b)) ? (a) : (b)) // keep width and height at least 1 pixel

#define VERSION 0.2

int main(void) {
    Display *dpy;           // connection to X server
    XWindowAttributes attr; // stores window geometry (x, y, width, height)
    XButtonEvent start;     // stores initial click info when drag starts
    XEvent ev;              // holds incoming X11 events

    if (!(dpy = XOpenDisplay(NULL))) return 1;

    KeyCode raise_key = XKeysymToKeycode(dpy, XStringToKeysym("M"));
    KeyCode terminal_key = XKeysymToKeycode(dpy, XStringToKeysym("Return"));
    KeyCode launcher_key = XKeysymToKeysym(dpy, XStringToKeysym("A"));
    KeyCode close_key = XKeysymToKeycode(dpy, XStringToKeysym("C"));
    KeyCode printscreen_key = XKeysymToKeycode(dpy, XStringToKeysym("Print"));

    Window root = DefaultRootWindow(dpy);

    XGrabKey(dpy, raise_key, Mod1Mask,
             root, False, GrabModeAsync, GrabModeAsync); // Alt+M to raise

    XGrabKey(dpy, terminal_key, Mod1Mask,
             root, False, GrabModeAsync, GrabModeAsync); // Alt+Return for terminal

    XGrabKey(dpy, launcher_key, Mod1Mask,
             root, False, GrabModeAsync, GrabModeAsync); // Alt+A for Rofi

    XGrabKey(dpy, close_key, Mod1Mask,
             root, False, GrabModeAsync, GrabModeAsync); // Alt+C to close a window

    XGrabKey(dpy, printscreen_key, Mod1Mask,
             root, False, GrabModeAsync, GrabModeAsync); // Alt+Print for screenshot

    XGrabButton(dpy, 1, Mod1Mask, root, False,
                ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                GrabModeAsync, GrabModeAsync, None, None); // Alt+LeftClick to move

    XGrabButton(dpy, 3, Mod1Mask, root, False,
                ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                GrabModeAsync, GrabModeAsync, None, None); // Alt+RightClick to resize

    start.subwindow = None; // no window currently being dragged or resized

    // Set wallpaper once at startup before entering the event loop
    XFlush(dpy);
    if (fork() == 0) {
        char *cmd[] = { "feh", "--bg-fill", "/home/zilelai/Downloads/wallpaper2.JPG", NULL };
        execvp(cmd[0], cmd);
        _exit(1);
    }

    for (;;) {
        XNextEvent(dpy, &ev);

        if (ev.type == KeyPress && ev.xkey.keycode == terminal_key) {
            if (fork() == 0) {
                char *cmd[] = { "konsole", NULL };
                execvp(cmd[0], cmd);
                _exit(1);
            }
        }

        else if (ev.type == KeyPress && ev.xkey.keycode == launcher_key) {
            if (fork() == 0) {
                char *cmd[] = { "rofi", "-show", "drun", NULL };
                execvp(cmd[0], cmd);
                _exit(1);
            }
        }

        else if (ev.type == KeyPress && ev.xkey.keycode == printscreen_key) {
            if (fork() == 0) {
                char *cmd[] = { "spectacle", "-r", NULL };
                execvp(cmd[0], cmd);
                _exit(1);
            }
        }

        else if (ev.type == KeyPress && ev.xkey.keycode == close_key) {
            Window target = ev.xkey.subwindow; // target the window under pointer
            if (target == None) {
                Window focused;
                int revert;
                XGetInputFocus(dpy, &focused, &revert);

                if (focused != None && focused != root) {
                    target = focused;
                }
            }

            if (target != None) {
                XKillClient(dpy, target);
            }
        }

        else if (ev.type == KeyPress && ev.xkey.keycode == raise_key && ev.xkey.subwindow != None) {
            XRaiseWindow(dpy, ev.xkey.subwindow);
        }

        else if (ev.type == ButtonPress && ev.xbutton.subwindow != None) {
            XGetWindowAttributes(dpy, ev.xbutton.subwindow, &attr);
            start = ev.xbutton;
        }

        else if (ev.type == MotionNotify && start.subwindow != None) {
            int xdiff = ev.xmotion.x_root - start.x_root;
            int ydiff = ev.xmotion.y_root - start.y_root;
            XMoveResizeWindow(dpy, start.subwindow,
                              attr.x + (start.button == 1 ? xdiff : 0),
                              attr.y + (start.button == 1 ? ydiff : 0),
                              MAX(1, attr.width + (start.button == 3 ? xdiff : 0)),
                              MAX(1, attr.height + (start.button == 3 ? ydiff : 0)));
        }

        else if (ev.type == ButtonRelease) {
            start.subwindow = None;
        }
    }
}
