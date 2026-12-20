// Include immediately after Send inside FDevicePrompt::Input. Never
// perform another Read for this observation (it would replace the ticket).
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (View.Pin==-3 && K==Key::Use && FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")) &&
            FParse::Param(FCommandLine::Get(),TEXT("BookRoute")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
            FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
            !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
        {
            UE_LOG(LogTemp,Display,TEXT("BENCH_USE verb=\"%s\" allowed=%d accepted=%d"),
                *View.Verb,int(View.Allowed),int(Answer.Accepted));
        }
#endif
