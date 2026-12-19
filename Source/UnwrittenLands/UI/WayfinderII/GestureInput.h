#pragma once

namespace WayfinderII
{
// Missing is the original hold behaviour. Protected represents an unreadable,
// unrecognised or conflicting file and must never be used to allow a write.
enum class EGestureInput { Missing, Hold, Press, Protected };

EGestureInput ReadGestureInput(const wchar_t* File);
bool SaveGestureInput(const wchar_t* File,const wchar_t* Staging,EGestureInput Previous,bool Press);
}
