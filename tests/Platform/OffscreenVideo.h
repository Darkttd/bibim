#pragma once

// Holds the SDL video subsystem on the offscreen driver for the whole test
// case, as the GameFramework does. On macOS it uses hidden Cocoa windows
// instead: the offscreen driver needs EGL_EXT_device_enumeration, which ANGLE
// does not have.
struct OffscreenVideo
{
    OffscreenVideo();
    ~OffscreenVideo();
};
