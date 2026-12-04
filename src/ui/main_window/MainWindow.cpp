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

#include "MainWindow.h"

#include <QColor>
#include <QFile>
#include <QImage>
#include <QOperatingSystemVersion>
#include <QPixmap>
#include <QTimer>

#include <algorithm>

#include "core/function/GlobalSettingStation.h"
#include "core/model/SettingsObject.h"
#include "core/module/ModuleManager.h"
#include "core/utils/GpgUtils.h"
#include "ui/UIModuleManager.h"
#include "ui/UISignalStation.h"
#include "ui/main_window/GeneralMainWindow.h"
#include "ui/struct/settings_object/AppearanceSO.h"
#include "ui/widgets/KJLTitleBar.h"
#include "ui/widgets/KeyList.h"
#include "ui/widgets/TextEdit.h"
#include "ui/widgets/TextEditTabWidget.h"

namespace GpgFrontend::UI {

/**
 * @brief Turn the legacy colourful PNG action icons into a flat, single-colour
 * line set that matches the KJL-GPG design system. Alpha is preserved, so the
 * existing artwork's cut-outs and anti-aliased edges survive the tint.
 */
auto MakeThemeIcon(const QString& path) -> QIcon {
  QImage source(path);
  if (source.isNull()) return QIcon(path);

  const bool dark =
      GetSettings().value("appearance/ui_theme", "light").toString() == "dark";
  const QImage scaled = source.scaled(64, 64, Qt::KeepAspectRatio,
                                     Qt::SmoothTransformation)
                            .convertToFormat(QImage::Format_ARGB32);

  auto tinted = [&scaled](const QColor& color) -> QPixmap {
    QImage image = scaled;
    for (int y = 0; y < image.height(); ++y) {
      for (int x = 0; x < image.width(); ++x) {
        const auto pixel = image.pixel(x, y);
        image.setPixel(x, y,
                       qRgba(color.red(), color.green(), color.blue(),
                             qAlpha(pixel)));
      }
    }
    return QPixmap::fromImage(image);
  };

  QIcon icon;
  icon.addPixmap(tinted(dark ? QColor("#CBD5E1") : QColor("#334155")),
                 QIcon::Normal);
  icon.addPixmap(tinted(dark ? QColor("#93C5FD") : QColor("#2563EB")),
                 QIcon::Active);
  icon.addPixmap(tinted(dark ? QColor("#93C5FD") : QColor("#2563EB")),
                 QIcon::Selected);
  icon.addPixmap(tinted(dark ? QColor("#5B6A80") : QColor("#A8B3C4")),
                 QIcon::Disabled);
  return icon;
}

MainWindow::MainWindow() : GeneralMainWindow("main_window") {
  this->setWindowTitle(qApp->applicationDisplayName());
  RegisterNamedQObject("main_window", this);
}

void MainWindow::Init() noexcept {
  try {
    /* get path where app was started */
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    edit_ = new TextEdit(this);
    setCentralWidget(edit_);
    RegisterNamedQObject("main_window_edit", edit_);

    /* the list of Keys available*/
    m_key_list_ = new KeyList(
        kGpgFrontendDefaultChannel,
        KeyMenuAbility::kREFRESH | KeyMenuAbility::kCHECK_ALL |
            KeyMenuAbility::kUNCHECK_ALL | KeyMenuAbility::kCOLUMN_FILTER |
            KeyMenuAbility::kSEARCH_BAR | KeyMenuAbility::kKEY_DATABASE |
            KeyMenuAbility::kKEY_GROUP,
        GpgKeyTableColumn::kTYPE | GpgKeyTableColumn::kNAME |
            GpgKeyTableColumn::kKEY_ID | GpgKeyTableColumn::kEMAIL_ADDRESS |
            GpgKeyTableColumn::kUSAGE | GpgKeyTableColumn::kOWNER_TRUST |
            GpgKeyTableColumn::kCOMMENT | GpgKeyTableColumn::kCREATE_DATE,
        this);

    info_board_ = new InfoBoardWidget(this);

    /* List of binary Attachments */
    attachment_dock_created_ = false;

    /* Variable containing if restart is needed */
    this->SlotSetRestartNeeded(0);

    // init menu bar
    this->setMenuBar(new QMenuBar());

    create_actions();
    create_menus();
    create_tool_bars();
    create_status_bar();
    create_dock_windows();
    init_main_window_style();

    // Replace the native window frame with the themed title bar and keep the
    // menu bar docked right below it, unless the user prefers the system title
    // bar (the default on Windows 7, where the compositor cannot draw the
    // shadow and snap animation the custom one relies on).
    if (!KJLTitleBar::UseSystemTitleBar()) {
      KJLTitleBar::InstallFor(this);
    }

    // Automated UI snapshots need a deterministic window rectangle: the
    // hosted CI desktop picks its own placement for new windows, which used to
    // leave a strip of wallpaper inside the captured image.
    if (qEnvironmentVariableIsSet("KJL_SNAPSHOT_MODE")) {
      // Fill the hosted desktop instead of a fixed size: the runner's virtual
      // display is smaller than a real 1366x768 machine, and a window larger
      // than the screen is captured half in black.
      const auto place = [this]() {
        const auto avail = screen() != nullptr ? screen()->availableGeometry()
                                               : QRect(0, 0, 1180, 780);
        // A margin keeps the native window frame on screen for the capture that
        // demonstrates the system title bar.
        const auto margin = qEnvironmentVariableIntValue("KJL_SNAPSHOT_MARGIN");
        setGeometry(avail.x() + margin, avail.y() + margin,
                    qMin(1180, avail.width()) - 2 * margin,
                    qMin(780, avail.height()) - 2 * margin);
      };
      QTimer::singleShot(300, this, place);
      QTimer::singleShot(1500, this, place);

      // The window manager may still clamp the rectangle to the desktop, and
      // GetWindowRect() reports nothing useful for this window on the CI host.
      // Publish the rectangle the window really ended up with, in device
      // pixels, so the capture is exact and never includes the wallpaper.
      const auto publish_rect = [this]() {
        const auto rect_file = qEnvironmentVariable("KJL_SNAPSHOT_RECT");
        if (rect_file.isEmpty()) return;

        const auto frame = frameGeometry();
        const auto dpr = devicePixelRatioF();
        QFile file(rect_file);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
        file.write(QStringLiteral("%1 %2 %3 %4 %5")
                       .arg(qRound(frame.x() * dpr))
                       .arg(qRound(frame.y() * dpr))
                       .arg(qRound(frame.width() * dpr))
                       .arg(qRound(frame.height() * dpr))
                       .arg(qRound(minimumSizeHint().height() * dpr))
                       .toUtf8());
        file.close();
      };
      QTimer::singleShot(2000, this, publish_rect);

      // Optional second capture: open a dialog so the shot shows it, not just
      // the main window. "keygen" is the generate-key dialog.
      if (qEnvironmentVariable("KJL_SNAPSHOT_DIALOG") == "keygen" &&
          generate_key_pair_act_ != nullptr) {
        QTimer::singleShot(1400, this,
                           [this]() { generate_key_pair_act_->trigger(); });
      }
    }

    connect(this, &MainWindow::SignalRestartApplication,
            UISignalStation::GetInstance(),
            &UISignalStation::SignalRestartApplication);

    connect(this, &MainWindow::SignalUIRefresh, UISignalStation::GetInstance(),
            &UISignalStation::SignalUIRefresh);
    connect(this, &MainWindow::SignalKeyDatabaseRefresh,
            UISignalStation::GetInstance(),
            &UISignalStation::SignalKeyDatabaseRefresh);

    connect(edit_->TabWidget(), &TextEditTabWidget::currentChanged, this,
            &MainWindow::slot_switch_menu_control_mode);
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalRefreshStatusBar, this,
            [=](const QString& message, int timeout) {
              statusBar()->showMessage(message, timeout);
            });
    connect(
        UISignalStation::GetInstance(),
        &UISignalStation::SignalMainWindowUpdateBasicOperaMenu, this,
        [=](unsigned int mask) {
          operations_menu_mask_ = mask;
          slot_update_operations_menu_by_checked_keys(operations_menu_mask_);
        });
    connect(UISignalStation::GetInstance(),
            &UISignalStation::SignalMainWindowOpenFile, this,
            &MainWindow::SlotOpenFile);

#ifndef Q_OS_WINDOWS
    // check if GnuPG is configured to use a GUI pinentry, and if not, show a
    // warning message to user
    connect(this, &MainWindow::SignalLoaded, this, [=]() {
      QTimer::singleShot(3000, [self = QPointer<MainWindow>(this)]() -> void {
        if (self && DecidePinentry().isEmpty()) {
          QMessageBox::warning(
              self, tr("GUI Pinentry Not Found"),
              tr("No suitable *graphical* Pinentry program was found on your "
                 "system.\n\n"
                 "Please install a GUI-based Pinentry (e.g., 'pinentry-qt', "
                 "'pinentry-gnome3', or 'pinentry-mac' on macOS).\n\n"
                 "Without a GUI Pinentry, GnuPG cannot prompt you for "
                 "passwords or passphrases.\n\n"
                 "After installing it, please restart KJL-GPG. The "
                 "configuration file will be updated automatically."));
        }
      });
    });
#endif

    popup_menu_ = new QMenu(this);

    popup_menu_->addAction(append_selected_keys_act_);
    popup_menu_->addAction(append_key_create_date_to_editor_act_);
    popup_menu_->addAction(append_key_expire_date_to_editor_act_);
    popup_menu_->addAction(append_key_fingerprint_to_editor_act_);
    popup_menu_->addSeparator();
    popup_menu_->addAction(copy_mail_address_to_clipboard_act_);
    popup_menu_->addAction(copy_key_default_uid_to_clipboard_act_);
    popup_menu_->addAction(copy_key_id_to_clipboard_act_);
    popup_menu_->addAction(set_owner_trust_of_key_act_);
    popup_menu_->addAction(add_key_2_favourite_act_);
    popup_menu_->addAction(remove_key_from_favourtie_act_);

    popup_menu_->addSeparator();
    popup_menu_->addAction(show_key_details_act_);

    connect(m_key_list_, &KeyList::SignalRequestContextMenu, this,
            &MainWindow::slot_popup_menu_by_key_list);
    connect(this, &MainWindow::SignalLoaded, this, [this]() {
      QTimer::singleShot(100, this,
                         [self = QPointer<MainWindow>(this)]() -> void {
                           if (self == nullptr) return;
                           self->slot_maybe_show_wizard();
                         });
    });

    // restore settings and window state
    restore_settings();

    // Important: restore window geometry before restoring QMainWindow dock
    // state. Otherwise docks may be restored against a too-small default window
    // size.
    RestoreSettingsOnce();

    // If no previous state is saved, apply a default layout after the event
    // loop starts.
    const bool state_restored = restoreWindowState();
    QTimer::singleShot(0, this, [this, state_restored]() -> void {
      if (!state_restored) {
        apply_default_layout();
      }
    });

    info_board_->AssociateTabWidget(edit_->TabWidget());

    slot_switch_menu_control_mode(0);

    // check if there are invalid key databases and notify user
    check_and_notify_invalid_key_dbs();

    // loading process is done
    emit SignalLoaded();

    // notify other modules that application is loaded
    Module::TriggerEvent("APPLICATION_LOADED",
                         {
                             {"main_window", GFBuffer(RegisterQObject(this))},
                         });
  } catch (...) {
    LOG_W() << tr("Critical error occur while loading KJL-GPG.");
    QMessageBox::critical(
        nullptr, tr("Loading Failed"),
        tr("Critical error occur while loading KJL-GPG."));
    QCoreApplication::quit();
    exit(0);
  }
}

void MainWindow::restore_settings() {
  auto settings = GetSettings();
  if (!settings.contains("gnupg/non_ascii_at_file_operation")) {
    settings.setValue("gnupg/non_ascii_at_file_operation", true);
  }

  prohibit_update_checking_ =
      settings.value("network/prohibit_update_check", true).toBool();
  show_wizard_on_startup_ = settings.value("wizard/show_wizard", true).toBool();

  AppearanceSO const appearance(SettingsObject("general_settings_state"));

  icon_style_ = appearance.tool_bar_button_style;
  icon_size_ =
      QSize(appearance.tool_bar_icon_width, appearance.tool_bar_icon_height);

  crypt_tool_bar_->clear();

  if ((appearance.tool_bar_crypto_operas_type & GpgOperation::kENCRYPT) != 0) {
    crypt_tool_bar_->addAction(encrypt_act_);
  }
  if ((appearance.tool_bar_crypto_operas_type & GpgOperation::kDECRYPT) != 0) {
    crypt_tool_bar_->addAction(decrypt_act_);
  }
  if ((appearance.tool_bar_crypto_operas_type & GpgOperation::kSIGN) != 0) {
    crypt_tool_bar_->addAction(sign_act_);
  }
  if ((appearance.tool_bar_crypto_operas_type & GpgOperation::kVERIFY) != 0) {
    crypt_tool_bar_->addAction(verify_act_);
  }
  if ((appearance.tool_bar_crypto_operas_type & GpgOperation::kENCRYPT_SIGN) !=
      0) {
    crypt_tool_bar_->addAction(encrypt_sign_act_);
  }
  if ((appearance.tool_bar_crypto_operas_type &
       GpgOperation::kDECRYPT_VERIFY) != 0) {
    crypt_tool_bar_->addAction(decrypt_verify_act_);
  }
  if ((appearance.tool_bar_crypto_operas_type &
       GpgOperation::kSYMMETRIC_ENCRYPT) != 0) {
    crypt_tool_bar_->addAction(sym_encrypt_act_);
  }

  apply_tool_bar_appearance();
}

void MainWindow::close_attachment_dock() {
  if (!attachment_dock_created_) {
    return;
  }
  attachment_dock_->close();
  attachment_dock_->deleteLater();
  attachment_dock_created_ = false;
}

void MainWindow::closeEvent(QCloseEvent* event) {
  if (!edit_->MaybeSaveAnyTab()) {
    event->ignore();
    return;
  }

  // Only now that the close is certain: wipe what the editor pages and the
  // info board are holding before anything is torn down.
  edit_->WipeAllTabs();
  info_board_->SlotReset();

  GeneralMainWindow::closeEvent(event);
}

auto MainWindow::create_action(const QString& id, const QString& name,
                               const QString& icon, const QString& too_tip,
                               const QContainer<QKeySequence>& shortcuts)
    -> QAction* {
  auto* action = new QAction(name, this);

  if (!icon.isEmpty()) {
    action->setIcon(MakeThemeIcon(icon));
  }

  action->setToolTip(too_tip);
  action->setStatusTip(too_tip);

  if (!shortcuts.isEmpty()) {
    action->setShortcuts(
        QList<QKeySequence>{shortcuts.cbegin(), shortcuts.cend()});
  }

  buffered_actions_.insert(id, {action});
  return action;
}

void MainWindow::slot_popup_menu_by_key_list(QContextMenuEvent* event,
                                             KeyTable* key_table) {
  if (event == nullptr || key_table == nullptr) return;

  const auto key_table_name = key_table->objectName();

  LOG_D() << "current key table object name: " << key_table_name;

  if (key_table_name == "favourite") {
    remove_key_from_favourtie_act_->setVisible(true);
    add_key_2_favourite_act_->setVisible(false);
  } else {
    remove_key_from_favourtie_act_->setVisible(false);
    add_key_2_favourite_act_->setVisible(true);
  }

  popup_menu_->popup(event->globalPos());
}

auto MainWindow::GetCurrentGpgContextChannel() const -> int {
  return m_key_list_->GetCurrentGpgContextChannel();
}

auto MainWindow::check_and_notify_invalid_key_dbs() -> void {
  auto key_dbs = GetAllKeyDatabaseInfoBySettings();
  auto active_dbs = GetGpgKeyDatabaseInfos();

  // 1. Filter and identify invalid databases
  QString details;
  int invalid_count = 0;

  for (const auto& key_db : key_dbs) {
    bool is_active = std::find_if(active_dbs.begin(), active_dbs.end(),
                                  [key_db](const KeyDatabaseInfo& i) -> bool {
                                    return i.name == key_db.name;
                                  }) != active_dbs.end();

    if (!key_db.valid || !is_active) {
      invalid_count++;
      details += tr("Name: %1").arg(key_db.name) + "\n" +
                 tr("Path: %1").arg(key_db.origin_path) + "\n\n";
    }
  }

  // If everything is valid, just log and exit
  if (invalid_count == 0) {
    LOG_D() << "No invalid key databases detected.";
    return;
  }

  // 2. Configure the Message Box
  auto* msg_box = new QMessageBox(this);
  msg_box->setIcon(QMessageBox::Warning);
  msg_box->setWindowTitle(tr("Invalid Key Databases"));
  msg_box->setAttribute(Qt::WA_DeleteOnClose);

  // Main summary text (Large font)
  msg_box->setText(
      tr("Detected %1 invalid key database(s).").arg(invalid_count));
  // Secondary description text
  msg_box->setInformativeText(
      tr("The application cannot load these databases. "
         "Please review the details below and fix the issues in the GnuPG "
         "Controller."));

  // Technical details hidden behind the "Show Details..." button
  msg_box->setDetailedText(details);
  msg_box->addButton(QMessageBox::Ignore);

  // 4. Execute and Handle Interaction
  LOG_W() << "Invalid key databases detected count: " << invalid_count;
  msg_box->show();
}

void MainWindow::ApplyAppearanceSettingsToOpenedWidgets() {
  if (edit_ != nullptr && edit_->TabWidget() != nullptr) {
    auto* tab_widget = edit_->TabWidget();

    for (int i = 0; i < tab_widget->count(); ++i) {
      auto* page = qobject_cast<PlainTextEditorPage*>(tab_widget->widget(i));
      if (page == nullptr) continue;

      page->ApplyAppearanceSettings();
    }
  }

  if (info_board_ != nullptr) {
    AppearanceSO const appearance(SettingsObject("general_settings_state"));

    const auto text_edits = info_board_->findChildren<QTextEdit*>();
    for (auto* text_edit : text_edits) {
      QFont font = text_edit->font();
      font.setPointSize(appearance.info_board_font_size);
      text_edit->setFont(font);
    }
  }
}

}  // namespace GpgFrontend::UI
