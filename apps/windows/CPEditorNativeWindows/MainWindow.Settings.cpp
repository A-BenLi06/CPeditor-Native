#include "pch.h"
#include "MainWindow.xaml.h"
#include "FilenameRule.h"
#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>
#include <algorithm>
#include <array>
#include <utility>

using namespace winrt;
using namespace Windows::Foundation;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Automation;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Media;
using cpn::windows::CheckerModel;
using cpn::windows::RunnerConfiguration;
using cpn::windows::ToolchainChoice;
using cpn::windows::ToolchainDiscovery;
using cpn::windows::UiStrings;

namespace winrt::CPEditorNativeWindows::implementation {
namespace {
void set_checked(CheckBox const& box, bool value) {
    box.IsChecked(box_value(value).as<IReference<bool>>());
}
std::uint64_t read_positive_timeout(NumberBox const& box) {
    double const val = box.Value();
    if (std::isnan(val) || !std::isfinite(val) || val < 1.0 || val > 600000.0) {
        throw std::invalid_argument("Invalid positive timeout.");
    }
    return static_cast<std::uint64_t>(std::llround(val));
}
Style settings_style(wchar_t const* key) {
    return Application::Current().Resources().Lookup(box_value(key)).as<Style>();
}
TextBlock settings_text(hstring const& text, wchar_t const* style) {
    TextBlock label;
    label.Style(settings_style(style));
    label.TextWrapping(TextWrapping::Wrap);
    label.Text(text);
    return label;
}
Border make_settings_card(UIElement const& child) {
    Border card;
    card.Style(settings_style(L"SettingsCardStyle"));
    card.Child(child);
    return card;
}
ColumnDefinition settings_column(GridUnitType type) {
    ColumnDefinition column;
    column.Width(GridLength{1, type});
    return column;
}
Grid settings_row_content(hstring const& title, hstring const& description, wchar_t const* glyph,
                          FrameworkElement const& action = nullptr) {
    Grid row;
    row.MinHeight(40);
    row.ColumnSpacing(16);
    row.ColumnDefinitions().Append(settings_column(GridUnitType::Auto));
    row.ColumnDefinitions().Append(settings_column(GridUnitType::Star));
    row.ColumnDefinitions().Append(settings_column(GridUnitType::Auto));
    FontIcon icon;
    icon.Glyph(glyph);
    icon.FontSize(18);
    icon.Width(22);
    row.Children().Append(icon);

    StackPanel label;
    label.Spacing(3);
    label.VerticalAlignment(VerticalAlignment::Center);
    label.Children().Append(settings_text(title, L"BodyStrongTextBlockStyle"));
    if (!description.empty()) label.Children().Append(settings_text(description, L"SettingsDescriptionStyle"));
    Grid::SetColumn(label, 1);
    row.Children().Append(label);

    if (action) {
        AutomationProperties::SetName(action, title);
        action.VerticalAlignment(VerticalAlignment::Center);
        Grid::SetColumn(action, 2);
        row.Children().Append(action);
    }
    return row;
}
Border settings_row(hstring const& title, hstring const& description, wchar_t const* glyph, Control const& action) {
    return make_settings_card(settings_row_content(title, description, glyph, action));
}
StackPanel settings_section(hstring const& title, UIElement const& body) {
    StackPanel section;
    section.Spacing(7);
    auto const heading = settings_text(title, L"BodyStrongTextBlockStyle");
    AutomationProperties::SetHeadingLevel(heading, Peers::AutomationHeadingLevel::Level2);
    section.Children().Append(heading);
    section.Children().Append(body);
    return section;
}
Expander settings_expander(hstring const& title, hstring const& description, wchar_t const* glyph, UIElement const& body) {
    Expander expander;
    expander.HorizontalAlignment(HorizontalAlignment::Stretch);
    expander.HorizontalContentAlignment(HorizontalAlignment::Stretch);
    expander.MinHeight(66);
    expander.CornerRadius(CornerRadius{6, 6, 6, 6});
    expander.Header(settings_row_content(title, description, glyph));
    expander.Content(body);
    return expander;
}
void append_settings_action(StackPanel const& panel, InfoBar const& feedback, Button const& apply) {
    panel.Children().Append(feedback);
    apply.HorizontalAlignment(HorizontalAlignment::Right);
    panel.Children().Append(apply);
}

}

void MainWindow::ApplyWorkspaceUiPreferences() {
    ElementTheme requested = ElementTheme::Default;
    if (ui_preferences_.theme == "light") requested = ElementTheme::Light;
    else if (ui_preferences_.theme == "dark") requested = ElementTheme::Dark;
    if (Root().RequestedTheme() != requested) Root().RequestedTheme(requested);
    UpdateTitleBarTheme();
    if (refresh_settings_) refresh_settings_();

    for (auto const& doc : documents_) {
        if (doc->adapter) {
            doc->adapter->set_word_wrap(ui_preferences_.word_wrap);
            doc->adapter->set_assist_enabled(ui_preferences_.auto_pair);
            doc->adapter->set_tab_width(ui_preferences_.tab_width);
            doc->adapter->set_assist_config(assist_config_);
        }
    }
    updating_ui_ = true;
    MenuWordWrapItem().IsChecked(ui_preferences_.word_wrap);
    MenuAutoPairItem().IsChecked(ui_preferences_.auto_pair);
    updating_ui_ = false;
    StatusWrapButton().Content(box_value(strings_.get(ui_preferences_.word_wrap ? L"StatusBarWrapOn" : L"StatusBarWrapOff")));
    StatusAutoPairButton().Content(box_value(strings_.get(ui_preferences_.auto_pair ? L"StatusBarAutoPairOn" : L"StatusBarAutoPairOff")));
    if (auto doc = CurrentDocument()) {
        UpdateDocument(doc);
        UpdateCheckerMenuState(doc);
    } else {
        UpdateCheckerMenuState({});
    }
    RefreshThemeSensitiveBadges();
}

void MainWindow::RescanToolchains() {
    toolchain_probes_ = ToolchainDiscovery::probe_all(runner_configuration_.toolchains, discovery_configuration_);
    if (ToolchainDiscovery::apply_discovered_defaults(runner_configuration_.toolchains, toolchain_probes_)) {
        toolchain_probes_ = ToolchainDiscovery::probe_all(runner_configuration_.toolchains, discovery_configuration_);
    }
    UpdateControls();
}

ToolchainChoice const* MainWindow::FindToolchain(std::string const& id) const {
    for (auto const& tc : runner_configuration_.toolchains) {
        if (tc.id == id) return &tc;
    }
    return nullptr;
}

std::string MainWindow::DefaultToolchainForLanguage(std::string const& language) const {
    if (auto const it = ui_preferences_.default_toolchains.find(language); it != ui_preferences_.default_toolchains.end()) {
        if (FindToolchain(it->second) != nullptr) return it->second;
    }
    return runner_configuration_.default_toolchain(language);
}

cpn::windows::ToolchainProbeResult const* MainWindow::FindProbe(std::string const& id) const {
    for (auto const& p : toolchain_probes_) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

void MainWindow::RebuildToolchainComboBox() {
    auto doc = CurrentDocument();
    selecting_document_ = true;
    try {
        Toolchains().Items().Clear();
        std::int32_t selected_index = -1;
        for (std::size_t i = 0; i < runner_configuration_.toolchains.size(); ++i) {
            auto const& choice = runner_configuration_.toolchains[i];
            ComboBoxItem item;
            item.Content(box_value(strings_.get(to_hstring(choice.label_resource))));
            Toolchains().Items().Append(item);
            if (doc && doc->toolchain == choice.id) selected_index = static_cast<std::int32_t>(i);
        }
        if (selected_index >= 0) Toolchains().SelectedIndex(selected_index);
    } catch (...) {
        selecting_document_ = false;
        throw;
    }
    selecting_document_ = false;
}

bool MainWindow::SettingsEditable() const noexcept {
    return initialized_ && !shutting_down_ && !busy_ && WorkspaceMutable();
}

void MainWindow::ShowWorkspace() {
    if (SettingsPageHost().Visibility() != Visibility::Visible) return;
    SettingsPageHost().Visibility(Visibility::Collapsed);
    navigate_settings_ = {};
    refresh_settings_ = {};
    SettingsPageHost().Children().Clear();
    WorkspaceSplit().Visibility(Visibility::Visible);
    WorkspaceStatusBar().Visibility(Visibility::Visible);
    UpdateControls();
}

void MainWindow::ShowSettingsPage(SettingsPage page) {
    if (!initialized_ || shutting_down_ || !dialogs_.empty()) return;
    if (navigate_settings_) {
        navigate_settings_(page);
        return;
    }

    auto const mono = FontFamily{L"Cascadia Mono, Consolas, Courier New"};
    auto const weak = get_weak();
    auto const label = [this](wchar_t const* key) { return strings_.get(key); };

    InfoBar read_only;
    read_only.IsClosable(false);
    read_only.Severity(InfoBarSeverity::Informational);

    ComboBox theme_picker;
    for (auto const* key : {L"SettingsThemeSystem", L"SettingsThemeLight", L"SettingsThemeDark"}) {
        theme_picker.Items().Append(box_value(label(key)));
    }
    theme_picker.SelectionChanged([weak](IInspectable const& sender, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) {
            auto const idx = sender.as<ComboBox>().SelectedIndex();
            if (idx < 0) return;
            auto const* next = idx == 1 ? "light" : (idx == 2 ? "dark" : "system");
            if (self->ui_preferences_.theme != next) {
                self->ui_preferences_.theme = next;
                self->ApplyWorkspaceUiPreferences();
                self->ScheduleRecoverySave();
            }
        }
    });
    auto const appearance = settings_section(label(L"SettingsAppearanceSection"),
        settings_row(label(L"SettingsThemeLabel"), label(L"SettingsAppearanceDescription"), L"\xE771", theme_picker));

    StackPanel recovery;
    recovery.Spacing(8);
    recovery.Children().Append(settings_text(label(L"SettingsRecoveryLocation"), L"BodyStrongTextBlockStyle"));
    recovery.Children().Append(settings_text(label(L"SettingsRecoveryDescription"), L"SettingsDescriptionStyle"));
    Grid recovery_row;
    recovery_row.ColumnSpacing(8);
    recovery_row.ColumnDefinitions().Append(settings_column(GridUnitType::Star));
    recovery_row.ColumnDefinitions().Append(settings_column(GridUnitType::Auto));
    TextBox recovery_path_box;
    AutomationProperties::SetName(recovery_path_box, label(L"SettingsRecoveryLocation"));
    recovery_path_box.IsReadOnly(true);
    recovery_row.Children().Append(recovery_path_box);

    Button copy_path_btn;
    FontIcon copy_path_icon;
    copy_path_icon.Glyph(L"\xE8C8");
    copy_path_icon.FontSize(16);
    copy_path_btn.Content(copy_path_icon);
    copy_path_btn.VerticalAlignment(VerticalAlignment::Center);
    AutomationProperties::SetName(copy_path_btn, label(L"SettingsCopyPathTip"));
    ToolTipService::SetToolTip(copy_path_btn, box_value(label(L"SettingsCopyPathTip")));
    copy_path_btn.Click([weak, recovery_path_box](IInspectable const& sender, auto const&) {
        if (auto self = weak.get()) {
            self->CopyTextToClipboard(recovery_path_box.Text());
            self->AnimateCopyButtonSuccess(sender.as<Button>());
        }
    });
    Grid::SetColumn(copy_path_btn, 1);
    recovery_row.Children().Append(copy_path_btn);
    recovery.Children().Append(recovery_row);

    auto const recovery_section = settings_section(label(L"SettingsRecoverySection"), make_settings_card(recovery));

    StackPanel editor_panel;
    editor_panel.Spacing(4);

    ToggleSwitch wrap_switch;
    wrap_switch.Toggled([weak](IInspectable const& sender, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) {
            auto const next = sender.as<ToggleSwitch>().IsOn();
            if (self->ui_preferences_.word_wrap == next) return;
            self->ui_preferences_.word_wrap = next;
            self->ApplyWorkspaceUiPreferences();
            self->ScheduleRecoverySave();
        }
    });
    editor_panel.Children().Append(settings_row(label(L"SettingsWordWrap"),
        label(L"SettingsWrapDescription"), L"\xE9D1", wrap_switch));

    ToggleSwitch assist_switch;
    assist_switch.Toggled([weak](IInspectable const& sender, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) {
            auto const next = sender.as<ToggleSwitch>().IsOn();
            if (self->ui_preferences_.auto_pair == next) return;
            self->ui_preferences_.auto_pair = next;
            self->ApplyWorkspaceUiPreferences();
            self->ScheduleRecoverySave();
        }
    });
    editor_panel.Children().Append(settings_row(label(L"SettingsAutoPair"),
        label(L"SettingsAutoPairDescription"), L"\xE943", assist_switch));

    ComboBox tab_width_picker;
    std::vector<std::uint32_t> tab_widths{2, 4, 8, ui_preferences_.tab_width};
    std::sort(tab_widths.begin(), tab_widths.end());
    tab_widths.erase(std::unique(tab_widths.begin(), tab_widths.end()), tab_widths.end());
    for (auto const width : tab_widths) tab_width_picker.Items().Append(box_value(to_hstring(width)));
    tab_width_picker.SelectionChanged([weak, tab_widths](IInspectable const& sender, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) {
            auto const idx = static_cast<std::size_t>(sender.as<ComboBox>().SelectedIndex());
            if (idx >= tab_widths.size() || self->ui_preferences_.tab_width == tab_widths[idx]) return;
            self->ui_preferences_.tab_width = tab_widths[idx];
            self->ApplyWorkspaceUiPreferences();
            self->ScheduleRecoverySave();
        }
    });
    editor_panel.Children().Append(settings_row(label(L"SettingsTabWidth"), {}, L"\xE8FD", tab_width_picker));

    StackPanel naming;
    naming.Spacing(8);
    naming.Children().Append(settings_text(label(L"FilenameRuleTitle"), L"BodyStrongTextBlockStyle"));
    naming.Children().Append(settings_text(label(L"FilenameRuleHelp"), L"SettingsDescriptionStyle"));
    TextBox pattern, format;
    pattern.Header(box_value(label(L"FilenamePattern")));
    pattern.Text(to_hstring(ui_preferences_.filename_pattern));
    format.Header(box_value(label(L"FilenameFormat")));
    format.Text(to_hstring(ui_preferences_.filename_format));
    naming.Children().Append(pattern);
    naming.Children().Append(format);
    Button apply_rule;
    apply_rule.Content(box_value(label(L"FilenameApply")));
    auto const feedback = settings_text({}, L"SettingsDescriptionStyle");
    auto const clear_feedback = [feedback](auto const&, auto const&) { feedback.Text(L""); };
    pattern.TextChanged(clear_feedback);
    format.TextChanged(clear_feedback);
    apply_rule.Click([weak, pattern, format, feedback](auto const&, auto const&) {
        auto self = weak.get();
        if (!self || !self->SettingsEditable()) return;
        auto next = self->ui_preferences_;
        next.filename_pattern = to_string(pattern.Text());
        if (next.filename_pattern.empty()) {
            next.filename_format = cpn::windows::WorkspaceUiPreferences{}.filename_format;
            format.Text(to_hstring(next.filename_format));
        } else {
            if (!cpn::windows::FilenameRule{pattern.Text(), format.Text()}.valid()) {
                feedback.Text(self->strings_.get(L"FilenameInvalid"));
                return;
            }
            next.filename_format = to_string(format.Text());
        }
        auto const prefs = cpn::windows::RecoveryModel::workspace_preferences(self->runner_configuration_.toolchains,
            next, self->recovery_configuration_.workspace_namespace);
        if (prefs.object_json.size() > cpn::SessionBounds{}.max_preferences_bytes) {
            feedback.Text(self->strings_.get(L"FilenameTooLong"));
            return;
        }
        self->ui_preferences_ = std::move(next);
        self->ScheduleRecoverySave();
        feedback.Text(self->strings_.get(L"FilenameApplied"));
    });
    naming.Children().Append(apply_rule);
    naming.Children().Append(feedback);
    editor_panel.Children().Append(make_settings_card(naming));

    StackPanel tc_panel;
    tc_panel.Spacing(8);
    StackPanel tc_summary;
    tc_summary.Spacing(8);
    tc_summary.Children().Append(settings_text(label(L"SettingsToolchainSection"), L"BodyStrongTextBlockStyle"));

    Grid tc_top;
    tc_top.ColumnSpacing(8);
    tc_top.ColumnDefinitions().Append(settings_column(GridUnitType::Star));
    tc_top.ColumnDefinitions().Append(settings_column(GridUnitType::Auto));

    ComboBox tc_picker;
    tc_picker.HorizontalAlignment(HorizontalAlignment::Stretch);
    AutomationProperties::SetName(tc_picker, label(L"SettingsToolchainSection"));
    for (auto const& c : runner_configuration_.toolchains) {
        ComboBoxItem item;
        item.Content(box_value(strings_.get(to_hstring(c.label_resource))));
        tc_picker.Items().Append(item);
    }
    auto const& choices = runner_configuration_.toolchains;
    auto const document = CurrentDocument();
    auto const selected = std::find_if(choices.begin(), choices.end(),
        [&](auto const& choice) { return document && choice.id == document->toolchain; });
    tc_picker.SelectedIndex(choices.empty() ? -1 :
        (selected == choices.end() ? 0 : static_cast<std::int32_t>(selected - choices.begin())));
    tc_top.Children().Append(tc_picker);
    Button rescan_btn;
    rescan_btn.Content(box_value(label(L"SettingsRescanBtn")));
    Grid::SetColumn(rescan_btn, 1);
    tc_top.Children().Append(rescan_btn);
    tc_summary.Children().Append(tc_top);
    auto const tc_probe_status = settings_text({}, L"SettingsDescriptionStyle");
    tc_summary.Children().Append(tc_probe_status);
    tc_panel.Children().Append(make_settings_card(tc_summary));

    SelectorBar tc_mode_bar;
    SelectorBarItem tc_visual_item, tc_json_item;
    tc_visual_item.Text(strings_.get(L"SettingsModeVisual"));
    tc_json_item.Text(strings_.get(L"SettingsModeJson"));
    ToolTipService::SetToolTip(tc_visual_item, box_value(strings_.get(L"SettingsVisualTip")));
    ToolTipService::SetToolTip(tc_json_item, box_value(strings_.get(L"SettingsJsonTip")));
    tc_mode_bar.Items().Append(tc_visual_item);
    tc_mode_bar.Items().Append(tc_json_item);
    tc_mode_bar.SelectedItem(tc_visual_item);
    tc_panel.Children().Append(tc_mode_bar);

    auto make_timeout_box = [&](hstring const& header) {
        NumberBox nb;
        nb.Header(box_value(header));
        nb.SpinButtonPlacementMode(NumberBoxSpinButtonPlacementMode::Compact);
        nb.Minimum(1);
        nb.Maximum(600000);
        nb.SmallChange(500);
        nb.LargeChange(1000);
        return nb;
    };

    StackPanel tc_visual_panel, tc_build_fields, tc_run_fields;
    tc_visual_panel.Spacing(8);
    tc_build_fields.Spacing(10);
    tc_run_fields.Spacing(10);
    tc_build_fields.Children().Append(settings_text(label(L"SettingsToolchainBuildSection"), L"BodyStrongTextBlockStyle"));
    tc_run_fields.Children().Append(settings_text(label(L"SettingsToolchainRunSection"), L"BodyStrongTextBlockStyle"));
    TextBox tc_build_exe; tc_build_exe.Header(box_value(strings_.get(L"SettingsBuildExecutable")));
    TextBox tc_build_args; tc_build_args.Header(box_value(strings_.get(L"SettingsBuildArgs")));
    tc_build_args.AcceptsReturn(true); tc_build_args.FontFamily(mono); tc_build_args.MaxHeight(96);
    auto tc_build_timeout = make_timeout_box(strings_.get(L"SettingsBuildTimeout"));
    TextBox tc_run_exe; tc_run_exe.Header(box_value(strings_.get(L"SettingsRunExecutable")));
    TextBox tc_run_args; tc_run_args.Header(box_value(strings_.get(L"SettingsRunArgs")));
    tc_run_args.AcceptsReturn(true); tc_run_args.FontFamily(mono); tc_run_args.MaxHeight(72);
    auto tc_run_timeout = make_timeout_box(strings_.get(L"SettingsRunTimeout"));
    CheckBox tc_inherit_env; tc_inherit_env.Content(box_value(strings_.get(L"SettingsInheritEnv")));
    tc_build_fields.Children().Append(tc_build_exe);
    tc_build_fields.Children().Append(tc_build_args);
    tc_build_fields.Children().Append(tc_build_timeout);
    tc_run_fields.Children().Append(tc_run_exe);
    tc_run_fields.Children().Append(tc_run_args);
    tc_run_fields.Children().Append(tc_run_timeout);
    tc_run_fields.Children().Append(tc_inherit_env);
    auto const tc_build_card = make_settings_card(tc_build_fields);
    tc_visual_panel.Children().Append(tc_build_card);
    tc_visual_panel.Children().Append(make_settings_card(tc_run_fields));
    tc_panel.Children().Append(tc_visual_panel);

    TextBox tc_json_box;
    tc_json_box.AcceptsReturn(true);
    tc_json_box.FontFamily(mono);
    tc_json_box.FontSize(12);
    tc_json_box.Header(box_value(label(L"SettingsJsonLabel")));
    tc_json_box.MinHeight(280);
    tc_json_box.MaxHeight(380);
    tc_json_box.Visibility(Visibility::Collapsed);
    tc_panel.Children().Append(tc_json_box);

    InfoBar tc_feedback;
    tc_feedback.IsOpen(false);
    tc_feedback.IsClosable(true);

    Button tc_apply_btn;
    tc_apply_btn.Style(Application::Current().Resources().Lookup(box_value(L"AccentButtonStyle")).as<Style>());
    tc_apply_btn.Content(box_value(strings_.get(L"SettingsApplyToolchain")));

    auto refresh_probe = [weak, tc_probe_status](ComboBox const& picker) {
        auto self = weak.get();
        if (!self) return;
        auto const idx = static_cast<std::size_t>(picker.SelectedIndex());
        hstring status;
        if (idx < self->runner_configuration_.toolchains.size()) {
            auto const& choice = self->runner_configuration_.toolchains[idx];
            if (auto const* probe = self->FindProbe(choice.id)) {
                status = hstring{UiStrings::format(
                    self->strings_.get(probe->available ? L"ToolchainAvailableFormat" : L"ToolchainUnavailableFormat"),
                    {std::wstring{to_hstring(probe->detail)}})};
            }
        }
        if (tc_probe_status.Text() != status) tc_probe_status.Text(status);
    };
    auto load_tc_fields = [weak, refresh_probe, tc_build_card, tc_build_exe, tc_build_args, tc_build_timeout,
                           tc_run_exe, tc_run_args, tc_run_timeout, tc_inherit_env, tc_json_box, tc_feedback](ComboBox const& picker) {
        auto self = weak.get();
        if (!self) return;
        auto const idx = static_cast<std::size_t>(picker.SelectedIndex());
        if (idx >= self->runner_configuration_.toolchains.size()) return;
        auto const& tc = self->runner_configuration_.toolchains[idx];
        tc_feedback.IsOpen(false);
        refresh_probe(picker);
        tc_json_box.Text(to_hstring(tc.profile.dump(2)));
        auto const draft = RunnerConfiguration::visual_from_json(tc.profile);
        tc_build_card.Visibility(draft.has_build ? Visibility::Visible : Visibility::Collapsed);
        tc_build_exe.Text(to_hstring(draft.build_executable));
        tc_build_args.Text(to_hstring(CheckerModel::format_arguments_lines(draft.build_arguments)));
        tc_build_timeout.Value(static_cast<double>(draft.build_wall_timeout_ms));
        tc_run_exe.Text(to_hstring(draft.run_executable));
        tc_run_args.Text(to_hstring(CheckerModel::format_arguments_lines(draft.run_arguments)));
        tc_run_timeout.Value(static_cast<double>(draft.run_wall_timeout_ms));
        set_checked(tc_inherit_env, draft.inherit_environment);
    };
    load_tc_fields(tc_picker);
    tc_picker.SelectionChanged([load_tc_fields](IInspectable const& sender, auto const&) {
        load_tc_fields(sender.as<ComboBox>());
    });
    rescan_btn.Click([weak](auto const&, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) self->RescanToolchains();
    });
    tc_mode_bar.SelectionChanged([weak, tc_visual_item, tc_visual_panel, tc_json_box](SelectorBar const& bar, auto const&) {
        bool const visual = bar.SelectedItem() == tc_visual_item;
        tc_visual_panel.Visibility(visual ? Visibility::Visible : Visibility::Collapsed);
        tc_json_box.Visibility(visual ? Visibility::Collapsed : Visibility::Visible);
        if (auto self = weak.get()) {
            self->AnimateSlideFadeIn(visual ? UIElement{tc_visual_panel} : UIElement{tc_json_box}, visual ? -18.0f : 18.0f, 0.0f, 180);
        }
    });
    tc_apply_btn.Click([weak, tc_picker, tc_mode_bar, tc_visual_item, tc_build_exe, tc_build_args, tc_build_timeout,
                        tc_run_exe, tc_run_args, tc_run_timeout, tc_inherit_env, tc_json_box, tc_feedback, load_tc_fields](auto const&, auto const&) {
        auto self = weak.get();
        if (!self || !self->SettingsEditable()) return;
        auto idx = tc_picker.SelectedIndex();
        if (idx < 0 || static_cast<std::size_t>(idx) >= self->runner_configuration_.toolchains.size()) return;
        auto& tc = self->runner_configuration_.toolchains[static_cast<std::size_t>(idx)];
        try {
            nlohmann::json validated;
            if (tc_mode_bar.SelectedItem() == tc_visual_item) {
                auto draft = RunnerConfiguration::visual_from_json(tc.profile);
                if (draft.has_build) {
                    draft.build_executable = to_string(tc_build_exe.Text());
                    draft.build_arguments = CheckerModel::parse_arguments_lines(to_string(tc_build_args.Text()));
                    draft.build_wall_timeout_ms = read_positive_timeout(tc_build_timeout);
                }
                draft.run_executable = to_string(tc_run_exe.Text());
                draft.run_arguments = CheckerModel::parse_arguments_lines(to_string(tc_run_args.Text()));
                draft.run_wall_timeout_ms = read_positive_timeout(tc_run_timeout);
                auto const inh = tc_inherit_env.IsChecked();
                draft.inherit_environment = inh && inh.Value();
                validated = RunnerConfiguration::apply_visual_to_json(tc.profile, draft);
            } else {
                validated = RunnerConfiguration::validate_toolchain_json(to_string(tc_json_box.Text()));
                if (validated.at("id").get<std::string>() != tc.id)
                    throw hresult_error{E_INVALIDARG, self->strings_.get(L"SettingsToolchainIdMismatch")};
            }
            tc.profile = std::move(validated);
            for (auto const& doc : self->documents_) {
                if (doc->compiled_artifact && doc->compiled_artifact->toolchain_id == tc.id)
                    doc->compiled_artifact.reset();
            }
            self->toolchain_probes_ = ToolchainDiscovery::probe_all(self->runner_configuration_.toolchains, self->discovery_configuration_);
            load_tc_fields(tc_picker);
            self->RebuildToolchainComboBox();
            self->UpdateControls();
            self->ScheduleRecoverySave();
            tc_feedback.Severity(InfoBarSeverity::Success);
            tc_feedback.Message(self->strings_.get(L"SettingsToolchainApplied"));
            tc_feedback.IsOpen(true);
        } catch (...) {
            tc_feedback.Severity(InfoBarSeverity::Error);
            tc_feedback.Message(CurrentError());
            tc_feedback.IsOpen(true);
        }
    });

    StackPanel chk_panel;
    chk_panel.Spacing(8);
    ToggleSwitch chk_enable_switch;
    auto const checker_enabled = settings_row(label(L"SettingsCheckerSection"),
        label(L"SettingsCheckerEnabled"), L"\xE9D9", chk_enable_switch);

    SelectorBar chk_mode_bar;
    SelectorBarItem chk_visual_item, chk_json_item;
    chk_visual_item.Text(strings_.get(L"SettingsModeVisual"));
    chk_json_item.Text(strings_.get(L"SettingsModeJson"));
    ToolTipService::SetToolTip(chk_visual_item, box_value(strings_.get(L"SettingsVisualTip")));
    ToolTipService::SetToolTip(chk_json_item, box_value(strings_.get(L"SettingsJsonTip")));
    chk_mode_bar.Items().Append(chk_visual_item);
    chk_mode_bar.Items().Append(chk_json_item);
    chk_mode_bar.SelectedItem(chk_visual_item);
    chk_panel.Children().Append(chk_mode_bar);

    StackPanel chk_visual_panel;
    chk_visual_panel.Spacing(10);
    TextBox chk_exe; chk_exe.Header(box_value(strings_.get(L"SettingsCheckerExecutable")));
    TextBox chk_args; chk_args.Header(box_value(strings_.get(L"SettingsCheckerArgs")));
    chk_args.AcceptsReturn(true); chk_args.FontFamily(mono); chk_args.MaxHeight(96);
    auto chk_timeout = make_timeout_box(strings_.get(L"SettingsCheckerTimeout"));
    TextBox chk_accept; chk_accept.Header(box_value(strings_.get(L"SettingsCheckerAcceptCodes")));
    TextBox chk_wa; chk_wa.Header(box_value(strings_.get(L"SettingsCheckerWaCodes")));
    CheckBox chk_inherit; chk_inherit.Content(box_value(strings_.get(L"SettingsInheritEnv")));
    chk_visual_panel.Children().Append(chk_exe);
    chk_visual_panel.Children().Append(chk_args);
    chk_visual_panel.Children().Append(chk_timeout);
    chk_visual_panel.Children().Append(chk_accept);
    chk_visual_panel.Children().Append(chk_wa);
    chk_visual_panel.Children().Append(chk_inherit);
    auto const chk_visual_card = make_settings_card(chk_visual_panel);
    chk_panel.Children().Append(chk_visual_card);

    TextBox chk_json_box;
    chk_json_box.AcceptsReturn(true);
    chk_json_box.FontFamily(mono);
    chk_json_box.FontSize(12);
    chk_json_box.Header(box_value(label(L"SettingsJsonLabel")));
    chk_json_box.MinHeight(280);
    chk_json_box.MaxHeight(380);
    chk_json_box.Visibility(Visibility::Collapsed);
    chk_panel.Children().Append(chk_json_box);

    InfoBar chk_feedback;
    chk_feedback.IsOpen(false);
    chk_feedback.IsClosable(true);

    Button chk_apply_btn;
    chk_apply_btn.Style(Application::Current().Resources().Lookup(box_value(L"AccentButtonStyle")).as<Style>());
    chk_apply_btn.Content(box_value(strings_.get(L"SettingsApplyChecker")));

    auto load_chk_fields = [weak, chk_exe, chk_args, chk_timeout, chk_accept, chk_wa, chk_inherit, chk_json_box]() {
        auto self = weak.get();
        if (!self) return;
        auto const json_str = self->checker_settings_.json_text.empty()
            ? self->checker_configuration_.default_checker.dump(2)
            : self->checker_settings_.json_text;
        chk_json_box.Text(to_hstring(json_str));
        auto const draft = CheckerModel::visual_from_json(json_str, self->checker_configuration_.max_checker_json_bytes);
        chk_exe.Text(to_hstring(draft.executable));
        chk_args.Text(to_hstring(CheckerModel::format_arguments_lines(draft.arguments)));
        chk_timeout.Value(static_cast<double>(draft.wall_timeout_ms));
        chk_accept.Text(to_hstring(CheckerModel::format_exit_codes(draft.accepted_exit_codes)));
        chk_wa.Text(to_hstring(CheckerModel::format_exit_codes(draft.wrong_answer_exit_codes)));
        set_checked(chk_inherit, draft.inherit_environment);
    };
    load_chk_fields();

    chk_enable_switch.Toggled([weak](IInspectable const& sender, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) {
            auto const enabled = sender.as<ToggleSwitch>().IsOn();
            if (enabled == self->checker_settings_.enabled) return;
            self->checker_settings_.enabled = enabled;
            self->ui_preferences_.checker = self->checker_settings_;
            self->ApplyWorkspaceUiPreferences();
            self->ScheduleRecoverySave();
        }
    });
    chk_mode_bar.SelectionChanged([weak, chk_visual_item, chk_visual_card, chk_json_box](SelectorBar const& bar, auto const&) {
        bool const visual = bar.SelectedItem() == chk_visual_item;
        chk_visual_card.Visibility(visual ? Visibility::Visible : Visibility::Collapsed);
        chk_json_box.Visibility(visual ? Visibility::Collapsed : Visibility::Visible);
        if (auto self = weak.get()) {
            self->AnimateSlideFadeIn(visual ? UIElement{chk_visual_card} : UIElement{chk_json_box}, visual ? -18.0f : 18.0f, 0.0f, 180);
        }
    });
    chk_apply_btn.Click([weak, chk_enable_switch, chk_mode_bar, chk_visual_item, chk_exe, chk_args, chk_timeout,
                         chk_accept, chk_wa, chk_inherit, chk_json_box, chk_feedback, load_chk_fields](auto const&, auto const&) {
        auto self = weak.get();
        if (!self || !self->SettingsEditable()) return;
        try {
            std::string next_json;
            if (chk_mode_bar.SelectedItem() == chk_visual_item) {
                auto const base = self->checker_settings_.json_text.empty()
                    ? self->checker_configuration_.default_checker.dump(2)
                    : self->checker_settings_.json_text;
                auto draft = CheckerModel::visual_from_json(base, self->checker_configuration_.max_checker_json_bytes);
                draft.executable = to_string(chk_exe.Text());
                draft.arguments = CheckerModel::parse_arguments_lines(to_string(chk_args.Text()));
                draft.wall_timeout_ms = read_positive_timeout(chk_timeout);
                draft.accepted_exit_codes = CheckerModel::parse_exit_codes(to_string(chk_accept.Text()));
                draft.wrong_answer_exit_codes = CheckerModel::parse_exit_codes(to_string(chk_wa.Text()));
                auto const inh = chk_inherit.IsChecked();
                draft.inherit_environment = inh && inh.Value();
                next_json = CheckerModel::apply_visual_to_json(base, draft, self->checker_configuration_.max_checker_json_bytes);
            } else {
                auto parsed = CheckerModel::validate_json(to_string(chk_json_box.Text()), self->checker_configuration_.max_checker_json_bytes);
                next_json = parsed.dump(2);
            }
            self->checker_settings_.enabled = chk_enable_switch.IsOn();
            self->checker_settings_.json_text = std::move(next_json);
            self->ui_preferences_.checker = self->checker_settings_;
            load_chk_fields();
            self->ApplyWorkspaceUiPreferences();
            self->ScheduleRecoverySave();
            chk_feedback.Severity(InfoBarSeverity::Success);
            chk_feedback.Message(self->strings_.get(L"SettingsCheckerApplied"));
            chk_feedback.IsOpen(true);
        } catch (...) {
            chk_feedback.Severity(InfoBarSeverity::Error);
            chk_feedback.Message(CurrentError());
            chk_feedback.IsOpen(true);
        }
    });

    append_settings_action(tc_panel, tc_feedback, tc_apply_btn);
    auto const toolchain_options = settings_expander(label(L"SettingsToolchainConfiguration"),
        label(L"SettingsToolchainConfigurationDescription"), L"\xE90F", tc_panel);

    auto const default_lang = to_string(hstring{configuration_.default_profile});
    std::vector<std::string> default_tc_ids;
    ComboBox default_tc_picker;
    AutomationProperties::SetName(default_tc_picker, label(L"SettingsDefaultToolchainLabel"));
    for (auto const& c : runner_configuration_.toolchains) {
        if (c.profile.is_object() && c.profile.value("language_id", std::string{}) == default_lang) {
            ComboBoxItem item;
            item.Content(box_value(strings_.get(to_hstring(c.label_resource))));
            default_tc_picker.Items().Append(item);
            default_tc_ids.push_back(c.id);
        }
    }
    default_tc_picker.SelectionChanged([weak, default_lang, default_tc_ids](IInspectable const& sender, auto const&) {
        if (auto self = weak.get(); self && self->SettingsEditable()) {
            auto const idx = static_cast<std::size_t>(sender.as<ComboBox>().SelectedIndex());
            if (idx >= default_tc_ids.size()) return;
            auto const& next = default_tc_ids[idx];
            if (self->DefaultToolchainForLanguage(default_lang) != next) {
                self->ui_preferences_.default_toolchains[default_lang] = next;
                auto const fallback = to_string(hstring{self->configuration_.fallback_profile});
                if (!fallback.empty() && fallback != default_lang) {
                    self->ui_preferences_.default_toolchains[fallback] = next;
                }
                self->ScheduleRecoverySave();
            }
        }
    });
    auto const default_toolchain_row = settings_row(label(L"SettingsDefaultToolchainLabel"),
        label(L"SettingsDefaultToolchainDescription"), L"\xE756", default_tc_picker);

    StackPanel toolchain_rows;
    toolchain_rows.Spacing(4);
    toolchain_rows.Children().Append(default_toolchain_row);
    toolchain_rows.Children().Append(toolchain_options);
    auto const toolchains = settings_section(label(L"SettingsTabToolchains"), toolchain_rows);

    append_settings_action(chk_panel, chk_feedback, chk_apply_btn);
    auto const checker_options = settings_expander(label(L"SettingsCheckerConfiguration"),
        label(L"SettingsCheckerConfigurationDescription"), L"\xE943", chk_panel);
    StackPanel checker_rows;
    checker_rows.Spacing(4);
    checker_rows.Children().Append(checker_enabled);
    checker_rows.Children().Append(checker_options);
    auto const checker = settings_section(label(L"SettingsTabChecker"), checker_rows);
    auto const editor = settings_section(label(L"SettingsTabEditor"), editor_panel);

    constexpr double settings_max_width = 920;
    StackPanel sections;
    sections.Padding(Thickness{28, 12, 28, 24});
    sections.Spacing(20);
    sections.MaxWidth(settings_max_width);
    sections.Children().Append(read_only);
    sections.Children().Append(appearance);
    sections.Children().Append(editor);
    sections.Children().Append(toolchains);
    sections.Children().Append(checker);
    sections.Children().Append(recovery_section);

    ScrollViewer scroll;
    scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
    scroll.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
    scroll.HorizontalContentAlignment(HorizontalAlignment::Stretch);
    scroll.Content(sections);

    Grid title_row;
    title_row.ColumnSpacing(10);
    title_row.MaxWidth(settings_max_width);
    title_row.Padding(Thickness{28, 20, 28, 8});
    title_row.ColumnDefinitions().Append(settings_column(GridUnitType::Star));
    title_row.ColumnDefinitions().Append(settings_column(GridUnitType::Auto));
    auto const heading = settings_text(label(L"SettingsTitle"), L"TitleTextBlockStyle");
    heading.VerticalAlignment(VerticalAlignment::Center);
    AutomationProperties::SetHeadingLevel(heading, Peers::AutomationHeadingLevel::Level1);
    title_row.Children().Append(heading);

    Button back;
    StackPanel back_content;
    back_content.Orientation(Orientation::Horizontal);
    back_content.Spacing(8);
    FontIcon back_icon;
    back_icon.Glyph(L"\xE72B");
    back_icon.FontSize(14);
    back_content.Children().Append(back_icon);
    back_content.Children().Append(settings_text(label(L"SettingsBackToWorkspace"), L"BodyTextBlockStyle"));
    back.Content(back_content);
    AutomationProperties::SetName(back, label(L"SettingsBackToWorkspace"));
    auto const return_to_workspace = [weak] {
        if (auto self = weak.get()) {
            self->ShowWorkspace();
            self->SettingsButton().Focus(FocusState::Programmatic);
        }
    };
    back.Click([return_to_workspace](auto const&, auto const&) { return_to_workspace(); });
    Grid::SetColumn(back, 1);
    title_row.Children().Append(back);

    Grid page_view;
    RowDefinition title_height, content_height;
    title_height.Height(GridLength{0, GridUnitType::Auto});
    content_height.Height(GridLength{1, GridUnitType::Star});
    page_view.RowDefinitions().Append(title_height);
    page_view.RowDefinitions().Append(content_height);
    page_view.Children().Append(title_row);
    Grid::SetRow(scroll, 1);
    page_view.Children().Append(scroll);
    page_view.KeyDown([return_to_workspace](IInspectable const&, Input::KeyRoutedEventArgs const& args) {
        if (args.Key() != Windows::System::VirtualKey::Escape) return;
        args.Handled(true);
        return_to_workspace();
    });

    std::array const text_fields{pattern, format, tc_build_exe, tc_build_args, tc_run_exe, tc_run_args, tc_json_box,
        chk_exe, chk_args, chk_accept, chk_wa, chk_json_box};
    std::array<Control, 15> const editable_controls{apply_rule, theme_picker, tab_width_picker, wrap_switch, assist_switch,
        default_tc_picker, tc_build_timeout, tc_run_timeout, tc_inherit_env, rescan_btn, tc_apply_btn,
        chk_enable_switch, chk_timeout, chk_inherit, chk_apply_btn};
    refresh_settings_ = [this, read_only, recovery_path_box, theme_picker, wrap_switch, assist_switch,
        tab_width_picker, tab_widths, default_tc_picker, default_tc_ids, default_lang, chk_enable_switch, refresh_probe, tc_picker, text_fields, editable_controls,
        previous_editable = std::optional<bool>{}]() mutable {
        auto const editable = SettingsEditable();
        if (previous_editable != editable) {
            for (auto const& field : text_fields) field.IsReadOnly(!editable);
            for (auto const& control : editable_controls) control.IsEnabled(editable);
            read_only.IsOpen(!editable);
            previous_editable = editable;
        }
        if (!editable) {
            read_only.Message(strings_.get(busy_ || shutting_down_ ? L"SettingsBusyHint" : L"SettingsReadOnlyHint"));
        }

        auto const theme = Root().RequestedTheme();
        auto const theme_index = theme == ElementTheme::Light ? 1 : (theme == ElementTheme::Dark ? 2 : 0);
        if (theme_picker.SelectedIndex() != theme_index) theme_picker.SelectedIndex(theme_index);
        if (wrap_switch.IsOn() != ui_preferences_.word_wrap) wrap_switch.IsOn(ui_preferences_.word_wrap);
        if (assist_switch.IsOn() != ui_preferences_.auto_pair) assist_switch.IsOn(ui_preferences_.auto_pair);
        if (chk_enable_switch.IsOn() != checker_settings_.enabled) chk_enable_switch.IsOn(checker_settings_.enabled);
        auto const match = std::find(tab_widths.begin(), tab_widths.end(), ui_preferences_.tab_width);
        auto const tab_index = match == tab_widths.end() ? -1 : static_cast<std::int32_t>(match - tab_widths.begin());
        if (tab_width_picker.SelectedIndex() != tab_index) tab_width_picker.SelectedIndex(tab_index);
        auto const default_tc = DefaultToolchainForLanguage(default_lang);
        auto const default_tc_it = std::find(default_tc_ids.begin(), default_tc_ids.end(), default_tc);
        auto const default_tc_idx = default_tc_it == default_tc_ids.end() ? -1
            : static_cast<std::int32_t>(default_tc_it - default_tc_ids.begin());
        if (default_tc_picker.SelectedIndex() != default_tc_idx) default_tc_picker.SelectedIndex(default_tc_idx);
        hstring const recovery_path{recovery_paths_.recovery_file.wstring()};
        if (recovery_path_box.Text() != recovery_path) recovery_path_box.Text(recovery_path);
        refresh_probe(tc_picker);
    };
    navigate_settings_ = [page_view, scroll, toolchains, checker, toolchain_options, checker_options, back](SettingsPage destination) {
        if (destination == SettingsPage::General) {
            scroll.ChangeView(nullptr, box_value(0.0).as<IReference<double>>(), nullptr, true);
            back.Focus(FocusState::Programmatic);
            return;
        }

        bool const is_toolchains = destination == SettingsPage::Toolchains;
        auto const section = is_toolchains ? toolchains : checker;
        auto const expander = is_toolchains ? toolchain_options : checker_options;
        expander.IsExpanded(true);
        page_view.UpdateLayout();
        BringIntoViewOptions options;
        options.VerticalAlignmentRatio(0);
        options.AnimationDesired(false);
        section.StartBringIntoView(options);
    };

    SettingsPageHost().Children().Append(page_view);
    WorkspaceSplit().Visibility(Visibility::Collapsed);
    WorkspaceStatusBar().Visibility(Visibility::Collapsed);
    SettingsPageHost().Visibility(Visibility::Visible);
    UpdateControls();
    page_view.UpdateLayout();
    navigate_settings_(page);
}

void MainWindow::Settings_Click(IInspectable const&, RoutedEventArgs const&) {
    ShowSettingsPage(SettingsPage::General);
}

void MainWindow::ConfigureToolchain_Click(IInspectable const&, RoutedEventArgs const&) {
    ShowSettingsPage(SettingsPage::Toolchains);
}

void MainWindow::ConfigureChecker_Click(IInspectable const&, RoutedEventArgs const&) {
    ShowSettingsPage(SettingsPage::Checker);
}

void MainWindow::UseExternalCheckerMenu_Click(IInspectable const&, RoutedEventArgs const&) {
    if (updating_ui_ || !WorkspaceMutable()) return;
    bool const next = MenuUseExternalCheckerItem().IsChecked();
    checker_settings_.enabled = next;
    if (checker_settings_.json_text.empty()) {
        checker_settings_.json_text = checker_configuration_.default_checker.dump(2);
    }
    ui_preferences_.checker = checker_settings_;
    ApplyWorkspaceUiPreferences();
    ScheduleRecoverySave();
    UpdateControls();
}

void MainWindow::ComparisonPolicy_Click(IInspectable const& sender, RoutedEventArgs const&) {
    if (updating_ui_) return;
    auto document = CurrentDocument();
    if (!document || !TestsMutable(document)) {
        UpdateCheckerMenuState(document);
        return;
    }
    std::string next = "trailing";
    if (sender == MenuCompareStrictItem()) next = "strict";
    else if (sender == MenuCompareByteItem()) next = "byte";
    if (document->comparison != next) {
        document->comparison = std::move(next);
        TestsChanged(document);
    }
    UpdateCheckerMenuState(document);
}

void MainWindow::RescanToolchains_Click(IInspectable const&, RoutedEventArgs const&) {
    RescanToolchains();
}
}
