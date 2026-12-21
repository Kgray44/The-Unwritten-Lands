#include "FieldVideo.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/SWindow.h"
#include "HDRHelper.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_6.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace FieldVideo
{
FPanel Panel(bool Log)
{
    FPanel P;
    P.Reason=TEXT("HDR needs a supported Windows game window.");
#if PLATFORM_WINDOWS
    auto* Client=GEngine ? GEngine->GameViewport.Get() : nullptr;
    auto* View=Client ? Client->Viewport : nullptr;
    auto* Settings=GEngine ? GEngine->GetGameUserSettings() : nullptr;
    if (!Settings || !View || !FSlateApplication::IsInitialized() || !Client->GetWindow()) return P;
    const auto Window=Client->GetWindow();
    auto Renderer=FSlateApplication::Get().GetRenderer();
    if (!Renderer || !Window->GetNativeWindow()) return P;
    auto* Handle=static_cast<HWND>(Window->GetNativeWindow()->GetOSWindowHandle());
    if (!Handle || !IsWindow(Handle)) return P;
    HMONITOR Monitor=MonitorFromWindow(Handle,MONITOR_DEFAULTTONULL);
    MONITORINFOEXW Info{};
    Info.cbSize=sizeof(Info);
    if (!Monitor || !GetMonitorInfoW(Monitor,&Info)) return P;
    P.Name=Info.szDevice;
    DISPLAY_DEVICEW Device{};
    Device.cb=sizeof(Device);
    if (EnumDisplayDevicesW(Info.szDevice,0,&Device,EDD_GET_DEVICE_INTERFACE_NAME))
        P.Key=FString::Printf(TEXT("%08x"),FCrc::StrCrc32(Device.DeviceID));
    P.Reason=TEXT("This display is not reporting active HDR. Check the selected screen and Windows HDR.");
    bool OS=false;
    UINT32 N=0,M=0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&N,&M)==ERROR_SUCCESS && N>0 && N<256 && M>0 && M<1024)
    {
        TArray<DISPLAYCONFIG_PATH_INFO> Paths;
        TArray<DISPLAYCONFIG_MODE_INFO> Modes;
        Paths.SetNumZeroed(N);
        Modes.SetNumZeroed(M);
        if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&N,Paths.GetData(),&M,Modes.GetData(),nullptr)==ERROR_SUCCESS)
        for (UINT32 I=0;I<N;++I)
        {
            const auto& A=Paths[I].sourceInfo;
            const auto& B=Paths[I].targetInfo;
            DISPLAYCONFIG_SOURCE_DEVICE_NAME Source{};
            Source.header={DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,sizeof(Source),A.adapterId,A.id};
            if (DisplayConfigGetDeviceInfo(&Source.header)!=ERROR_SUCCESS || FCString::Stricmp(Info.szDevice,Source.viewGdiDeviceName)) continue;
            DISPLAYCONFIG_TARGET_DEVICE_NAME Target{};
            Target.header={DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,sizeof(Target),B.adapterId,B.id};
            if (DisplayConfigGetDeviceInfo(&Target.header)==ERROR_SUCCESS)
            {
                if (Target.monitorFriendlyDeviceName[0]) P.Name=Target.monitorFriendlyDeviceName;
                if (Target.monitorDevicePath[0]) P.Key=FString::Printf(TEXT("%08x"),FCrc::StrCrc32(Target.monitorDevicePath));
            }
            DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO Color{};
            Color.header={DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO,sizeof(Color),B.adapterId,B.id};
            if (DisplayConfigGetDeviceInfo(&Color.header)==ERROR_SUCCESS)
                OS=Color.advancedColorSupported && Color.advancedColorEnabled;
#if defined(NTDDI_WIN11_GA) && NTDDI_VERSION >= NTDDI_WIN11_GA
            DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2 State{};
            State.header={DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2,sizeof(State),B.adapterId,B.id};
            if (DisplayConfigGetDeviceInfo(&State.header)==ERROR_SUCCESS)
                OS=State.highDynamicRangeSupported && State.activeColorMode==DISPLAYCONFIG_ADVANCED_COLOR_MODE_HDR;
#endif
            if (Log) UE_LOG(LogTemp,Display,TEXT("RADIANCE_OUTPUT name=%s key=%s adapter=%08x:%08x target=%u bits=%u flags=%u Hz=%.3f"),
                *P.Name,*P.Key,B.adapterId.HighPart,B.adapterId.LowPart,B.id,Color.bitsPerColorChannel,Color.value,
                double(B.refreshRate.Numerator)/FMath::Max(1u,B.refreshRate.Denominator));
            break;
        }
    }
    const auto Pos=Window->GetPositionInScreen();
    FHDRMetaData Meta{};
    HDRGetMetaDataForWindow(Meta,Pos,Pos+Window->GetSizeInScreen(),Handle);
    if (FMath::IsFinite(Meta.MaximumLuminanceInNits) && Meta.bHDRSupported && Meta.MaximumLuminanceInNits>0.f)
        P.Suggested=FMath::Clamp(50*FMath::RoundToInt(Meta.MaximumLuminanceInNits/50.f),300,2000);
    // Windows metadata for the window returns SDR defaults until HDR is
    // enabled. For first activation use the RHI's matched physical monitor.
    bool Supported=Meta.bHDRSupported;
    if (GDynamicRHI && !IsHDREnabled())
    {
        FDisplayInformationArray Displays;
        RHIGetDisplaysInformation(Displays);
        const auto& R=Info.rcMonitor;
        for (const auto& D:Displays)
        {
            if (D.DesktopCoordinates!=FIntRect(R.left,R.top,R.right,R.bottom)) continue;
            Supported=D.bHDRSupported;
            if (Supported && FMath::IsFinite(D.MaximumLuminanceInNits) && D.MaximumLuminanceInNits>0.f)
                P.Suggested=FMath::Clamp(50*FMath::RoundToInt(D.MaximumLuminanceInNits/50.f),300,2000);
            break;
        }
    }
    int32 Format=-1,Space=-1;
    if (GDynamicRHI && FCString::Stricmp(GDynamicRHI->GetName(),TEXT("D3D12"))==0)
    {
        auto* Rhi=static_cast<FRHIViewport*>(Renderer->GetViewportResource(*Window));
        auto* Chain=Rhi ? static_cast<IDXGISwapChain1*>(Rhi->GetNativeSwapChain()) : nullptr;
        DXGI_SWAP_CHAIN_DESC1 Desc{};
        if (Chain && SUCCEEDED(Chain->GetDesc1(&Desc))) Format=int32(Desc.Format);
        IDXGIOutput* OutputDevice=nullptr;
        if (Chain && SUCCEEDED(Chain->GetContainingOutput(&OutputDevice)) && OutputDevice)
        {
            IDXGIOutput6* Out=nullptr;
            if (SUCCEEDED(OutputDevice->QueryInterface(IID_PPV_ARGS(&Out))) && Out)
            {
                DXGI_OUTPUT_DESC1 D{};
                if (SUCCEEDED(Out->GetDesc1(&D)) && D.Monitor==Monitor)
                {
                    Space=int32(D.ColorSpace);
                    if (Space==DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 && D.MaxLuminance>0.f)
                        P.Suggested=FMath::Clamp(50*FMath::RoundToInt(D.MaxLuminance/50.f),300,2000);
                }
                Out->Release();
            }
            OutputDevice->Release();
        }
    }
    const int32 Output=int32(View->GetDisplayOutputFormat());
    P.Available=OS && !P.Key.IsEmpty() && (Supported || Space==DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020) && IsHDRAllowed() && Settings->SupportsHDRDisplayOutput();
    const bool PQ=(Output==3 || Output==4) && Format==DXGI_FORMAT_R10G10B10A2_UNORM;
    const bool Linear=(Output==5 || Output==6) && Format==DXGI_FORMAT_R16G16B16A16_FLOAT;
    P.Active=View->IsHDRViewport() && IsHDREnabled() && (PQ || Linear);
    if (P.Available)
        P.Reason=P.Active ? (PQ ? TEXT("HDR10 / PQ") : TEXT("Linear scRGB")) : TEXT("HDR available · currently SDR");
    else if (OS) P.Reason=TEXT("Windows advanced color is on but this game window cannot confirm HDR.");
    if (Log) UE_LOG(LogTemp,Display,TEXT("RADIANCE_SWAP display=%s OS=%d support=%d request=%d engine=%d view=%d device=%d gamut=%d dxgi=%d desktopSpace=%d suggested=%d"),
        *P.Name,int(OS),int(P.Available),int(Settings->IsHDREnabled()),int(IsHDREnabled()),int(View->IsHDRViewport()),
        Output,int(View->GetDisplayColorGamut()),Format,Space,P.Suggested);
#endif
    return P;
}
}
