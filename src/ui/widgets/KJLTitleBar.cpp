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

#include "KJLTitleBar.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMenuBar>
#include <QMouseEvent>
#include <QOperatingSystemVersion>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

#include "core/function/GlobalSettingStation.h"

namespace GpgFrontend::UI {

namespace {

constexpr int kResizeMargin = 6;

auto CursorForEdges(Qt::Edges edges) -> Qt::CursorShape {
  const bool left = edges.testFlag(Qt::LeftEdge);
  const bool right = edges.testFlag(Qt::RightEdge);
  const bool top = edges.testFlag(Qt::TopEdge);
  const bool bottom = edges.testFlag(Qt::BottomEdge);

  if ((left && top) || (right && bottom)) return Qt::SizeFDiagCursor;
  if ((right && top) || (left && bottom)) return Qt::SizeBDiagCursor;
  if (left || right) return Qt::SizeHorCursor;
  return Qt::SizeVerCursor;
}

/**
 * @brief Restores native edge resizing for the frameless main window.
 *
 * A frameless top level window has no system border left to drag, so this
 * filter watches mouse input inside the window and hands the press over to
 * QWindow::startSystemResize, which keeps the resize loop native (smooth,
 * snapping, no jitter).
 */
class KJLFramelessResizeFilter : public QObject {
 public:
  explicit KJLFramelessResizeFilter(QMainWindow* window)
      : QObject(window), window_(window) {
    qApp->installEventFilter(this);
  }

  auto eventFilter(QObject* watched, QEvent* event) -> bool override {
    if (window_ == nullptr || !window_->isVisible() ||
        window_->isMaximized() || window_->isFullScreen()) {
      return false;
    }

    if (event->type() != QEvent::MouseMove &&
        event->type() != QEvent::MouseButtonPress) {
      return false;
    }

    auto* widget = qobject_cast<QWidget*>(watched);
    if (widget == nullptr || widget->window() != window_) return false;

    auto* mouse_event = static_cast<QMouseEvent*>(event);
    const QPoint pos = widget->mapTo(window_, mouse_event->pos());
    const int width = window_->width();
    const int height = window_->height();

    Qt::Edges edges;
    if (pos.x() <= kResizeMargin) edges |= Qt::LeftEdge;
    if (pos.x() >= width - kResizeMargin) edges |= Qt::RightEdge;
    if (pos.y() <= kResizeMargin) edges |= Qt::TopEdge;
    if (pos.y() >= height - kResizeMargin) edges |= Qt::BottomEdge;

    if (edges == Qt::Edges()) {
      if (cursor_owner_ != nullptr) {
        cursor_owner_->unsetCursor();
        cursor_owner_.clear();
      }
      return false;
    }

    widget->setCursor(CursorForEdges(edges));
    cursor_owner_ = widget;

    if (event->type() == QEvent::MouseButtonPress &&
        mouse_event->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
      if (auto* handle = window_->windowHandle()) {
        handle->startSystemResize(edges);
        return true;
      }
#endif
    }

    return false;
  }

 private:
  QMainWindow* window_;
  QPointer<QWidget> cursor_owner_;
};

}  // namespace

KJLTitleBar::KJLTitleBar(QMainWindow* window) : QWidget(window), window_(window) {
  setObjectName(QStringLiteral("kjlTitleBar"));
  setAttribute(Qt::WA_StyledBackground, true);
  setFixedHeight(40);

  auto* layout = new QHBoxLayout(this);
  layout->setContentsMargins(14, 0, 8, 0);
  layout->setSpacing(9);

  auto* icon_label = new QLabel(this);
  icon_label->setObjectName(QStringLiteral("kjlTitleBarIcon"));
  icon_label->setFixedSize(18, 18);
  QIcon window_icon = window->windowIcon();
  if (window_icon.isNull()) window_icon = QApplication::windowIcon();
  icon_label->setPixmap(window_icon.pixmap(18, 18));
  layout->addWidget(icon_label);

  title_label_ = new QLabel(window->windowTitle(), this);
  title_label_->setObjectName(QStringLiteral("kjlTitleBarTitle"));
  layout->addWidget(title_label_);
  layout->addStretch(1);

  const auto make_button = [this](QStyle::StandardPixmap standard_pixmap,
                                  const QString& object_name,
                                  const QString& tooltip) -> QToolButton* {
    auto* button = new QToolButton(this);
    button->setObjectName(object_name);
    button->setIcon(style()->standardIcon(standard_pixmap));
    button->setIconSize(QSize(16, 16));
    button->setFixedSize(40, 28);
    button->setToolTip(tooltip);
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::ArrowCursor);
    return button;
  };

  auto* minimize_button = make_button(QStyle::SP_TitleBarMinButton,
                                      QStringLiteral("kjlWinButton"),
                                      tr("Minimize"));
  maximize_button_ = make_button(QStyle::SP_TitleBarMaxButton,
                                 QStringLiteral("kjlWinButton"),
                                 tr("Maximize"));
  auto* close_button = make_button(QStyle::SP_TitleBarCloseButton,
                                   QStringLiteral("kjlWinCloseButton"),
                                   tr("Close"));

  layout->addWidget(minimize_button);
  layout->addWidget(maximize_button_);
  layout->addWidget(close_button);

  connect(minimize_button, &QToolButton::clicked, window_,
          &QMainWindow::showMinimized);
  connect(maximize_button_, &QToolButton::clicked, this,
          &KJLTitleBar::ToggleMaximize);
  connect(close_button, &QToolButton::clicked, window_, &QMainWindow::close);

  connect(window_, &QWidget::windowTitleChanged, this,
          [this](const QString& title) { title_label_->setText(title); });
}

auto KJLTitleBar::DefaultUseSystemTitleBar() -> bool {
#ifdef Q_OS_WIN
  const auto windows_7 =
      QOperatingSystemVersion(QOperatingSystemVersion::Windows, 6, 1);
  return QOperatingSystemVersion::current() <= windows_7;
#else
  return false;
#endif
}

auto KJLTitleBar::UseSystemTitleBar() -> bool {
  return GpgFrontend::GetSettings()
      .value("appearance/use_system_title_bar", DefaultUseSystemTitleBar())
      .toBool();
}

void KJLTitleBar::InstallFor(QMainWindow* window) {
  if (window == nullptr) return;

  auto* container = new QWidget(window);
  container->setObjectName(QStringLiteral("kjlMenuContainer"));
  container->setAttribute(Qt::WA_StyledBackground, true);

  auto* layout = new QVBoxLayout(container);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  layout->addWidget(new KJLTitleBar(window));

  if (auto* menu_bar = window->menuBar(); menu_bar != nullptr) {
    menu_bar->setParent(container);
    layout->addWidget(menu_bar);
  }

  window->setWindowFlag(Qt::FramelessWindowHint, true);
  window->setMenuWidget(container);

  new KJLFramelessResizeFilter(window);
}

void KJLTitleBar::ToggleMaximize() {
  if (window_ == nullptr) return;

  if (window_->isMaximized()) {
    window_->showNormal();
  } else {
    window_->showMaximized();
  }
  RefreshMaximizeIcon();
}

void KJLTitleBar::RefreshMaximizeIcon() {
  if (maximize_button_ == nullptr || window_ == nullptr) return;

  const bool maximized = window_->isMaximized();
  maximize_button_->setIcon(style()->standardIcon(
      maximized ? QStyle::SP_TitleBarNormalButton
                : QStyle::SP_TitleBarMaxButton));
  maximize_button_->setToolTip(maximized ? tr("Restore") : tr("Maximize"));
}

void KJLTitleBar::mousePressEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    if (auto* handle = window_ != nullptr ? window_->windowHandle() : nullptr) {
      // Let the window manager drive the move: the window follows the cursor
      // natively, including snap behaviour when dragged to a screen edge.
      handle->startSystemMove();
      event->accept();
      return;
    }
#endif
  }
  QWidget::mousePressEvent(event);
}

void KJLTitleBar::mouseDoubleClickEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton) {
    ToggleMaximize();
    event->accept();
    return;
  }
  QWidget::mouseDoubleClickEvent(event);
}

}  // namespace GpgFrontend::UI
