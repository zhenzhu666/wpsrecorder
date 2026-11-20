#include "region_selector.h"
#include "recording/compositor.h"
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QScreen>
#include <QtGui/QWindow>
#include <QtWidgets/QDialog>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QRubberBand>
#include <windows.h>

namespace wpsrecorder {
namespace {
class RegionSelector : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(RegionSelector)
public:
    RegionSelector(QWidget* parent, QScreen* screen)
        : QDialog(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint), band_(QRubberBand::Rectangle, this) {
        setWindowOpacity(0.45);
        setCursor(Qt::CrossCursor);
        auto* hint = new QLabel(tr("Drag to choose the capture region. Esc cancels."), this);
        hint->setStyleSheet("background: white; padding: 8px;");
        hint->move(16, 16);
        winId();
        windowHandle()->setScreen(screen);
        setGeometry(screen->geometry());
        setWindowState(Qt::WindowFullScreen);
    }

    QRect selection() const { return selection_; }

protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        start_ = event->pos();
        band_.setGeometry(QRect(start_, QSize()));
        band_.show();
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (event->buttons() & Qt::LeftButton)
            band_.setGeometry(QRect(start_, event->pos()).normalized().intersected(rect()));
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton || !band_.isVisible()) return;
        selection_ = QRect(start_, event->pos()).normalized().intersected(rect());
        if (selection_.width() >= 2 && selection_.height() >= 2) accept();
        else band_.hide();
    }

private:
    QRubberBand band_;
    QPoint start_;
    QRect selection_;
};

struct WindowChoices {
    QStringList labels;
    QList<quintptr> handles;
};

BOOL CALLBACK addWindow(HWND window, LPARAM context) {
    if (!IsWindowVisible(window) || IsIconic(window)) return TRUE;
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    if (process == GetCurrentProcessId() || (GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_TOOLWINDOW))
        return TRUE;
    wchar_t title[1024]{};
    if (!GetWindowTextW(window, title, 1024)) return TRUE;
    auto& choices = *reinterpret_cast<WindowChoices*>(context);
    const auto id = reinterpret_cast<quintptr>(window);
    choices.handles.append(id);
    choices.labels.append(QString("%1 (0x%2)").arg(QString::fromWCharArray(title)).arg(id, 0, 16));
    return TRUE;
}
}

QRect selectPrimaryRegion(QWidget* parent) {
    auto* screen = QGuiApplication::primaryScreen();
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (!screen || !GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &monitor)) return {};
    RegionSelector dialog(parent, screen);
    if (dialog.exec() != QDialog::Accepted) return {};
    return physicalRegion(dialog.selection(), dialog.size(),
                          QSize(monitor.rcMonitor.right - monitor.rcMonitor.left,
                                monitor.rcMonitor.bottom - monitor.rcMonitor.top));
}

quintptr selectCaptureWindow(QWidget* parent) {
    WindowChoices choices;
    EnumWindows(addWindow, reinterpret_cast<LPARAM>(&choices));
    if (choices.labels.isEmpty()) return 0;
    bool accepted = false;
    const auto label = QInputDialog::getItem(parent, QObject::tr("Window recording"),
        QObject::tr("Select a window, then confirm it in the Windows capture picker."),
        choices.labels, 0, false, &accepted);
    return accepted ? choices.handles.value(choices.labels.indexOf(label)) : 0;
}
}
