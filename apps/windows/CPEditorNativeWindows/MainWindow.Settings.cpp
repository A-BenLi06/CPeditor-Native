#include "pch.h"
#include "MainWindow.xaml.h"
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
Border settings_row(hstring const& title, hstring const& description, wchar_t const* glyph, Control const& action) {
    Grid row;
    row.MinHeight(36);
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

    AutomationProperties::SetName(action, title);
    action.VerticalAlignment(VerticalAlignment::Center);
    Grid::SetColumn(action, 2);
    row.Children().Append(action);
    return make_settings_card(row);
}
Grid settings_page(StackPanel const& body, InfoBar const& feedback = nullptr, Button const& apply = nullptr) {
    Grid page;
    RowDefinition content_row, footer_row;
    content_row.Height(GridLength{1, GridUnitType::Star});
    footer_row.Height(GridLength{0, GridUnitType::Auto});
    page.RowDefinitions().Append(content_row);
    page.RowDefinitions().Append(footer_row);

    body.Padding(Thickness{24, 8, 24, 24});
    body.MaxWidth(1000);
    ScrollViewer scroll;
    scroll.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
    scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Disabled);
    scroll.Content(body);
    page.Children().Append(scroll);

    if (apply) {
        StackPanel actions;
        actions.Padding(Thickness{24, 12, 24, 12});
        actions.Spacing(8);
        actions.MaxWidth(body.MaxWidth());
        actions.Children().Append(feedback);
        apply.HorizontalAlignment(HorizontalAlignment::Right);
        actions.Children().Append(apply);

        Border footer;
        footer.Style(settings_style(L"SettingsFooterStyle"));
        footer.Child(actions);
        Grid::SetRow(footer, 1);
        page.Children().Append(footer);
    }
    return page;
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
        if (doc->result) RenderResult(doc);
    } else {
        UpdateCheckerMenuState({});
    }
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

void MainWindow::SelectSettingsToolchain() {
    if (!settings_toolchain_picker_) return;
    auto const document = CurrentDocument();
    if (!document) return;
    auto const& choices = runner_configuration_.toolchains;
    auto const match = std::find_if(choices.begin(), choices.end(),
        [&](auto const& choice) { return choice.id == document->toolchain; });
    if (match != choices.end()) {
        settings_toolchain_picker_.SelectedIndex(static_cast<std::int32_t>(match - choices.begin()));
    }
}

void MainWindow::ShowSettingsWindow(SettingsPage page) {
    if (!initialized_ || shutting_down_) return;

    auto const index = static_cast<std::uint32_t>(page);
    if (settings_window_) {
        if (page == SettingsPage::Toolchains) SelectSettingsToolchain();
        settings_navigation_.SelectedItem(settings_navigation_.MenuItems().GetAt(index));
        settings_window_.Activate();
        return;
    }

    auto const mono = FontFamily{L"Cascadia Mono, Consolas, Courier New"};
    auto const weak = get_weak();
    auto const label = [this](wchar_t const* key) { return strings_.get(key); };

    InfoBar read_only;
    read_only.IsClosable(false);
    read_only.Severity(InfoBarSeverity::Informational);

    StackPanel general_panel;
    general_panel.Spacing(8);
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
    general_panel.Children().Append(settings_row(label(L"SettingsThemeLabel"),
        label(L"SettingsAppearanceDescription"), L"\xE771", theme_picker));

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

    auto const recovery_title = settings_text(label(L"SettingsRecoverySection"), L"BodyStrongTextBlockStyle");
    recovery_title.Margin(Thickness{0, 16, 0, 0});
    general_panel.Children().Append(recovery_title);
    general_panel.Children().Append(make_settings_card(recovery));

    StackPanel editor_panel;
    editor_panel.Spacing(8);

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
    constexpr std::array<std::uint32_t, 3> tab_widths{2, 4, 8};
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
    tc_picker.SelectedIndex(runner_configuration_.toolchains.empty() ? -1 : 0);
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
    chk_panel.Children().Append(settings_row(label(L"SettingsCheckerSection"),
        label(L"SettingsCheckerEnabled"), L"\xE9D9", chk_enable_switch));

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

    std::array<Grid, 4> const pages{
        settings_page(general_panel),
        settings_page(editor_panel),
        settings_page(tc_panel, tc_feedback, tc_apply_btn),
        settings_page(chk_panel, chk_feedback, chk_apply_btn),
    };
    struct Destination { wchar_t const* resource; wchar_t const* glyph; };
    std::array const destinations{
        Destination{L"SettingsTabGeneral", L"\xE713"},
        Destination{L"SettingsTabEditor", L"\xE70F"},
        Destination{L"SettingsTabToolchains", L"\xE90F"},
        Destination{L"SettingsTabChecker", L"\xE9D9"},
    };

    NavigationView navigation;
    navigation.IsBackButtonVisible(NavigationViewBackButtonVisible::Collapsed);
    navigation.IsSettingsVisible(false);
    navigation.PaneDisplayMode(NavigationViewPaneDisplayMode::Auto);
    navigation.OpenPaneLength(208);
    navigation.CompactModeThresholdWidth(630);
    navigation.ExpandedModeThresholdWidth(890);
    for (auto const& destination : destinations) {
        NavigationViewItem item;
        FontIcon icon;
        icon.Glyph(destination.glyph);
        item.Icon(icon);
        item.Content(box_value(label(destination.resource)));
        navigation.MenuItems().Append(item);
    }

    auto const heading = settings_text({}, L"TitleTextBlockStyle");
    AutomationProperties::SetHeadingLevel(heading, Peers::AutomationHeadingLevel::Level1);
    navigation.Header(heading);
    navigation.AlwaysShowHeader(true);

    Grid content;
    RowDefinition read_only_row, page_row;
    read_only_row.Height(GridLength{0, GridUnitType::Auto});
    page_row.Height(GridLength{1, GridUnitType::Star});
    content.RowDefinitions().Append(read_only_row);
    content.RowDefinitions().Append(page_row);
    read_only.Margin(Thickness{24, 4, 24, 8});
    read_only.MaxWidth(952);
    content.Children().Append(read_only);

    Grid page_host;
    Grid::SetRow(page_host, 1);
    for (auto const& page_view : pages) {
        page_view.Visibility(Visibility::Collapsed);
        page_host.Children().Append(page_view);
    }
    content.Children().Append(page_host);
    navigation.Content(content);

    navigation.SelectionChanged([heading, pages, current = pages.size()](NavigationView const& sender,
        NavigationViewSelectionChangedEventArgs const& args) mutable {
        auto const item = args.SelectedItem().try_as<NavigationViewItem>();
        std::uint32_t next{};
        if (!item || !sender.MenuItems().IndexOf(item, next) || next >= pages.size() || next == current) return;
        if (current < pages.size()) pages[current].Visibility(Visibility::Collapsed);
        pages[next].Visibility(Visibility::Visible);
        heading.Text(unbox_value<hstring>(item.Content()));
        current = next;
    });

    Grid root;
    root.Style(settings_style(L"SettingsSurfaceStyle"));
    root.Children().Append(navigation);

    Window window;
    window.Title(hstring{UiStrings::format(label(L"SettingsWindowTitleFormat"),
        {std::wstring{label(L"SettingsTitle")}, std::wstring{label(UiStrings::app_title)}})});
    window.Content(root);
    auto const app_window = window.AppWindow();
    auto const owner_display = Microsoft::UI::Windowing::DisplayArea::GetFromWindowId(
        AppWindow().Id(), Microsoft::UI::Windowing::DisplayAreaFallback::Nearest);
    auto const scale = static_cast<double>(GetDpiForWindow(WindowHandle())) / USER_DEFAULT_SCREEN_DPI;
    auto width = static_cast<std::int32_t>(1080 * scale);
    auto height = static_cast<std::int32_t>(760 * scale);
    if (owner_display) {
        auto const work = owner_display.WorkArea();
        width = std::min(width, work.Width);
        height = std::min(height, work.Height);
        app_window.MoveAndResize({work.X + (work.Width - width) / 2,
                                  work.Y + (work.Height - height) / 2, width, height});
    } else {
        app_window.Resize({width, height});
    }

    if (auto presenter = app_window.Presenter().try_as<Microsoft::UI::Windowing::OverlappedPresenter>()) {
        auto const minimum_width = std::min(width, static_cast<std::int32_t>(480 * scale));
        auto const minimum_height = std::min(height, static_cast<std::int32_t>(400 * scale));
        presenter.PreferredMinimumWidth(box_value(minimum_width).as<IReference<std::int32_t>>());
        presenter.PreferredMinimumHeight(box_value(minimum_height).as<IReference<std::int32_t>>());
    }

    window.Closed([weak](auto const&, auto const&) {
        if (auto self = weak.get()) {
            self->refresh_settings_ = {};
            self->settings_toolchain_picker_ = nullptr;
            self->settings_navigation_ = nullptr;
            self->settings_window_ = nullptr;
        }
    });
    settings_window_ = window;
    settings_navigation_ = navigation;
    settings_toolchain_picker_ = tc_picker;
    SelectSettingsToolchain();

    std::array const text_fields{tc_build_exe, tc_build_args, tc_run_exe, tc_run_args, tc_json_box,
        chk_exe, chk_args, chk_accept, chk_wa, chk_json_box};
    std::array<Control, 13> const editable_controls{theme_picker, tab_width_picker, wrap_switch, assist_switch,
        tc_build_timeout, tc_run_timeout, tc_inherit_env, rescan_btn, tc_apply_btn,
        chk_enable_switch, chk_timeout, chk_inherit, chk_apply_btn};
    refresh_settings_ = [this, root, read_only, recovery_path_box, theme_picker, wrap_switch, assist_switch,
        tab_width_picker, tab_widths, chk_enable_switch, refresh_probe, tc_picker, text_fields, editable_controls,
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
        if (root.RequestedTheme() != theme) root.RequestedTheme(theme);
        auto const theme_index = theme == ElementTheme::Light ? 1 : (theme == ElementTheme::Dark ? 2 : 0);
        if (theme_picker.SelectedIndex() != theme_index) theme_picker.SelectedIndex(theme_index);
        if (wrap_switch.IsOn() != ui_preferences_.word_wrap) wrap_switch.IsOn(ui_preferences_.word_wrap);
        if (assist_switch.IsOn() != ui_preferences_.auto_pair) assist_switch.IsOn(ui_preferences_.auto_pair);
        if (chk_enable_switch.IsOn() != checker_settings_.enabled) chk_enable_switch.IsOn(checker_settings_.enabled);
        auto const match = std::find(tab_widths.begin(), tab_widths.end(), ui_preferences_.tab_width);
        auto const tab_index = match == tab_widths.end() ? -1 : static_cast<std::int32_t>(match - tab_widths.begin());
        if (tab_width_picker.SelectedIndex() != tab_index) tab_width_picker.SelectedIndex(tab_index);
        hstring const recovery_path{recovery_paths_.recovery_file.wstring()};
        if (recovery_path_box.Text() != recovery_path) recovery_path_box.Text(recovery_path);
        refresh_probe(tc_picker);
    };
    refresh_settings_();
    navigation.SelectedItem(navigation.MenuItems().GetAt(index));
    window.Activate();
}

void MainWindow::Settings_Click(IInspectable const&, RoutedEventArgs const&) {
    ShowSettingsWindow(SettingsPage::General);
}

void MainWindow::ConfigureToolchain_Click(IInspectable const&, RoutedEventArgs const&) {
    ShowSettingsWindow(SettingsPage::Toolchains);
}

void MainWindow::ConfigureChecker_Click(IInspectable const&, RoutedEventArgs const&) {
    ShowSettingsWindow(SettingsPage::Checker);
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
