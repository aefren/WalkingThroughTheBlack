// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "SettingsMenu.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "Modal.h"
#include "Ring.h"
#include "SettingsCatalog.h"
#include "SettingsKeyboard.h"
#include "Speech.h"
#include "Text.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <algorithm>
#include <cstdlib>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    const size_t kVisibleRows = 10;
    const size_t kCategoryCount = 15;
    const char* const kCategories[kCategoryCount] = { "general", "sonar", "classification", "audio",
        "building", "speech", "hostile", "combat", "fighting", "neutral", "animal", "ally", "explorer", "movement", "camera" };
    struct SettingItem { const SettingsCatalog::Spec* spec; std::string original; std::string value; };
    bool g_open = false, g_preview = false, g_nextNear = true, g_windowClosePending = false;
    bool g_editAcceptPending = false, g_editChangedPending = false;
    bool g_editExitBarrier = false;
    SettingsKeyboard g_keyboard;
    int g_category = -1;
    size_t g_index = 0, g_firstVisible = 1, g_mouseActivate = 0;
    DWORD g_nearPlayed = 0, g_farPlayed = 0, g_anyPlayed = 0;
    MyGUI::Window* g_window = NULL;
    MyGUI::EditBox* g_edit = NULL;
    std::string g_editPrevious;
    std::vector<MyGUI::Button*> g_rows;
    std::vector<size_t> g_rowMap, g_pageItems;
    std::vector<SettingItem> g_items;

    void Say(const std::string& value) { Log::Write("Settings menu: " + value); Speech::Say(value, Speech::Interrupt, "settings-menu"); }
    std::string Humanize(const std::string& key) { std::string out = key; for (size_t i=0;i<out.size();++i) if(out[i]=='_') out[i]=' '; if(!out.empty()&&out[0]>='a'&&out[0]<='z') out[0]-='a'-'A'; return out; }
    std::string CategoryName(size_t category) { const std::string key=std::string("settings.category.")+kCategories[category]; return L10n::T(key.c_str()); }
    bool Parse(const std::string& text, double& value) { std::istringstream in(text); in.imbue(std::locale::classic()); return (in>>value)&&in.peek()==std::char_traits<char>::eof()&&_finite(value); }
    bool TrueValue(const std::string& value) { return !(value=="false"||value=="no"||value=="0"||value=="off"); }
    std::string Numeric(double value, SettingsCatalog::Kind kind) { return kind==SettingsCatalog::Integer ? Text::Number(static_cast<unsigned>(value+0.5)) : Text::Decimal(static_cast<float>(value),3); }

    std::string DisplayValue(const SettingItem& SettingItem)
    {
        if(SettingItem.spec->kind==SettingsCatalog::Boolean) return L10n::T(TrueValue(SettingItem.value)?"settings.on":"settings.off");
        if(SettingItem.spec->kind==SettingsCatalog::Text) { size_t count=SettingItem.value.empty()?0:1; for(size_t i=0;i<SettingItem.value.size();++i) if(SettingItem.value[i]==',')++count; return L10n::Format("settings.value_text_entries",Text::Number(count)); }
        double number=0; if(!Parse(SettingItem.value,number)) return SettingItem.value;
        if(SettingItem.spec->unit==SettingsCatalog::Percent) { if(SettingItem.spec->kind==SettingsCatalog::Decimal) number*=100; return L10n::Format("settings.value_percent",Text::Decimal(static_cast<float>(number),0)); }
        const char* unit="settings.value_plain";
        switch(SettingItem.spec->unit) { case SettingsCatalog::Milliseconds:unit="settings.value_ms";break; case SettingsCatalog::Seconds:unit="settings.value_seconds";break; case SettingsCatalog::Metres:unit="settings.value_metres";break; case SettingsCatalog::Degrees:unit="settings.value_degrees";break; case SettingsCatalog::Hertz:unit="settings.value_hertz";break; case SettingsCatalog::Multiplier:unit="settings.value_multiplier";break; case SettingsCatalog::Entries:unit="settings.value_entries";break; default:break; }
        return L10n::Format(unit,Numeric(number,SettingItem.spec->kind));
    }
    std::string ItemLabel(const SettingItem& SettingItem)
    {
        const std::string key=SettingItem.spec->key;
        if (key.compare(0, 8, "notices_") == 0 || key == "sonar_double_tap_ms" ||
            key == "sonar_location_before")
            return L10n::T(("settings." + key).c_str());
        const std::string casualtyPrefix = "combat_watch_", fightingPrefix = "combat_fighting_";
        const size_t prefixLength = key.compare(0, casualtyPrefix.size(), casualtyPrefix) == 0 ?
            casualtyPrefix.size() : key.compare(0, fightingPrefix.size(), fightingPrefix) == 0 ?
            fightingPrefix.size() : 0;
        if (prefixLength != 0)
            return L10n::T(("settings.radar." + key.substr(prefixLength)).c_str());
        if(key=="marker_panning_strength")return L10n::T("settings.audio.panning"); if(key=="marker_pitch_scale")return L10n::T("settings.audio.pitch_scale");
        if(key=="marker_pitch_distance_metres")return L10n::T("settings.audio.pitch_distance"); if(key=="marker_fade_metres")return L10n::T("settings.audio.fade_distance");
        if(key=="marker_near_metres")return L10n::T("settings.audio.near_distance"); if(key=="marker_near_ms")return L10n::T("settings.audio.near_interval");
        if(key=="marker_far_ms")return L10n::T("settings.audio.far_interval"); if(key=="marker_stagger_ms")return L10n::T("settings.audio.stagger");
        return Humanize(key);
    }
    size_t PageSettingCount(){return g_pageItems.size();} bool IsAudioPage(){return g_category>=0&&std::string(kCategories[g_category])=="audio";}
    size_t PreviewRow(){return PageSettingCount()+1;} size_t BackRow(){return PageSettingCount()+(IsAudioPage()?2:1);} size_t PageRowCount(){return g_category<0?kCategoryCount+2:BackRow();}
    SettingItem* CurrentItem(){return g_category>=0&&g_index>=1&&g_index<=PageSettingCount()?&g_items[g_pageItems[g_index-1]]:NULL;}
    std::string RowCaption(size_t row)
    {
        if(g_category<0){if(row>=1&&row<=kCategoryCount)return CategoryName(row-1);if(row==kCategoryCount+1)return L10n::T("settings.save");return L10n::T("settings.discard");}
        if(row>=1&&row<=PageSettingCount()){const SettingItem& SettingItem=g_items[g_pageItems[row-1]];return L10n::Format("settings.row",ItemLabel(SettingItem),DisplayValue(SettingItem));}
        if(IsAudioPage()&&row==PreviewRow())return L10n::T(g_preview?"settings.preview.stop":"settings.preview.start"); return L10n::T("settings.categories.back");
    }
    void RefreshWindow()
    {
        const size_t count=PageRowCount(); if(g_index==0)g_firstVisible=1;else if(g_index<g_firstVisible)g_firstVisible=g_index;else if(g_index>=g_firstVisible+kVisibleRows)g_firstVisible=g_index-kVisibleRows+1;
        const size_t maxFirst=count>kVisibleRows?count-kVisibleRows+1:1;if(g_firstVisible>maxFirst)g_firstVisible=maxFirst;g_rowMap.assign(g_rows.size(),0);
        for(size_t i=0;i<g_rows.size();++i){const size_t row=g_firstVisible+i;const bool visible=row<=count&&g_edit==NULL;g_rows[i]->setVisible(visible);if(visible){g_rows[i]->setCaption(RowCaption(row));g_rows[i]->setStateSelected(g_index==row);g_rowMap[i]=row;}}
    }
    void StopPreview(){g_preview=false;g_nearPlayed=g_farPlayed=g_anyPlayed=0;MarkerAudio::Reset(MarkerAudio::SettingsPreview);RefreshWindow();}
    SettingItem* Find(const char* key){for(size_t i=0;i<g_items.size();++i)if(g_items[i].spec->key==std::string(key))return &g_items[i];return NULL;}
    Config::PositionalAudioSettings AudioValues()
    {
        Config::PositionalAudioSettings out=Config::GetPositionalAudioSettings();double value=0;SettingItem* SettingItem=NULL;
#define SET_AUDIO(key,field,type) SettingItem=Find(key);if(SettingItem!=NULL&&Parse(SettingItem->value,value))out.field=static_cast<type>(value)
        SET_AUDIO("marker_panning_strength",panningStrength,float);SET_AUDIO("marker_pitch_scale",pitchScale,float);SET_AUDIO("marker_pitch_distance_metres",pitchDistanceMetres,unsigned);SET_AUDIO("marker_fade_metres",fadeMetres,unsigned);SET_AUDIO("marker_near_metres",nearMetres,unsigned);SET_AUDIO("marker_near_ms",nearMs,unsigned);SET_AUDIO("marker_far_ms",farMs,unsigned);SET_AUDIO("marker_stagger_ms",staggerMs,unsigned);
#undef SET_AUDIO
        return out;
    }
    bool Play(bool nearSound)
    {
        const Config::PositionalAudioSettings a=AudioValues();const float distance=nearSound?static_cast<float>((std::max)(1u,a.nearMetres/2u)):static_cast<float>(a.nearMetres+(std::max)(25u,a.nearMetres/2u));const float diagonal=distance*0.70710678f;
        const MarkerMath::Mix mix=MarkerMath::Calculate(distance,nearSound?-diagonal:diagonal,nearSound?diagonal:-diagonal,a.panningStrength,a.pitchScale,a.pitchDistanceMetres,a.fadeMetres,a.nearMetres,a.nearMs,a.farMs);const unsigned voice=nearSound?1u:2u;
        if(!MarkerAudio::Prepare(voice,MarkerAudio::Item1,MarkerAudio::SettingsPreview)||!MarkerAudio::PlaySelection(voice,mix.pan,mix.pitch,mix.volume,0,MarkerAudio::SettingsPreview)){StopPreview();Say(L10n::T("settings.preview.failed"));return false;}
        const DWORD now=GetTickCount();if(nearSound)g_nearPlayed=now;else g_farPlayed=now;g_anyPlayed=now;g_nextNear=!nearSound;Log::Write(std::string("Settings preview: ")+(nearSound?"near left front":"far right rear")+"; metres "+Text::Decimal(distance,3)+"; pan "+Text::Decimal(mix.pan,3)+"; pitch "+Text::Decimal(mix.pitch,3)+"; volume "+Text::Decimal(mix.volume,3)+"; interval_ms "+Text::Number(mix.interval));return true;
    }
    void RestartPreview(bool continuous){MarkerAudio::Reset(MarkerAudio::SettingsPreview);g_preview=continuous;g_nearPlayed=g_farPlayed=g_anyPlayed=0;g_nextNear=true;RefreshWindow();Play(true);}
    void BuildPage(){g_pageItems.clear();if(g_category>=0)for(size_t i=0;i<g_items.size();++i)if(g_items[i].spec->category==std::string(kCategories[g_category]))g_pageItems.push_back(i);g_index=0;g_firstVisible=1;RefreshWindow();}
    void Announce(){if(g_index==0){Say(g_category<0?L10n::Format("settings.guide.categories",Text::Number(kCategoryCount)):L10n::Format("settings.guide.category",CategoryName(g_category),Text::Number(PageSettingCount())));return;}std::string text=RowCaption(g_index);SettingItem* SettingItem=CurrentItem();if(SettingItem!=NULL){const char* kind=SettingItem->spec->kind==SettingsCatalog::Text?"settings.text":SettingItem->spec->kind==SettingsCatalog::Boolean?"settings.checkbox":"settings.slider";text=L10n::Format(kind,text);if(!SettingItem->spec->live)text+=". "+L10n::T("settings.restart");}Say(text+". "+Ring::Position(g_index,PageRowCount()));}
    void Adjust(SettingItem& SettingItem,int direction){if(SettingItem.spec->kind==SettingsCatalog::Text)return;if(SettingItem.spec->kind==SettingsCatalog::Boolean)SettingItem.value=TrueValue(SettingItem.value)?"false":"true";else{double number=SettingItem.spec->minimum;Parse(SettingItem.value,number);number+=(SettingItem.spec->step*direction);number=(std::max)(SettingItem.spec->minimum,(std::min)(SettingItem.spec->maximum,number));SettingItem.value=Numeric(number,SettingItem.spec->kind);}RefreshWindow();Say(L10n::Format("settings.row",ItemLabel(SettingItem),DisplayValue(SettingItem)));if(SettingItem.spec->live&&IsAudioPage())RestartPreview(g_preview);}
    void OnEditAccept(MyGUI::EditBox* edit)
    {
        if (edit == g_edit) g_editAcceptPending = true;
    }

    void OnEditChange(MyGUI::EditBox* edit)
    {
        if (edit == g_edit) g_editChangedPending = true;
    }

    void FinishEdit(bool accept)
    {
        g_editAcceptPending = g_editChangedPending = false;
        if (g_edit == NULL) return;
        g_editExitBarrier = accept;
        SettingItem* item = CurrentItem();
        if (accept && item != NULL) item->value = g_edit->getOnlyText().asUTF8();
        MyGUI::EditBox* edit = g_edit;
        g_edit = NULL;
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        if (input != NULL && input->getKeyFocusWidget() == edit)
            input->resetKeyFocusWidget(edit);
        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (gui != NULL) gui->destroyWidget(edit);
        RefreshWindow();
        // The selected row remains the same. It is visible again after leaving
        // the editor and receives both the native focus and the spoken result.
        if (input != NULL)
            for (size_t i = 0; i < g_rows.size(); ++i)
                if (g_rowMap[i] == g_index) input->setKeyFocusWidget(g_rows[i]);
        if (item != NULL)
            Say(L10n::Format(accept ? "settings.edit.finished" : "settings.edit.cancelled",
                ItemLabel(*item), DisplayValue(*item)));
    }

    void BeginEdit(SettingItem& item)
    {
        if (g_window == NULL || g_edit != NULL) return;
        MyGUI::Widget* client = g_window->getClientWidget();
        if (client == NULL) return;
        g_editAcceptPending = g_editChangedPending = false;
        g_edit = client->createWidgetReal<MyGUI::EditBox>("EditBox", 0.04f, 0.20f,
            0.92f, 0.25f, MyGUI::Align::HStretch | MyGUI::Align::Top, "WttbSettingsEdit");
        g_edit->setEditMultiLine(false);
        g_edit->setMaxTextLength(8192);
        g_edit->setOnlyText(item.value);
        g_edit->eventEditSelectAccept += MyGUI::newDelegate(OnEditAccept);
        g_edit->eventEditTextChange += MyGUI::newDelegate(OnEditChange);
        g_editPrevious = item.value;
        RefreshWindow();
        MyGUI::InputManager::getInstance().setKeyFocusWidget(g_edit);
        g_edit->setTextSelection(0, g_edit->getTextLength());
        Say(L10n::Format("settings.edit.started", ItemLabel(item), item.value));
    }
    bool Changed(){for(size_t i=0;i<g_items.size();++i)if(g_items[i].value!=g_items[i].original)return true;return false;}
    bool RelationshipsValid(){const char* keys[]={"explorer_view_very_near_metres","explorer_view_near_metres","explorer_view_medium_metres","explorer_view_far_metres"};double v[4]={};for(size_t i=0;i<4;++i){SettingItem* x=Find(keys[i]);if(x==NULL||!Parse(x->value,v[i]))return false;}if(!(v[0]<v[1]&&v[1]<v[2]&&v[2]<v[3]))return false;SettingItem* n=Find("hostile_watch_near_metres");SettingItem* m=Find("hostile_watch_medium_metres");double nv=0,mv=0;if(n==NULL||m==NULL||!Parse(n->value,nv)||!Parse(m->value,mv)||mv<nv)return false;SettingItem* lo=Find("camera_zoom_min_metres");SettingItem* hi=Find("camera_zoom_max_metres");double lv=0,hv=0;return lo!=NULL&&hi!=NULL&&Parse(lo->value,lv)&&Parse(hi->value,hv)&&lv<=hv;}
    void DestroyWindow()
    {
        g_keyboard.Detach(::key != NULL ? ::key->keyboard : NULL);
        g_editAcceptPending = g_editChangedPending = false;
        g_editExitBarrier = false;
        g_edit = NULL;
        MyGUI::Window* window = g_window;
        g_window = NULL;
        g_rows.clear();
        g_rowMap.clear();
        if (window != NULL)
        {
            MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
            if (gui != NULL) gui->destroyWidget(window);
        }
    }
    void Close(bool saved,int key,bool announce){if(!g_open)return;const bool changed=Changed();StopPreview();DestroyWindow();g_open=false;g_category=-1;g_index=0;g_mouseActivate=0;g_windowClosePending=false;Modal::Leave(key);if(announce)Say(L10n::T(saved?"settings.saved":changed?"settings.discarded":"settings.closed"));}
    bool Save(){if(!RelationshipsValid()){Say(L10n::T("settings.relationship.invalid"));return false;}std::vector<Config::SettingValue> changed;bool restart=false;for(size_t i=0;i<g_items.size();++i)if(g_items[i].value!=g_items[i].original){Config::SettingValue v;v.key=g_items[i].spec->key;v.value=g_items[i].value;changed.push_back(v);if(!g_items[i].spec->live)restart=true;}if(!changed.empty()&&!Config::SaveSettingValues(changed)){Say(L10n::T("settings.save.failed"));return false;}Config::ApplyPositionalAudioSettings(AudioValues());SettingItem* locationBefore=Find("sonar_location_before");if(locationBefore!=NULL)Config::ApplySonarLocationBefore(TrueValue(locationBefore->value));Log::Write("Settings menu: saved "+Text::Number(changed.size())+" changed values; restart_required="+std::string(restart?"true":"false")+".");if(restart)Say(L10n::T("settings.saved.restart"));return true;}
    void Activate(int key){if(g_index==0){Announce();return;}if(g_category<0){if(g_index<=kCategoryCount){g_category=static_cast<int>(g_index-1);BuildPage();Announce();return;}if(g_index==kCategoryCount+1){if(Save())Close(true,key,true);return;}Close(false,key,true);return;}SettingItem* SettingItem=CurrentItem();if(SettingItem!=NULL){if(SettingItem->spec->kind==SettingsCatalog::Boolean)Adjust(*SettingItem,1);else if(SettingItem->spec->kind==SettingsCatalog::Text)BeginEdit(*SettingItem);else if(SettingItem->spec->live&&IsAudioPage())RestartPreview(g_preview);else Announce();return;}if(IsAudioPage()&&g_index==PreviewRow()){if(g_preview){StopPreview();Say(L10n::T("settings.preview.stopped"));}else{RestartPreview(true);Say(L10n::T("settings.preview.started"));}return;}StopPreview();g_category=-1;BuildPage();Announce();}
    void OnButtonPress(MyGUI::Widget* sender){if(!g_open||sender==NULL)return;const std::string prefix="WttbSettingsRow",name=sender->getName();if(name.compare(0,prefix.size(),prefix)!=0)return;const int slot=std::atoi(name.c_str()+prefix.size());if(slot<0||static_cast<size_t>(slot)>=g_rowMap.size()||g_rowMap[slot]==0)return;g_index=g_rowMap[slot];RefreshWindow();g_mouseActivate=g_index;}
    void OnWindowButton(MyGUI::Window*,const std::string& name){if(g_open&&name=="close")g_windowClosePending=true;}
    void CreateVisualWindow(){MyGUI::Gui* gui=MyGUI::Gui::getInstancePtr();if(gui==NULL)throw 0;g_window=gui->createWidgetReal<MyGUI::Window>("Kenshi_WindowCX",0.20f,0.10f,0.60f,0.80f,MyGUI::Align::Center,"Window","WttbSettingsWindow");g_window->setCaption(L10n::T("settings.title"));g_window->eventWindowButtonPressed+=MyGUI::newDelegate(OnWindowButton);MyGUI::Widget* client=g_window->getClientWidget();if(client==NULL)throw 0;for(size_t i=0;i<kVisibleRows;++i){MyGUI::Button* button=client->createWidgetReal<MyGUI::Button>("Kenshi_Button1",0.04f,0.02f+0.095f*static_cast<float>(i),0.92f,0.08f,MyGUI::Align::Top|MyGUI::Align::HStretch,"WttbSettingsRow"+Text::Number(i));button->eventMouseButtonClick+=MyGUI::newDelegate(OnButtonPress);g_rows.push_back(button);}RefreshWindow();}
}
namespace SettingsMenu
{
    bool IsOpen(){return g_open;}
    void Open()
    {
        try
        {
            if (g_open) return;
            if (!Modal::Enter("mod settings"))
            {
                Say(L10n::T("settings.unavailable"));
                return;
            }
            size_t count = 0;
            const SettingsCatalog::Spec* specs = SettingsCatalog::All(count);
            std::vector<Config::SettingValue> values(count);
            for (size_t i = 0; i < count; ++i) values[i].key = specs[i].key;
            if (!Config::LoadSettingOverrides(values)) throw 0;
            g_items.clear();
            for (size_t i = 0; i < count; ++i)
            {
                SettingItem item;
                item.spec = &specs[i];
                item.value = values[i].value;
                item.original = item.value;
                if (item.spec->kind == SettingsCatalog::Boolean)
                    item.value = item.original = TrueValue(item.value) ? "true" : "false";
                g_items.push_back(item);
            }
            g_category = -1;
            g_index = 0;
            g_firstVisible = 1;
            g_mouseActivate = 0;
            g_windowClosePending = false;
            if (!g_keyboard.Attach(::key != NULL ? ::key->keyboard : NULL))
            {
                Log::Write("Settings menu: could not acquire Escape input filter.");
                throw 0;
            }
            g_open = true;
            BuildPage();
            CreateVisualWindow();
            Log::Write("Settings menu: opened with Ctrl+comma; " +
                Text::Number(count) + " settings in " + Text::Number(kCategoryCount) +
                " categories; Escape input filter active.");
            Announce();
        }
        catch (...)
        {
            DestroyWindow();
            g_open = false;
            Modal::Leave(0);
            Say(L10n::T("settings.unavailable"));
        }
    }
    void Tick()
    {
        try
        {
            if (!g_open) return;
            if (!g_keyboard.Owns(::key != NULL ? ::key->keyboard : NULL))
            {
                Log::Write("Settings menu: keyboard receiver changed; closing safely.");
                Close(false, 0, false);
                Say(L10n::T("settings.unavailable"));
                return;
            }
            if (g_editExitBarrier && !::key->keyboard->isKeyDown(OIS::KC_RETURN) &&
                !::key->keyboard->isKeyDown(OIS::KC_NUMPADENTER))
                g_editExitBarrier = false;
            if (g_windowClosePending) { Close(false, 0, true); return; }
            if (g_keyboard.TakeEscape())
            {
                Log::Write("Settings menu: Escape consumed before Kenshi input.");
                g_mouseActivate = 0;
                if (g_edit != NULL) FinishEdit(false);
                else Say(L10n::T("settings.escape"));
                return;
            }
            if (g_editAcceptPending) { FinishEdit(true); return; }
            if (g_editChangedPending && g_edit != NULL)
            {
                g_editChangedPending = false;
                const std::string current = g_edit->getOnlyText().asUTF8();
                if (current != g_editPrevious)
                {
                    g_editPrevious = current;
                    Say(L10n::Format("settings.edit.changed", current));
                }
            }
            if (g_mouseActivate != 0)
            {
                g_index = g_mouseActivate;
                g_mouseActivate = 0;
                Activate(0);
                return;
            }
            if (!g_preview) return;
            const Config::PositionalAudioSettings a = AudioValues();
            const DWORD now = GetTickCount();
            if (g_anyPlayed != 0 && now - g_anyPlayed < a.staggerMs) return;
            const bool nearDue = g_nearPlayed == 0 || now - g_nearPlayed >= a.nearMs;
            const bool farDue = g_farPlayed == 0 || now - g_farPlayed >= a.farMs;
            if (nearDue || farDue) Play(nearDue && (!farDue || g_nextNear));
        }
        catch (...)
        {
            Close(false, 0, false);
            Say(L10n::T("settings.unavailable"));
        }
    }
    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            // Escape is exclusively owned by the OIS filter, even if the player
            // has assigned it to an action in an older configuration.
            if (!g_open || g_edit != NULL || g_editExitBarrier ||
                code == static_cast<int>(OIS::KC_ESCAPE)) return;
            if (Keys::GameplayOf(code, shift, control, alt) == Keys::ModSettings)
            {
                Close(false, code, true);
                return;
            }
            if (control || alt) return;
            const Keys::Action action = Keys::Of(code, shift);
            SettingItem* item = CurrentItem();
            if (action == Keys::Back)
            {
                if (g_category >= 0)
                {
                    StopPreview();
                    g_category = -1;
                    BuildPage();
                    Announce();
                }
                else Close(false, code, true);
            }
            else if ((action == Keys::Decrease || action == Keys::Increase) && item != NULL)
                Adjust(*item, action == Keys::Increase ? 1 : -1);
            else if (action == Keys::Activate) Activate(code);
            else if (action == Keys::Repeat) Announce();
            else if (Keys::GameplayOf(code, shift, control, alt) == Keys::Describe && item != NULL)
                Say(L10n::Format("settings.description", ItemLabel(*item), Humanize(item->spec->key),
                    item->spec->live ? L10n::T("settings.applies.live") : L10n::T("settings.restart")) +
                    ". " + L10n::Format("settings.range", Numeric(item->spec->minimum, item->spec->kind),
                    Numeric(item->spec->maximum, item->spec->kind)));
            else if (Ring::Move(action, g_index, PageRowCount()))
            {
                RefreshWindow();
                Announce();
            }
        }
        catch (...)
        {
            Close(false, 0, false);
            Say(L10n::T("settings.unavailable"));
        }
    }
    void Reset(){if(!g_open)return;StopPreview();DestroyWindow();g_open=false;g_category=-1;g_index=0;g_mouseActivate=0;g_windowClosePending=false;Modal::Leave(0);}
}
