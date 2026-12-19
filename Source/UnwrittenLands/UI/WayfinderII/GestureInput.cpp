#include "GestureInput.h"

#if defined(WAYFINDER_CHECK_INPUT)
#include <windows.h>
#else
#include "CoreMinimal.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif
#endif
#include <cstring>

namespace WayfinderII
{
#if defined(WAYFINDER_CHECK_INPUT) || PLATFORM_WINDOWS
EGestureInput ReadGestureInput(const wchar_t* File)
{
    const HANDLE Source=::CreateFileW(File,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if (Source==INVALID_HANDLE_VALUE)
    {
        const auto Failure=::GetLastError();
        return Failure==ERROR_FILE_NOT_FOUND || Failure==ERROR_PATH_NOT_FOUND ?
            EGestureInput::Missing : EGestureInput::Protected;
    }
    BY_HANDLE_FILE_INFORMATION Info{};
    char Bytes[6]{};
    DWORD Count=0;
    const bool Valid=::GetFileInformationByHandle(Source,&Info) &&
        !(Info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) &&
        !Info.nFileSizeHigh && Info.nFileSizeLow<=5 &&
        ::ReadFile(Source,Bytes,sizeof(Bytes),&Count,nullptr) && Count==Info.nFileSizeLow;
    ::CloseHandle(Source);
    if (Valid && Count==4 && !std::memcmp(Bytes,"Hold",4)) return EGestureInput::Hold;
    if (Valid && Count==5 && !std::memcmp(Bytes,"Press",5)) return EGestureInput::Press;
    return EGestureInput::Protected;
}

bool SaveGestureInput(const wchar_t* File,const wchar_t* Staging,EGestureInput Previous,bool Press)
{
    if (Previous==EGestureInput::Protected || ReadGestureInput(File)!=Previous) return false;
    const HANDLE Temp=::CreateFileW(Staging,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (Temp==INVALID_HANDLE_VALUE) return false;
    const DWORD Size=Press ? 5 : 4;
    DWORD Written=0;
    const bool Ready=::WriteFile(Temp,Press ? "Press" : "Hold",Size,&Written,nullptr) &&
        Written==Size && ::FlushFileBuffers(Temp);
    const bool Closed=::CloseHandle(Temp)!=0;
    const auto Next=Press ? EGestureInput::Press : EGestureInput::Hold;
    if (Ready && Closed && ReadGestureInput(Staging)==Next && ReadGestureInput(File)==Previous &&
        ::MoveFileExW(Staging,File,MOVEFILE_WRITE_THROUGH |
            (Previous==EGestureInput::Missing ? 0 : MOVEFILE_REPLACE_EXISTING))) return true;
    ::DeleteFileW(Staging);
    return false;
}
#else
EGestureInput ReadGestureInput(const wchar_t*) { return EGestureInput::Protected; }
bool SaveGestureInput(const wchar_t*,const wchar_t*,EGestureInput,bool) { return false; }
#endif
}
