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
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef KJL_UI_WIDGETS_KJL_TITLE_BAR_H_
#define KJL_UI_WIDGETS_KJL_TITLE_BAR_H_

#include <QPointer>
#include <QWidget>

class QLabel;
class QMainWindow;
class QMenuBar;
class QToolButton;

namespace GpgFrontend::UI {

/**
 * @brief Frameless window chrome for the main window.
 *
 * Draws the application icon, the window title and the minimise / maximise /
 * close buttons with the same design language as the rest of the UI, and
 * merges the menu bar directly below it, replacing the native Windows frame
 * (which cannot follow the light / dark theme).
 */
class KJLTitleBar : public QWidget {
  Q_OBJECT

 public:
  explicit KJLTitleBar(QMainWindow* window);

  /**
   * @brief Replace the native frame of the window with this title bar and
   * move the existing menu bar underneath it.
   */
  static void InstallFor(QMainWindow* window);

  /**
   * @brief Whether the system title bar is the default on this platform.
   *
   * Windows 7 has no DWM composition, so the themed frame cannot draw its drop
   * shadow or run the Aero snap animation there; those systems keep the native
   * title bar unless the user explicitly asks for the themed one.
   */
  static auto DefaultUseSystemTitleBar() -> bool;

  /**
   * @brief The current value of appearance/use_system_title_bar, falling back
   * to DefaultUseSystemTitleBar() when the user never touched the setting.
   */
  static auto UseSystemTitleBar() -> bool;

  void ToggleMaximize();

 protected:
  void mousePressEvent(QMouseEvent* event) override;
  void mouseDoubleClickEvent(QMouseEvent* event) override;

 private:
  void RefreshMaximizeIcon();

  QMainWindow* window_;
  QLabel* title_label_;
  QToolButton* maximize_button_;
};

}  // namespace GpgFrontend::UI

#endif  // KJL_UI_WIDGETS_KJL_TITLE_BAR_H_
