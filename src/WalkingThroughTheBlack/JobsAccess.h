// Walking Through the Black - GPL-3.0-or-later
#pragma once
class MainBarGUI;
namespace JobsAccess
{
    bool IsOpen();
    void Open(MainBarGUI* mainbar);
    void Toggle(MainBarGUI* mainbar);
    void Tick(MainBarGUI* mainbar, bool eligible);
    void HandleKey(MainBarGUI* mainbar, int code, bool shift, bool control, bool alt);
    void Reset();
    void BeginLoad();
    void EndLoad();
}
