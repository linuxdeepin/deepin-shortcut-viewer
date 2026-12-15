// SPDX-FileCopyrightText: 2022 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwidget.h"
#include "shortcutview.h"
#include "ddeshellwindow.h"

#include <DPlatformWindowHandle>
#include <DApplication>
#include <DGuiApplicationHelper>
#include <DFontSizeManager>

#include <QGuiApplication>
#include <QProcessEnvironment>
#include <QTimer>
#include <QPainter>
#include <QPalette>
#include <QKeyEvent>
#include <QScreen>

DWIDGET_USE_NAMESPACE

MainWidget::MainWidget(QWidget *parent)
    : DBlurEffectWidget(parent)
{
    initUI();
}

void MainWidget::setJsonData(const QString &data)
{
    qDebug() << "Setting new JSON data for shortcut view - Data: " << data;
    if (m_mainView) {
        m_mainLayout->removeWidget(m_mainView);
        m_mainView->deleteLater();
    }

    m_mainView = new ShortcutView(this);
    m_mainView->setObjectName("MainView");
    m_mainLayout->addWidget(m_mainView);
    m_mainView->setContentMargin(m_contentMargin);
    m_mainView->setData(data);
    adjustSize();
}

void MainWidget::initUI()
{
    if (qApp->platformName() == "wayland") {
        qDebug() << "Setting Wayland-specific window flags";
        setWindowFlags(Qt::WindowStaysOnTopHint | Qt::Dialog);
        setWindowFlag(Qt::FramelessWindowHint);
    } else {
        qDebug() << "Setting X11 window flags";
        setWindowFlags(Qt::WindowStaysOnTopHint | Qt::Popup);
    }

    m_mainLayout = new QVBoxLayout;
    m_mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(m_mainLayout);
    initMargins();
    setBlendMode(DBlurEffectWidget::BehindWindowBlend);
    setBlurRectXRadius(8);
    setBlurRectYRadius(8);

    if (DApplication::isDXcbPlatform()) {
        qDebug() << "Setting DPlatform window handle properties";
        DPlatformWindowHandle handle(this);
        handle.setBorderWidth(2);
        handle.setBorderColor(QColor(255, 255, 255, static_cast<int>(255 * 0.15)));
    }
}

void MainWidget::initMargins()
{

    QLocale systemLocale = QLocale::system();
    bool isNormal { systemLocale.language() == QLocale::Chinese };
    if (isNormal && qApp->devicePixelRatio() > 1.2)
        isNormal = false;
    // 高分屏不减少margin
    QScreen *primaryScreen = QGuiApplication::primaryScreen();
    if (primaryScreen) {
        QSize screenSize = primaryScreen->size();
        if (screenSize.width() > 2000)
            isNormal = true;
        // 竖屏方向使用紧凑边距
        if (screenSize.height() > screenSize.width())
            isNormal = false;
    }
    int margin { CONTENT_MARGINS };
    if (!isNormal)
        margin = 10;

    m_contentMargin = margin;
    setContentsMargins(margin, margin, margin, margin);
}

void MainWidget::mousePressEvent(QMouseEvent *e)
{
    hide();
    DBlurEffectWidget::mousePressEvent(e);
}

void MainWidget::keyReleaseEvent(QKeyEvent *e)
{
    const int key = e->key();
    if (key == Qt::Key_Control || key == Qt::Key_Shift) {
        // An input method (e.g. fcitx5 through zwp_virtual_keyboard_v1) may
        // replay releases for keys that are still physically held when its
        // input context is deactivated by this window taking the keyboard
        // focus. Defer the check by one event loop cycle so the modifier
        // update following the key event is applied, then hide only if the
        // modifier is really gone.
        QTimer::singleShot(0, this, [this, key]() {
            const Qt::KeyboardModifier modifier =
                key == Qt::Key_Control ? Qt::ControlModifier : Qt::ShiftModifier;
            if (QGuiApplication::queryKeyboardModifiers().testFlag(modifier))
                return;

            releaseKeyboard();
            hide();
        });
    }
    DBlurEffectWidget::keyReleaseEvent(e);
}

void MainWidget::focusInEvent(QFocusEvent *e)
{
    grabKeyboard();
    DBlurEffectWidget::focusInEvent(e);
}

void MainWidget::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Escape || e->key() == Qt::Key_Back) {
        qDebug() << "Escape/Back key pressed, hiding window";
        hide();
    }
}

void MainWidget::showEvent(QShowEvent *e)
{
    DBlurEffectWidget::showEvent(e);

    // The viewer is a transient panel; the dock taskbar should not list it.
    // On Treeland the skip-dock-preview bit of the dde shell protocol removes
    // it from the compositor's toplevel lists; elsewhere the call is a no-op.
    ddeshell::setSkipDockPreview(windowHandle(), true);

    setFocus(Qt::MouseFocusReason);
    grabKeyboard();

    QTimer::singleShot(500, this, [this]() {
        if (DApplication::queryKeyboardModifiers() != (Qt::ShiftModifier | Qt::ControlModifier)) {
            qDebug() << "Modifier keys not pressed, hiding window";
            hide();
        }
    });
}

void MainWidget::hideEvent(QHideEvent *e)
{
    DBlurEffectWidget::hideEvent(e);
}

void MainWidget::paintEvent(QPaintEvent *e)
{
    DBlurEffectWidget::paintEvent(e);
}
