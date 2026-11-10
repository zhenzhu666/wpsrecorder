#include "cli/control_channel.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QTextStream>
#include <QtCore/QThread>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QCloseEvent>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include <functional>

namespace {
using namespace wpsrecorder;
#ifdef WPSRECORDER_TEST_GUI
constexpr bool synthetic = true;
#else
constexpr bool synthetic = false;
#endif

class MainWindow : public QWidget {
public:
    MainWindow(QString smoke, const QString& initialOutput)
        : smoke_(std::move(smoke)),
          recorder_(QCoreApplication::applicationDirPath() +
                    (synthetic ? "/cli_test_driver.exe" : "/wpsrecorder_cli.exe")) {
        setWindowTitle(tr("wpsrecorder"));
        resize(480, 200);
        auto* layout = new QVBoxLayout(this);
        auto* form = new QFormLayout;
        auto* path = new QHBoxLayout;
        path->addWidget(&output_);
        auto* browse = new QPushButton(tr("Browse..."), this);
        path->addWidget(browse);
        form->addRow(tr("MP4 output"), path);
        audio_.addItem(tr("No audio"), "none");
        audio_.addItem(tr("Microphone"), "mic");
        audio_.addItem(tr("System audio"), "system");
        audio_.addItem(tr("Mix"), "mix");
        countdown_.addItems({"0", "3", "5"});
        form->addRow(tr("Audio"), &audio_);
        form->addRow(tr("Countdown (s)"), &countdown_);
        layout->addLayout(form);
        layout->addWidget(&state_);
        auto* buttons = new QHBoxLayout;
        for (auto* button : {&start_, &pause_, &stop_, &locate_}) buttons->addWidget(button);
        layout->addLayout(buttons);
        output_.setText(initialOutput);
        if (!smoke_.isEmpty()) audio_.setCurrentIndex(3);
        connect(browse, &QPushButton::clicked, this, [this] {
            const QString path = QFileDialog::getSaveFileName(this, tr("MP4 output"), output_.text(), tr("MP4 (*.mp4)"));
            if (!path.isEmpty()) output_.setText(path);
        });
        connect(&start_, &QPushButton::clicked, this, [this] { start(); });
        connect(&pause_, &QPushButton::clicked, this, [this] {
            const bool resume = view_["paused"].toBool();
            submit([resume] { return requestWorker(resume ? "resume" : "pause"); },
                   [this](const QJsonObject& reply) { showErrorOrRefresh(reply); });
        });
        connect(&stop_, &QPushButton::clicked, this, [this] { stop(false); });
        connect(&locate_, &QPushButton::clicked, this, [this] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(lastOutput_).absolutePath()));
        });
        connect(&poll_, &QTimer::timeout, this, [this] { refresh(); });
        poll_.start(350);
        showView();
        if (smoke_.isEmpty()) refresh();
        else QTimer::singleShot(0, &start_, &QPushButton::click);
    }

protected:
    void closeEvent(QCloseEvent* event) override {
        if (busy_) {
            event->ignore();
            return;
        }
        if (!recording()) {
            event->accept();
            return;
        }
        if (closeApproved_) {
            event->accept();
            return;
        }
        event->ignore();
        const bool wasPolling = poll_.isActive();
        poll_.stop();
        QMessageBox dialog(QMessageBox::Question, tr("Recording is active"), tr("What should happen to the recording?"),
                           QMessageBox::NoButton, this);
        auto* stopButton = dialog.addButton(tr("Stop and exit"), QMessageBox::AcceptRole);
        auto* keepButton = dialog.addButton(tr("Keep recording and exit"), QMessageBox::DestructiveRole);
        auto* cancel = dialog.addButton(QMessageBox::Cancel);
        dialog.setDefaultButton(cancel);
        if (smoke_ == "keep") QTimer::singleShot(0, keepButton, &QPushButton::click);
        dialog.exec();
        if (dialog.clickedButton() == keepButton) {
            event->accept();
        } else if (dialog.clickedButton() == stopButton) {
            stop(true);
        } else if (wasPolling) {
            poll_.start();
        }
    }

private:
    using Request = std::function<QJsonObject()>;
    using Completion = std::function<void(const QJsonObject&)>;

    void submit(Request request, Completion complete) {
        if (busy_) return;
        busy_ = true;
        auto* thread = QThread::create([this, request = std::move(request), complete = std::move(complete)] {
            const auto result = request();
            QMetaObject::invokeMethod(this, [this, result, complete] {
                busy_ = false;
                complete(result);
            }, Qt::QueuedConnection);
        });
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);
        thread->start();
    }

    bool recording() const { return view_["state"] == "recording"; }

    void showView() {
        start_.setEnabled(!recording());
        pause_.setEnabled(recording());
        pause_.setText(view_["paused"].toBool() ? tr("Resume") : tr("Pause"));
        stop_.setEnabled(recording());
        locate_.setEnabled(!recording() && QFileInfo::exists(lastOutput_));
        state_.setText(recording()
            ? tr("%1  %2 s").arg(view_["paused"].toBool() ? tr("Paused") : tr("Recording"))
                .arg(view_["duration_sec"].toDouble(), 0, 'f', 1)
            : tr("Idle"));
    }

    void showErrorOrRefresh(const QJsonObject& reply) {
        if (reply.contains("error")) {
            state_.setText(reply["error"].toString());
            if (!smoke_.isEmpty()) {
                QTextStream(stderr) << reply["error"].toString() << Qt::endl;
                QCoreApplication::exit(1);
            }
        } else {
            refresh();
        }
    }

    void refresh() {
        submit([] { return requestWorker("view"); }, [this](const QJsonObject& reply) {
            if (reply.contains("error")) {
                showErrorOrRefresh(reply);
                return;
            }
            view_ = reply;
            if (recording()) lastOutput_ = reply["output"].toString();
            showView();
            if (!smoke_.isEmpty() && recording() && !smokeReady_) {
                smokeReady_ = true;
                QTextStream(stdout) << "gui_ready" << Qt::endl;
                if (smoke_ == "keep") QTimer::singleShot(0, this, &QWidget::close);
                if (smoke_ == "stop") QTimer::singleShot(180, &stop_, &QPushButton::click);
            }
        });
    }

    void start() {
        if (busy_ || recording()) return;
        if (output_.text().trimmed().isEmpty()) {
            state_.setText(tr("Choose an MP4 output path"));
            return;
        }
        QStringList args{"--start", "--output", QDir::current().absoluteFilePath(output_.text()),
                         "--audio", audio_.currentData().toString(), "--countdown", countdown_.currentText()};
        if (synthetic) args << "--res" << "320x240" << "--fps" << "15";
        else args << "--pick-display";
        state_.setText(tr("Starting recording..."));
        const auto recorder = recorder_;
        submit([args, recorder] { return launchWorker(args, recorder); },
               [this](const QJsonObject& reply) { showErrorOrRefresh(reply); });
    }

    void stop(bool closeAfter) {
        submit([] { return requestWorker("stop"); }, [this, closeAfter](const QJsonObject& reply) {
            if (reply.contains("error")) {
                poll_.start();
                showErrorOrRefresh(reply);
                return;
            }
            if (reply.contains("output")) lastOutput_ = reply["output"].toString();
            view_ = {};
            showView();
            if (smoke_ == "stop") {
                if (locate_.isEnabled()) QTextStream(stdout) << "gui_output_ready" << Qt::endl;
                QCoreApplication::exit(locate_.isEnabled() ? 0 : 1);
            }
            if (closeAfter) {
                closeApproved_ = true;
                close();
            }
        });
    }

    QLineEdit output_;
    QComboBox audio_;
    QComboBox countdown_;
    QLabel state_;
    QPushButton start_{tr("Start")};
    QPushButton pause_{tr("Pause")};
    QPushButton stop_{tr("Stop")};
    QPushButton locate_{tr("Show output folder")};
    QTimer poll_;
    QJsonObject view_;
    const QString smoke_;
    const QString recorder_;
    QString lastOutput_;
    bool busy_ = false;
    bool smokeReady_ = false;
    bool closeApproved_ = false;
};
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setApplicationName(synthetic ? "wpsrecorder-phase3-test" : "wpsrecorder");
    const auto args = app.arguments();
    const bool smoke = synthetic && args.size() == 4 && args[1] == "--smoke";
    MainWindow window(smoke ? args[2] : QString(), smoke ? args[3] : QString());
    window.show();
    return app.exec();
}
