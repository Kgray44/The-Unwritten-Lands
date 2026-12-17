#include "UI/WayfinderMenu.h"

void SWayfinderMenu::Keybinds()
{
    Kicker=TEXT("SETTINGS     /     KEYBINDS");
    const auto& Actions=AHorizonController::Bindings();
    if (BindingGroup.IsEmpty())
    {
        Title=TEXT("Keybinds");
        Detail=TEXT("Keyboard and mouse. F10 or controller Menu always opens this book. Esc or controller B goes back.");
        FString Previous;
        for (const auto& Action : Actions)
        {
            if (Previous==Action.Group) continue;
            Previous=Action.Group;
            Add(Previous,[this,Previous]{ BindingGroup=Previous; BindingNote.Reset(); Show(Page); });
        }
        Add(TEXT("Restore defaults"),[this]{
            Ask(TEXT("Restore all keyboard and mouse bindings for this player?"),TEXT("Restore defaults"),[this]{
                Session->PC->ResetLocalKeys(BindingNote);
                Show(EFieldPage::Controls);
            });
        });
    }
    else
    {
        Title=BindingGroup;
        Detail=TEXT("Select an action, then press its new key. Swapping two actions requires confirmation.");
        for (const auto& Action : Actions)
        {
            if (Action.Group!=BindingGroup) continue;
            const FKey Original=Action.Original;
            if (Capturing.IsValid() && Original!=Capturing) continue;
            Add(Action.Label,[this,Original]{
                if (Capturing.IsValid()) CaptureBinding(EKeys::Escape);
                else { Capturing=Original; BindingNote.Reset(); Show(Page); }
            },Capturing.IsValid() ? TEXT("Listening…") : Session->PC->KeyLabel(Original));
        }
        if (Capturing.IsValid())
        {
            Detail=TEXT("Press a key or mouse button. Esc cancels.");
            Add(TEXT("Cancel"),[this]{ CaptureBinding(EKeys::Escape); });
            return;
        }
    }
    if (!BindingNote.IsEmpty()) Detail=BindingNote;
    Add(TEXT("Back"),[this]{ Back(); });
}

void SWayfinderMenu::CaptureBinding(FKey Physical)
{
    const FKey Original=Capturing;
    Capturing=FKey();
    if (Physical==EKeys::Escape || Physical==EKeys::F10 || Physical.IsGamepadKey())
    {
        BindingNote=TEXT("Binding unchanged.");
        Show(Page);
        return;
    }
    auto Apply=[this,Physical,Original]{
        if (!Session->PC.IsValid()) return;
        Session->PC->BindLocalKey(Original,Physical,BindingNote);
        Show(EFieldPage::Controls);
    };
    for (const auto& Row : AHorizonController::Bindings())
        if (Row.Original!=Original && Session->PC->BoundKey(Row.Original)==Physical)
        {
            Ask(FString::Printf(TEXT("%s already uses this key. Move it to %s and swap both bindings?"),
                *Row.Label,*Session->PC->KeyLabel(Original)),TEXT("Swap keys"),MoveTemp(Apply));
            return;
        }
    Apply();
}
