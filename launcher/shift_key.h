// "Hold Shift while starting brings the launcher back." On Linux the X server is asked for its keyboard state; Wayland
// has no global key state (--launcher does the same there). On macOS the session's modifier state is read.
#pragma once

namespace osl {

bool ShiftHeldAtStart();

} // namespace osl
