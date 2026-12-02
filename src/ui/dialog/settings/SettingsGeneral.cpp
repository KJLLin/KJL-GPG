/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include "SettingsGeneral.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>

#include "SettingsDialog.h"
#include "core/function/GlobalSettingStation.h"
#include "ui/widgets/KJLTitleBar.h"
#include "ui_GeneralSettings.h"

namespace GpgFrontend::UI {

GeneralTab::GeneralTab(QWidget* parent)
    : QWidget(parent),
      ui_(GpgFrontend::SecureCreateSharedObject<Ui_GeneralSettings>()) {
  ui_->setupUi(this);

  auto* appearance_box = new QGroupBox(tr("Appearance"), this);
  auto* appearance_layout = new QFormLayout(appearance_box);
  appearance_layout->setContentsMargins(12, 20, 12, 12);
  appearance_layout->setSpacing(10);
  ui_theme_select_ = new QComboBox(appearance_box);
  ui_theme_select_->addItem(tr("Light"), "light");
  ui_theme_select_->addItem(tr("Dark"), "dark");
  appearance_layout->addRow(tr("UI theme:"), ui_theme_select_);

  use_system_title_bar_ =
      new QCheckBox(tr("Use system title bar"), appearance_box);
  use_system_title_bar_->setToolTip(
      tr("Draw the window frame and title bar by the operating system instead "
         "of the built-in modern one. Takes effect after restart."));
  appearance_layout->addRow(use_system_title_bar_);

  ui_->verticalLayout->insertWidget(1, appearance_box);
  connect(ui_theme_select_, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &GeneralTab::SignalRestartNeeded);
  connect(use_system_title_bar_, &QCheckBox::toggled, this,
          &GeneralTab::SignalRestartNeeded);

  ui_->cacheBox->setTitle(tr("Base"));

  ui_->clearGpgPasswordCacheCheckBox->setText(
      tr("Clear gpg password cache when closing KJL-GPG."));

  ui_->modulePolicyLabel->setText(tr("Module Loading Policy:"));
  ui_->modulePolicyComboBox->addItem(tr("Only Integrated Modules"),
                                     "only_integrated");
  ui_->modulePolicyComboBox->addItem(tr("All Modules"), "all");
  ui_->modulePolicyComboBox->addItem(tr("Disable"), "disable");

  ui_->importConfirmationBox->setTitle(tr("Operation"));

  ui_->defaultWorkspaceAsLabel->setText(tr("Default Workspace As:"));
  ui_->filePanelRadioButton->setText(tr("File Panel"));
  ui_->textEditorRadioButton->setText(tr("Text Editor"));

  auto* workspace_button_group = new QButtonGroup(this);
  workspace_button_group->addButton(ui_->filePanelRadioButton);
  workspace_button_group->addButton(ui_->textEditorRadioButton);

  ui_->homePathAsDefaultPathcheckBox->setText(
      tr("Use home path as the default path for FilePanel"));

  ui_->restoreTextEditorPageCheckBox->setText(
      tr("Cache text editor contents."));

  ui_->importConfirmationCheckBox->setText(
      tr("Import files dropped on the Key List without confirmation."));

  ui_->langBox->setTitle(tr("Language"));
  ui_->langNoteLabel->setText(
      "<b>" + tr("NOTE") + tr(": ") + "</b>" +
      tr("KJL-GPG will restart automatically if you change the language!"));

  ui_->dataBox->setTitle(tr("Data"));
  ui_->clearAllLogFilesButton->setText(
      tr("Clear All Log (Total Size: %1)")
          .arg(GlobalSettingStation::GetInstance().GetLogFilesSize()));
  ui_->clearAllDataObjectsButton->setText(
      tr("Clear All Data Objects (Total Size: %1)")
          .arg(GlobalSettingStation::GetInstance().GetDataObjectsFilesSize()));

  ui_->revealInFileExplorerButton->setText(tr("Reveal in File Explorer"));

  lang_ = SettingsDialog::ListLanguages();
  for (const auto& l : lang_) {
    ui_->langSelectBox->addItem(l);
  }
  connect(ui_->langSelectBox, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &GeneralTab::SignalRestartNeeded);

  connect(ui_->clearAllLogFilesButton, &QPushButton::clicked, this, [=]() {
    GlobalSettingStation::GetInstance().ClearAllLogFiles();
    ui_->clearAllLogFilesButton->setText(
        tr("Clear All Log (Total Size: %1)")
            .arg(GlobalSettingStation::GetInstance().GetLogFilesSize()));
  });

  connect(ui_->clearAllDataObjectsButton, &QPushButton::clicked, this, [=]() {
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(
        this, tr("Confirm"),
        tr("Are you sure you want to clear all data objects?\nThis will result "
           "in loss of all cached form positions, statuses, key servers, etc."),
        QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
      GlobalSettingStation::GetInstance().ClearAllDataObjects();
      ui_->clearAllDataObjectsButton->setText(
          tr("Clear All Data Objects (Total Size: %1)")
              .arg(GlobalSettingStation::GetInstance()
                       .GetDataObjectsFilesSize()));
    }
  });

  connect(ui_->revealInFileExplorerButton, &QPushButton::clicked, this, [=]() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(
        GlobalSettingStation::GetInstance().GetAppDataPath()));
  });

  SetSettings();
}

void GeneralTab::SetSettings() {
  auto settings = GetSettings();

  const auto ui_theme =
      settings.value("appearance/ui_theme", "light").toString();
  ui_theme_select_->setCurrentIndex(
      qMax(0, ui_theme_select_->findData(ui_theme)));

  use_system_title_bar_->setChecked(
      settings.value("appearance/use_system_title_bar",
                     KJLTitleBar::DefaultUseSystemTitleBar())
          .toBool());

  auto default_workspace_as =
      settings.value("basic/default_workspace_as", "file_panel").toString();
  if (default_workspace_as == "file_panel") {
    ui_->filePanelRadioButton->setChecked(true);
  } else {
    ui_->textEditorRadioButton->setChecked(true);
  }

  auto home_path_as_file_panel_default_path =
      settings.value("basic/home_path_as_file_panel_default_path", true)
          .toBool();
  ui_->homePathAsDefaultPathcheckBox->setCheckState(
      home_path_as_file_panel_default_path ? Qt::Checked : Qt::Unchecked);

  auto clear_gpg_password_cache =
      settings.value("basic/clear_gpg_password_cache", true).toBool();
  ui_->clearGpgPasswordCacheCheckBox->setCheckState(
      clear_gpg_password_cache ? Qt::Checked : Qt::Unchecked);

  auto restore_text_editor_page =
      settings.value("basic/restore_text_editor_page", true).toBool();
  ui_->restoreTextEditorPageCheckBox->setCheckState(
      restore_text_editor_page ? Qt::Checked : Qt::Unchecked);

  auto confirm_import_keys =
      settings.value("basic/confirm_import_keys", false).toBool();
  ui_->importConfirmationCheckBox->setCheckState(
      confirm_import_keys ? Qt::Checked : Qt::Unchecked);

  auto module_loading_policy =
      settings.value("basic/module_loading_policy", "only_integrated")
          .toString();
  if (module_loading_policy == "all") {
    ui_->modulePolicyComboBox->setCurrentIndex(
        ui_->modulePolicyComboBox->findData("all"));
  } else if (module_loading_policy == "only_integrated") {
    ui_->modulePolicyComboBox->setCurrentIndex(
        ui_->modulePolicyComboBox->findData("only_integrated"));
  } else if (module_loading_policy == "disable") {
    ui_->modulePolicyComboBox->setCurrentIndex(
        ui_->modulePolicyComboBox->findData("disable"));
  } else {
    ui_->modulePolicyComboBox->findData("only_integrated");
  }

  auto lang_key = settings.value("basic/lang").toString();
  auto lang_value = lang_.value(lang_key);
  if (!lang_.empty()) {
    ui_->langSelectBox->setCurrentIndex(
        ui_->langSelectBox->findText(lang_value));
  } else {
    ui_->langSelectBox->setCurrentIndex(0);
  }
}

void GeneralTab::ApplySettings() {
  auto settings = GpgFrontend::GetSettings();

  settings.setValue(
      "basic/default_workspace_as",
      ui_->filePanelRadioButton->isChecked() ? "file_panel" : "text_editor");

  settings.setValue("basic/home_path_as_file_panel_default_path",
                    ui_->homePathAsDefaultPathcheckBox->isChecked());
  settings.setValue("basic/clear_gpg_password_cache",
                    ui_->clearGpgPasswordCacheCheckBox->isChecked());
  settings.setValue("basic/restore_text_editor_page",
                    ui_->restoreTextEditorPageCheckBox->isChecked());
  settings.setValue("basic/confirm_import_keys",
                    ui_->importConfirmationCheckBox->isChecked());
  settings.setValue("appearance/ui_theme",
                    ui_theme_select_->currentData().toString());
  settings.setValue("appearance/use_system_title_bar",
                    use_system_title_bar_->isChecked());
  settings.setValue("basic/lang", lang_.key(ui_->langSelectBox->currentText()));
  settings.setValue("basic/module_loading_policy",
                    ui_->modulePolicyComboBox->currentData().toString());
}

}  // namespace GpgFrontend::UI
