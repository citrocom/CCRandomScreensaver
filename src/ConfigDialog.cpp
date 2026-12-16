// SPDX-License-Identifier: GPL-3.0-or-later
// CCRandomScreensaver - Copyright (C) 2026 Markus Debus, CITRO Computer
//
// ConfigDialog.cpp - Settings dialog.
//
// Lists all installed screensavers with a check box each. Unchecked entries
// are stored as "excluded" and never chosen. Additional buttons let the user
// preview a single screensaver, open its own settings, or test the random
// mode with the current (not yet saved) choices.

#include "ConfigDialog.h"
#include "Common.h"
#include "ScreensaverList.h"
#include "Settings.h"
#include "resource.h"
#include "version.h"

#include <commctrl.h>

#include <string>
#include <vector>

namespace ccrs {
namespace {

struct DialogState {
    Settings original;                    // as loaded - restored on Cancel after "Test random"
    std::vector<ScreensaverInfo> savers;  // list content (index = item lParam)
    bool initializing = true;             // suppresses change notifications while filling the list
    bool savedForTest = false;            // "Test random" had to save the settings
    HICON iconLarge = nullptr;
    HICON iconSmall = nullptr;
};

DialogState* GetState(HWND dialog)
{
    return reinterpret_cast<DialogState*>(GetWindowLongPtrW(dialog, DWLP_USER));
}

HWND List(HWND dialog)
{
    return GetDlgItem(dialog, IDC_LIST);
}

// --- Tooltips ---------------------------------------------------------------

void AddTooltip(HWND tooltip, HWND dialog, int controlId, const wchar_t* text)
{
    TTTOOLINFOW tool{};
    tool.cbSize = sizeof(tool);
    tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    tool.hwnd = dialog;
    tool.uId = reinterpret_cast<UINT_PTR>(GetDlgItem(dialog, controlId));
    tool.lpszText = const_cast<wchar_t*>(text);
    SendMessageW(tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
}

void CreateTooltips(HWND dialog)
{
    HWND tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                   CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, dialog, nullptr,
                                   GetModuleHandleW(nullptr), nullptr);
    if (!tooltip)
        return;
    SendMessageW(tooltip, TTM_SETMAXTIPWIDTH, 0, 360);  // enables line wrapping
    SendMessageW(tooltip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 15000);

    AddTooltip(tooltip, dialog, IDC_LIST,
               L"All screensavers found on this computer. Only checked entries take part in the random "
               L"selection. Newly installed screensavers are checked automatically.");
    AddTooltip(tooltip, dialog, IDC_SELECT_ALL, L"Include all screensavers.");
    AddTooltip(tooltip, dialog, IDC_SELECT_NONE,
               L"Exclude all screensavers (then check the ones you want). If none is checked, a blank "
               L"screen is shown.");
    AddTooltip(tooltip, dialog, IDC_PREVIEW_SELECTED,
               L"Starts the selected screensaver full screen. Move the mouse or press a key to end it. "
               L"(Double-clicking an entry does the same.)");
    AddTooltip(tooltip, dialog, IDC_SETTINGS_SELECTED, L"Opens the own settings of the selected screensaver.");
    AddTooltip(tooltip, dialog, IDC_TEST_RANDOM,
               L"Starts CCRandomScreensaver full screen with the choices made in this dialog. Note: this "
               L"saves the current choices; Cancel restores the previous ones.");
    AddTooltip(tooltip, dialog, IDC_ROTATE,
               L"While the screensaver runs, switch to another randomly chosen screensaver after the "
               L"given time.");
    AddTooltip(tooltip, dialog, IDC_ROTATE_MINUTES, L"Switching interval in minutes (1 - 1440).");
    AddTooltip(tooltip, dialog, IDC_AVOID_REPEAT,
               L"Never show the same screensaver twice in a row (as long as at least two are checked). "
               L"This also applies across separate screensaver runs.");
    AddTooltip(tooltip, dialog, IDC_LIVE_PREVIEW,
               L"Checked: the small preview monitor in the Windows \"Screen Saver Settings\" dialog shows a "
               L"randomly chosen screensaver (switching every 10 seconds if switching is enabled).\n"
               L"Unchecked: it shows a static symbol. Useful if a screensaver does not handle the "
               L"preview correctly.");
    AddTooltip(tooltip, dialog, IDC_HIDE_DESKTOP,
               L"Checked: the desktop is never visible. A black background lies behind the running "
               L"screensaver and is shown briefly when switching. Screensavers that show the desktop "
               L"(e.g. Bubbles) show black instead.\n"
               L"Unchecked: such screensavers show the desktop, just as when Windows starts them. The "
               L"desktop is also visible for a moment when switching.");
}

// --- List handling ----------------------------------------------------------

void SetupListColumns(HWND list)
{
    ListView_SetExtendedListViewStyle(list, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER |
                                                LVS_EX_LABELTIP);
    RECT client;
    GetClientRect(list, &client);
    const int width = client.right - client.left - GetSystemMetrics(SM_CXVSCROLL);

    LVCOLUMNW column{};
    column.mask = LVCF_TEXT | LVCF_WIDTH;
    column.pszText = const_cast<wchar_t*>(L"Name");
    column.cx = width * 45 / 100;
    ListView_InsertColumn(list, 0, &column);
    column.pszText = const_cast<wchar_t*>(L"File");
    column.cx = width - column.cx;
    ListView_InsertColumn(list, 1, &column);
}

void FillList(HWND dialog, DialogState& state)
{
    HWND list = List(dialog);
    ListView_DeleteAllItems(list);
    for (size_t i = 0; i < state.savers.size(); ++i) {
        const ScreensaverInfo& info = state.savers[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<wchar_t*>(info.displayName.c_str());
        item.lParam = static_cast<LPARAM>(i);
        const int index = ListView_InsertItem(list, &item);
        ListView_SetItemText(list, index, 1, const_cast<wchar_t*>(info.path.c_str()));
        ListView_SetCheckState(list, index, state.original.excluded.count(info.key) ? FALSE : TRUE);
    }
    if (!state.savers.empty())
        ListView_SetItemState(list, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
}

void UpdateCount(HWND dialog, const DialogState& state)
{
    HWND list = List(dialog);
    const int total = ListView_GetItemCount(list);
    int checked = 0;
    for (int i = 0; i < total; ++i)
        checked += ListView_GetCheckState(list, i) ? 1 : 0;

    std::wstring text;
    if (state.savers.empty())
        text = L"No screensavers found - a blank screen will be shown.";
    else if (checked == 0)
        text = L"No screensaver checked - a blank screen will be shown.";
    else
        text = std::to_wstring(checked) + L" of " + std::to_wstring(total) + L" screensavers checked.";
    SetDlgItemTextW(dialog, IDC_COUNT, text.c_str());

    const bool hasItems = total > 0;
    EnableWindow(GetDlgItem(dialog, IDC_SELECT_ALL), hasItems);
    EnableWindow(GetDlgItem(dialog, IDC_SELECT_NONE), hasItems);
    EnableWindow(GetDlgItem(dialog, IDC_PREVIEW_SELECTED), hasItems);
    EnableWindow(GetDlgItem(dialog, IDC_SETTINGS_SELECTED), hasItems);
}

void CheckAll(HWND dialog, bool checked)
{
    HWND list = List(dialog);
    const int total = ListView_GetItemCount(list);
    for (int i = 0; i < total; ++i)
        ListView_SetCheckState(list, i, checked ? TRUE : FALSE);
}

// Returns the screensaver that is selected in the list, or nullptr.
const ScreensaverInfo* SelectedSaver(HWND dialog, const DialogState& state)
{
    HWND list = List(dialog);
    const int index = ListView_GetNextItem(list, -1, LVNI_SELECTED);
    if (index < 0) {
        MessageBoxW(dialog, L"Please select a screensaver in the list first.", kAppName,
                    MB_OK | MB_ICONINFORMATION);
        return nullptr;
    }
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = index;
    ListView_GetItem(list, &item);
    const size_t saverIndex = static_cast<size_t>(item.lParam);
    return saverIndex < state.savers.size() ? &state.savers[saverIndex] : nullptr;
}

// --- Options ----------------------------------------------------------------

void UpdateRotateControls(HWND dialog)
{
    const bool enabled = IsDlgButtonChecked(dialog, IDC_ROTATE) == BST_CHECKED;
    EnableWindow(GetDlgItem(dialog, IDC_ROTATE_MINUTES), enabled);
    EnableWindow(GetDlgItem(dialog, IDC_ROTATE_SPIN), enabled);
    EnableWindow(GetDlgItem(dialog, IDC_ROTATE_LABEL), enabled);
}

// Builds a Settings object from the dialog controls. Returns false (and
// explains why) if the input is invalid.
bool CollectSettings(HWND dialog, const DialogState& state, Settings& result)
{
    result = state.original;

    // Excluded entries that are currently not installed stay excluded, so
    // the choice survives an uninstall/reinstall of that screensaver.
    result.excluded.clear();
    for (const std::wstring& key : state.original.excluded) {
        bool listed = false;
        for (const ScreensaverInfo& info : state.savers)
            listed = listed || info.key == key;
        if (!listed)
            result.excluded.insert(key);
    }

    HWND list = List(dialog);
    const int total = ListView_GetItemCount(list);
    for (int i = 0; i < total; ++i) {
        if (ListView_GetCheckState(list, i))
            continue;
        LVITEMW item{};
        item.mask = LVIF_PARAM;
        item.iItem = i;
        ListView_GetItem(list, &item);
        const size_t saverIndex = static_cast<size_t>(item.lParam);
        if (saverIndex < state.savers.size())
            result.excluded.insert(state.savers[saverIndex].key);
    }

    result.rotate = IsDlgButtonChecked(dialog, IDC_ROTATE) == BST_CHECKED;
    BOOL valid = FALSE;
    const UINT minutes = GetDlgItemInt(dialog, IDC_ROTATE_MINUTES, &valid, FALSE);
    if (!valid || minutes < static_cast<UINT>(Settings::kMinRotateMinutes) ||
        minutes > static_cast<UINT>(Settings::kMaxRotateMinutes)) {
        if (result.rotate) {
            MessageBoxW(dialog, L"Please enter a switching interval between 1 and 1440 minutes.", kAppName,
                        MB_OK | MB_ICONWARNING);
            SetFocus(GetDlgItem(dialog, IDC_ROTATE_MINUTES));
            return false;
        }
        // Switching is off: keep the previous interval instead of complaining.
    } else {
        result.rotateMinutes = static_cast<int>(minutes);
    }

    result.avoidRepeat = IsDlgButtonChecked(dialog, IDC_AVOID_REPEAT) == BST_CHECKED;
    result.livePreview = IsDlgButtonChecked(dialog, IDC_LIVE_PREVIEW) == BST_CHECKED;
    result.hideDesktop = IsDlgButtonChecked(dialog, IDC_HIDE_DESKTOP) == BST_CHECKED;
    return true;
}

// --- Dialog procedure -------------------------------------------------------

void OnInitDialog(HWND dialog, DialogState& state)
{
    HINSTANCE instance = GetModuleHandleW(nullptr);
    state.iconLarge = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                                    GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), 0));
    state.iconSmall = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                                    GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    SendMessageW(dialog, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(state.iconLarge));
    SendMessageW(dialog, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(state.iconSmall));

    SetupListColumns(List(dialog));
    FillList(dialog, state);

    CheckDlgButton(dialog, IDC_ROTATE, state.original.rotate ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(dialog, IDC_ROTATE_SPIN, UDM_SETRANGE32, Settings::kMinRotateMinutes,
                        Settings::kMaxRotateMinutes);
    SendDlgItemMessageW(dialog, IDC_ROTATE_SPIN, UDM_SETPOS32, 0, state.original.rotateMinutes);
    SendDlgItemMessageW(dialog, IDC_ROTATE_MINUTES, EM_LIMITTEXT, 4, 0);
    CheckDlgButton(dialog, IDC_AVOID_REPEAT, state.original.avoidRepeat ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dialog, IDC_LIVE_PREVIEW, state.original.livePreview ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dialog, IDC_HIDE_DESKTOP, state.original.hideDesktop ? BST_CHECKED : BST_UNCHECKED);
    UpdateRotateControls(dialog);

    const std::wstring version = L"Version " CCRS_VERSION_WSTRING L"   " CCRS_COPYRIGHT_WSTRING;
    SetDlgItemTextW(dialog, IDC_VERSION, version.c_str());

    CreateTooltips(dialog);

    state.initializing = false;
    UpdateCount(dialog, state);
}

void OnCommand(HWND dialog, DialogState& state, int id)
{
    switch (id) {
    case IDC_SELECT_ALL:
        CheckAll(dialog, true);
        break;

    case IDC_SELECT_NONE:
        CheckAll(dialog, false);
        break;

    case IDC_PREVIEW_SELECTED:
        if (const ScreensaverInfo* info = SelectedSaver(dialog, state))
            LaunchDetached(info->path, L"/s");
        break;

    case IDC_SETTINGS_SELECTED:
        if (const ScreensaverInfo* info = SelectedSaver(dialog, state))
            LaunchDetached(info->path, L"/c:" + std::to_wstring(reinterpret_cast<UINT_PTR>(dialog)));
        break;

    case IDC_TEST_RANDOM: {
        // The /s process reads the registry, so the current choices must be
        // saved first. Cancel puts the original settings back.
        Settings current;
        if (!CollectSettings(dialog, state, current))
            break;
        current.Save();
        state.savedForTest = true;
        LaunchDetached(GetOwnModulePath(), L"/s");
        break;
    }

    case IDC_ROTATE:
        UpdateRotateControls(dialog);
        break;

    case IDOK: {
        Settings result;
        if (!CollectSettings(dialog, state, result))
            break;
        if (!result.Save()) {
            MessageBoxW(dialog, L"The settings could not be saved.", kAppName, MB_OK | MB_ICONERROR);
            break;
        }
        EndDialog(dialog, IDOK);
        break;
    }

    case IDCANCEL:
        if (state.savedForTest)
            state.original.Save();
        EndDialog(dialog, IDCANCEL);
        break;

    default:
        break;
    }
}

INT_PTR CALLBACK ConfigDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG: {
        auto* state = reinterpret_cast<DialogState*>(lParam);
        SetWindowLongPtrW(dialog, DWLP_USER, reinterpret_cast<LONG_PTR>(state));
        OnInitDialog(dialog, *state);
        return TRUE;
    }

    case WM_COMMAND:
        if (DialogState* state = GetState(dialog))
            OnCommand(dialog, *state, LOWORD(wParam));
        return TRUE;

    case WM_NOTIFY: {
        DialogState* state = GetState(dialog);
        const auto* header = reinterpret_cast<const NMHDR*>(lParam);
        if (!state || header->idFrom != IDC_LIST)
            break;

        if (header->code == LVN_ITEMCHANGED) {
            // A change of the state image (= check box) updates the counter.
            const auto* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if (!state->initializing && (change->uChanged & LVIF_STATE) &&
                ((change->uNewState ^ change->uOldState) & LVIS_STATEIMAGEMASK))
                UpdateCount(dialog, *state);
        } else if (header->code == NM_DBLCLK) {
            const auto* activate = reinterpret_cast<const NMITEMACTIVATE*>(lParam);
            if (activate->iItem >= 0)
                OnCommand(dialog, *state, IDC_PREVIEW_SELECTED);
        }
        break;
    }

    case WM_DESTROY:
        if (DialogState* state = GetState(dialog)) {
            if (state->iconLarge)
                DestroyIcon(state->iconLarge);
            if (state->iconSmall)
                DestroyIcon(state->iconSmall);
        }
        break;

    default:
        break;
    }
    return FALSE;
}

}  // namespace

int RunConfigDialog(HINSTANCE instance, HWND owner)
{
    INITCOMMONCONTROLSEX controls{};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_LISTVIEW_CLASSES | ICC_UPDOWN_CLASS | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&controls);

    DialogState state;
    state.original = Settings::Load();
    state.savers = FindScreensavers();

    const INT_PTR result = DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_CONFIG), owner, ConfigDialogProc,
                                           reinterpret_cast<LPARAM>(&state));
    return result == IDOK ? 0 : 1;
}

}  // namespace ccrs
