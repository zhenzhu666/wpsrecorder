#include "cli/control_channel.h"
#include "gui/region_selector.h"
#include "gui/editor_widget.h"
#include "gui/gui_text.h"
#include "recording/options.h"
#include "support/settings.h"
#include "support/output_file.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QProcess>
#include <QtCore/QStandardPaths>
#include <QtCore/QUuid>
#include <QtCore/QTextStream>
#include <QtCore/QThread>
#include <QtCore/QTimer>
#include <QtCore/QTranslator>
#include <QtCore/QUrl>
#include <QtGui/QCloseEvent>
#ifdef WPSRECORDER_TEST_GUI
#include <QtCore/QElapsedTimer>
#include <QtCore/QRegularExpression>
#include <QtGui/QMouseEvent>
#endif
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include <algorithm>
#include <functional>
#include <memory>

namespace {
using namespace wpsrecorder;
#ifdef WPSRECORDER_TEST_GUI
constexpr bool synthetic = true;
#else
constexpr bool synthetic = false;
#endif

class MainWindow : public QWidget {
    Q_DECLARE_TR_FUNCTIONS(MainWindow)
public:
    MainWindow(QString smoke, const QString& initialOutput, const QString& fixtureSettings = {})
        : smoke_(std::move(smoke)),
          recorder_(QCoreApplication::applicationDirPath() +
                    (synthetic ? "/cli_test_driver.exe" : "/wpsrecorder_cli.exe")),
          settingsFile_(fixtureSettings.isEmpty() ? settingsPath() : fixtureSettings) {
        setWindowTitle(tr("wpsrecorder"));
        resize(480, 200);
        auto* layout = new QVBoxLayout(this);
        auto* form = new QFormLayout;
        auto* path = new QHBoxLayout;
        path->addWidget(&output_);
        auto* browse = new QPushButton(tr("Browse..."), this);
#ifdef WPSRECORDER_TEST_GUI
        browse->setObjectName("browseVideoOutput");
#endif
        path->addWidget(browse);
        form->addRow(tr("Video output"), path);
        auto* directory = new QHBoxLayout;
        directory->addWidget(&directory_);
        auto* chooseDirectory = new QPushButton(tr("Browse..."), this);
        directory->addWidget(chooseDirectory);
        form->addRow(tr("Default output folder"), directory);
        auto* resolution = new QHBoxLayout;
        width_.setRange(2, 7680);
        width_.setSingleStep(2);
        height_.setRange(2, 4320);
        height_.setSingleStep(2);
        resolution->addWidget(&width_);
        resolution->addWidget(new QLabel("×", this));
        resolution->addWidget(&height_);
        form->addRow(tr("Resolution"), resolution);
        fps_.setRange(1, 120);
        form->addRow(tr("FPS"), &fps_);
        bitrate_.setObjectName("videoBitrate");
        bitrate_.setRange(0, maxVideoBitrateKbps);
        bitrate_.setSpecialValueText(tr("Automatic"));
        bitrate_.setToolTip(tr("Set 0 for automatic bitrate. The actual bitrate depends on the video content."));
        form->addRow(tr("Video bitrate (kbps)"), &bitrate_);
        target_.addItem(tr("Primary display"), "display");
        target_.addItem(tr("Window"), "window");
        target_.addItem(tr("Region on primary display"), "region");
        form->addRow(tr("Capture range"), &target_);
        audio_.addItem(tr("No audio"), "none");
        audio_.addItem(tr("Microphone"), "mic");
        audio_.addItem(tr("System audio"), "system");
        audio_.addItem(tr("Mix"), "mix");
        countdown_.addItems({"0", "3", "5"});
        form->addRow(tr("Audio"), &audio_);
        form->addRow(tr("Countdown (s)"), &countdown_);
        form->addRow(tr("Microphone level"), &micLevel_);
        form->addRow(tr("System audio level"), &systemLevel_);
        layout->addLayout(form);
        layout->addWidget(&state_);
        message_.setWordWrap(true);
        message_.setTextFormat(Qt::PlainText);
        layout->addWidget(&message_);
        auto* buttons = new QHBoxLayout;
        for (auto* button : {&start_, &pause_, &stop_, &locate_}) buttons->addWidget(button);
        layout->addLayout(buttons);
        auto* extra = new QHBoxLayout;
        extra->addWidget(&screenshot_);
        extra->addWidget(&media_);
        extra->addWidget(&save_);
        layout->addLayout(extra);
        const auto settings = synthetic && fixtureSettings.isEmpty() ? RecorderSettings{} : loadSettings(settingsFile_);
        directory_.setText(settings.outputDirectory);
        width_.setValue(settings.resolution.width());
        height_.setValue(settings.resolution.height());
        fps_.setValue(settings.fps);
        bitrate_.setValue(settings.bitrateKbps);
        audio_.setCurrentIndex(audio_.findData(settings.audio));
        countdown_.setCurrentText(QString::number(settings.countdown));
        output_.setText(initialOutput);
        if (!smoke_.isEmpty()) audio_.setCurrentIndex(3);
        connect(chooseDirectory, &QPushButton::clicked, this, [this] {
            const auto path = QFileDialog::getExistingDirectory(this, tr("Default output folder"), directory_.text(),
                QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog);
            if (!path.isEmpty()) directory_.setText(path);
        });
        connect(&save_, &QPushButton::clicked, this, [this] {
            if (width_.value() % 2 || height_.value() % 2) {
                message_.setText(tr("Resolution must have even dimensions"));
                return;
            }
            const auto directory = directory_.text().trimmed();
            if (!directory.isEmpty()) {
                if (const auto error = validateOutputDirectory(directory); !error.isEmpty()) {
                    showDiagnostic(message_, error);
                    return;
                }
            }
            const RecorderSettings settings{
                directory.isEmpty() ? QString() : QDir(directory).absolutePath(),
                QSize(width_.value(), height_.value()), fps_.value(),
                audio_.currentData().toString(), countdown_.currentText().toInt(), bitrate_.value()};
            const auto error = saveSettings(settingsFile_, settings);
            showDiagnostic(message_, error, tr("Settings saved"));
        });
        connect(&screenshot_, &QPushButton::clicked, this, [this] { screenshot(); });
        connect(&media_, &QPushButton::clicked, this, [this] {
            if (!busy_ && !recording())
                showMediaEditor(this, QFileInfo::exists(lastOutput_) ? lastOutput_ : QString());
        });
        connect(browse, &QPushButton::clicked, this, [this] {
            const auto path = chooseVideoOutput(output_.text().trimmed(), tr("Video output"));
            if (!path.isEmpty()) {
                output_.setText(path);
                showDiagnostic(message_, validateOutputPath(path));
            }
        });
        connect(&start_, &QPushButton::clicked, this, [this] { start(); });
        connect(&pause_, &QPushButton::clicked, this, [this] {
            const bool resume = view_["paused"].toBool();
            submit([resume] { return requestWorker(resume ? "resume" : "pause"); },
                   [this](const QJsonObject& reply) { showErrorOrRefresh(reply); });
        });
        connect(&stop_, &QPushButton::clicked, this, [this] {
            if (startupCancel_) {
                *startupCancel_ = true;
                stop_.setEnabled(false);
                return;
            }
            stop(false);
        });
        connect(&locate_, &QPushButton::clicked, this, [this] {
            showSavedFolder(this, lastOutput_);
        });
        connect(&poll_, &QTimer::timeout, this, [this] { refresh(); });
        showView();
        if (fixtureSettings.isEmpty()) {
            poll_.start(350);
            if (smoke_.isEmpty()) refresh();
            else QTimer::singleShot(0, &start_, &QPushButton::click);
        }
    }

#ifdef WPSRECORDER_TEST_GUI
    int verifyChinese() {
        const auto labels = findChildren<QLabel*>();
        const bool labeled = std::any_of(labels.cbegin(), labels.cend(),
                                        [](const QLabel* label) { return label->text() == "视频保存路径"; });
        const auto* bitrate = findChild<QSpinBox*>("videoBitrate");
        const bool bitrateLabeled = std::any_of(labels.cbegin(), labels.cend(),
            [](const QLabel* label) { return label->text() == "视频码率（kbps）"; });
        QFileDialog dialog;
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        if (!labeled || !bitrateLabeled || !bitrate || bitrate->value() != 0 || bitrate->text() != "自动" ||
            start_.text() != "开始录制" || state_.text() != "空闲" ||
            target_.itemText(2) != "主屏幕区域" || media_.text() != "回放与剪辑" ||
            !dialog.labelText(QFileDialog::FileName).contains("文件名")) {
            QTextStream(stderr) << "Simplified Chinese GUI or Qt dialog translation is missing" << Qt::endl;
            return 1;
        }
        start_.click();
        const auto sample = localizedError("Cannot create files in D:/ (Windows error 5). Use Browse to choose a writable folder.");
        return message_.text() == "请选择视频保存路径，或设置默认保存目录。" &&
               sample.contains("Windows 错误 5") && sample.contains("D:/") ? 0 : 1;
    }

    void verifyCountdown(int seconds, const QString& output, bool cancelFirst) {
        countdown_.setCurrentText(QString::number(seconds));
        auto* monitor = new QTimer(this);
        QElapsedTimer elapsed;
        elapsed.start();
        connect(monitor, &QTimer::timeout, this,
            [this, monitor, elapsed, output, seconds, next = seconds, waiting = false,
             cancelFirst, cancelSent = false]() mutable {
                if (state_.text() == "Waiting for Windows authorization...") waiting = true;
                const auto match = QRegularExpression("^Recording starts in ([1-5]) s$").match(state_.text());
                if (cancelFirst) {
                    if (match.hasMatch() && !cancelSent && stop_.isEnabled() && stop_.text() == "Cancel countdown") {
                        cancelSent = true;
                        stop_.click();
                    }
                    if (cancelSent && message_.text() == "Recording startup canceled" && start_.isEnabled()) {
                        if (QFileInfo::exists(output) || QFileInfo::exists(partialOutputPath(output))) {
                            QCoreApplication::exit(1);
                            return;
                        }
                        cancelFirst = false;
                        waiting = false;
                        elapsed.restart();
                        QTextStream(stdout) << "canceled" << Qt::endl;
                        start_.click();
                    } else if (recording()) {
                        QCoreApplication::exit(1);
                    }
                    return;
                }
                if (match.hasMatch()) {
                    if (!waiting) {
                        QTextStream(stderr) << "Countdown shown before authorization" << Qt::endl;
                        QCoreApplication::exit(1);
                        return;
                    }
                    const int visible = match.captured(1).toInt();
                    if (visible == next) {
                        QTextStream(stdout) << visible << Qt::endl;
                        --next;
                    } else if (visible != next + 1) {
                        QCoreApplication::exit(1);
                    }
                    if (QFileInfo::exists(output) || QFileInfo::exists(partialOutputPath(output)))
                        QCoreApplication::exit(1);
                }
                if (!recording()) return;
                monitor->stop();
                if (!waiting || next || elapsed.elapsed() < seconds * 1000) {
                    QTextStream(stderr) << "Missing visible countdown or recording started early" << Qt::endl;
                    QCoreApplication::exit(1);
                    return;
                }
                QTextStream(stdout) << "recording " << elapsed.elapsed() << Qt::endl;
                stop(true);
            });
        monitor->start(20);
        QTimer::singleShot(0, &start_, &QPushButton::click);
    }

    void verifyStartRejected(const QString& reason) {
        countdown_.setCurrentText("3");
        auto* monitor = new QTimer(this);
        connect(monitor, &QTimer::timeout, this, [this, reason, waiting = false]() mutable {
            if (auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget())) {
                dialog->reject();
                return;
            }
            if (state_.text() == "Waiting for Windows authorization...") waiting = true;
            if (state_.text().startsWith("Recording starts in") || recording()) {
                QCoreApplication::exit(1);
                return;
            }
            if (message_.text().contains(reason) && start_.isEnabled() && state_.text() == "Idle") {
                QTextStream(stdout) << (waiting ? "rejected after authorization opened" : "rejected before authorization") << Qt::endl;
                QCoreApplication::exit(0);
            }
        });
        monitor->start(20);
        QTimer::singleShot(0, &start_, &QPushButton::click);
    }

    int verifyBrowse(const QString& output) {
        bool usesQtDialog = false;
        bool startsInDefaultFolder = false;
        directory_.setText(QFileInfo(output).absolutePath());
        const auto invalid = QFileInfo(output).absoluteDir().filePath("missing/output.mp4");
        output_.setText(invalid);
        const auto choose = [&](QPushButton* button, bool cancel) {
            usesQtDialog = startsInDefaultFolder = false;
            QTimer::singleShot(0, this, [&, cancel] {
                auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
                if (!dialog) return;
                usesQtDialog = dialog->testOption(QFileDialog::DontUseNativeDialog);
                startsInDefaultFolder = dialog->directory().absolutePath() == directory_.text() &&
                                        dialog->selectedFiles().value(0) == QDir(directory_.text()).filePath("output.mp4");
                if (cancel) {
                    dialog->reject();
                } else {
                    dialog->selectFile(output);
                    static_cast<QDialog*>(dialog)->accept();
                }
            });
            button->click();
            if (!usesQtDialog) QCoreApplication::processEvents();
        };
        auto* browse = findChild<QPushButton*>("browseVideoOutput");
        choose(browse, false);
        const auto expected = output + ".mp4";
        if (!usesQtDialog || !startsInDefaultFolder || QDir::cleanPath(output_.text()) != expected || QFileInfo::exists(expected)) {
            QTextStream(stderr) << "Browse failed: explicit Qt dialog=" << usesQtDialog
                                << ", writable default folder and filename selected=" << startsInDefaultFolder
                                << ", output path matches=" << (QDir::cleanPath(output_.text()) == expected)
                                << ", file already created=" << QFileInfo::exists(expected) << Qt::endl;
            return 1;
        }
        choose(browse, true);
        if (!usesQtDialog || QDir::cleanPath(output_.text()) != expected) return 1;
        const auto folder = directory_.text();
        const QDir captureFolder(QDir(folder).filePath("capture"));
        if (!QDir().mkpath(captureFolder.absolutePath())) return 1;
        output_.setText(captureFolder.filePath("recording.mp4"));
        directory_.setText(QDir(folder).filePath("missing"));
        bool screenshotDefaultsToWritableFolder = false;
        QTimer::singleShot(0, this, [&] {
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            screenshotDefaultsToWritableFolder =
                dialog->selectedFiles().value(0) == captureFolder.filePath("screenshot.png");
            dialog->reject();
        });
        screenshot_.click();
        if (!screenshotDefaultsToWritableFolder) {
            QTextStream(stderr) << "Screenshot must suggest a writable folder and preserve the PNG filename" << Qt::endl;
            return 1;
        }
        directory_.setText(folder);
        output_.setText(invalid);
        choose(&start_, true);
        if (!usesQtDialog || !startsInDefaultFolder || output_.text() != invalid || !start_.isEnabled() ||
            state_.text() != "Idle" || QFileInfo::exists(expected)) {
            QTextStream(stderr) << "Start must open Save As, preserve the filename, and stay idle on cancel" << Qt::endl;
            return 1;
        }
        choose(&start_, false);
        if (!usesQtDialog || !startsInDefaultFolder || QDir::cleanPath(output_.text()) != expected ||
            state_.text() != "Waiting for Windows authorization..." || QFileInfo::exists(expected)) {
            QTextStream(stderr) << "Confirming a writable output must continue Start before creating any file" << Qt::endl;
            return 1;
        }
        QTimer monitor;
        connect(&monitor, &QTimer::timeout, this, [&] {
            if (state_.text() != "Idle") return;
            const bool canceled = message_.text().contains("Display selection canceled");
            QCoreApplication::exit(canceled && !QFileInfo::exists(expected) &&
                                   !QFileInfo::exists(partialOutputPath(expected)) ? 0 : 1);
        });
        monitor.start(20);
        return QApplication::exec();
    }

    int verifySettings(bool write) {
        const auto expectedDirectory = QFileInfo(settingsFile_).absolutePath();
        auto* bitrate = findChild<QSpinBox*>("videoBitrate");
        if (!bitrate || (write && bitrate->value() != 0)) return 1;
        if (write) {
            directory_.setText(expectedDirectory);
            width_.setValue(1280);
            height_.setValue(720);
            fps_.setValue(24);
            bitrate->setValue(2500);
            audio_.setCurrentIndex(audio_.findData("system"));
            countdown_.setCurrentText("5");
            save_.click();
            if (message_.text() != tr("Settings saved")) return 1;
        }
        return directory_.text() == expectedDirectory && width_.value() == 1280 &&
               height_.value() == 720 && fps_.value() == 24 && audio_.currentData() == "system" &&
               countdown_.currentText() == "5" && bitrate->value() == 2500 ? 0 : 1;
    }
#endif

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
        pause_.setEnabled(recording() && !view_["targetMinimized"].toBool());
        target_.setEnabled(!recording());
        media_.setEnabled(!recording());
        pause_.setText(view_["paused"].toBool() ? tr("Resume") : tr("Pause"));
        stop_.setText(tr("Stop"));
        stop_.setEnabled(recording());
        locate_.setEnabled(!recording() && QFileInfo::exists(lastOutput_));
        state_.setText(recording()
            ? tr("%1  %2 s").arg(view_["paused"].toBool() ? tr("Paused") : tr("Recording"))
                .arg(view_["duration_sec"].toDouble(), 0, 'f', 1)
            : tr("Idle"));
        if (view_["targetMinimized"].toBool())
            state_.setText(tr("Capture window minimized. Restore it, then click Resume."));
        const auto levels = view_["audio_levels"].toObject();
        const auto showLevel = [&](QProgressBar& bar, const char* channel) {
            const auto level = levels[channel];
            bar.setValue(qRound(100 * level.toDouble()));
            if (!recording()) bar.setFormat(tr("Idle"));
            else if (level.isNull() || level.isUndefined()) bar.setFormat(tr("Off"));
            else if (view_["paused"].toBool()) bar.setFormat(tr("Paused"));
            else bar.setFormat(bar.value() ? QStringLiteral("%p%") : tr("No signal"));
        };
        showLevel(micLevel_, "mic");
        showLevel(systemLevel_, "system");
    }

    void showErrorOrRefresh(const QJsonObject& reply) {
        if (reply.contains("error")) {
            showDiagnostic(message_, reply["error"].toString());
            if (!smoke_.isEmpty()) {
                QTextStream(stderr) << reply["error"].toString() << Qt::endl;
                QCoreApplication::exit(1);
            }
        } else {
            refresh();
        }
    }

    void refresh() {
        if (QApplication::activeModalWidget()) return;
        submit([] { return requestWorker("view"); }, [this](const QJsonObject& reply) {
            if (reply.contains("error")) {
                showErrorOrRefresh(reply);
                return;
            }
            view_ = reply;
            if (recording()) {
                activeOutput_ = reply["output"].toString();
            } else if (!activeOutput_.isEmpty()) {
                const auto partial = partialOutputPath(activeOutput_);
                if (QFileInfo::exists(activeOutput_) && !QFileInfo::exists(partial)) {
                    lastOutput_ = activeOutput_;
                } else {
                    const bool retained = QFileInfo(partial).isFile();
                    message_.setText(retained ? tr("Recording ended without a final file. Partial: %1").arg(partial)
                                              : tr("Recording ended without a final file."));
                    if (smoke_ == "failure") {
                        if (retained) QTextStream(stdout) << "gui_partial_retained" << Qt::endl;
                        QCoreApplication::exit(retained ? 0 : 1);
                    }
                }
                activeOutput_.clear();
            }
            showView();
            if (!smoke_.isEmpty() && recording() && !smokeReady_) {
                smokeReady_ = true;
                QTextStream(stdout) << "gui_ready" << Qt::endl;
                if (smoke_ == "keep") QTimer::singleShot(0, this, &QWidget::close);
                if (smoke_ == "stop") QTimer::singleShot(180, &stop_, &QPushButton::click);
            }
        });
    }

    bool appendTarget(QStringList& args) {
        if (synthetic) return true;
        const auto target = target_.currentData().toString();
        if (target == "window") {
            const auto id = selectCaptureWindow(this);
            if (!id) return false;
            args << "--window" << QString::number(id);
        } else if (target == "region") {
            const auto region = selectPrimaryRegion(this);
            if (region.isEmpty()) return false;
            args << "--region" << QString("%1,%2,%3,%4")
                .arg(region.x()).arg(region.y()).arg(region.width()).arg(region.height());
        }
        args << "--pick-target";
        return true;
    }

    void screenshot() {
        if (busy_) return;
        auto path = QFileDialog::getSaveFileName(this, tr("Save screenshot"),
            writableSaveHint(QDir(directory_.text().trimmed()).filePath("screenshot.png")), tr("PNG image (*.png)"), nullptr,
            QFileDialog::DontUseNativeDialog | QFileDialog::DontConfirmOverwrite);
        if (path.isEmpty()) return;
        if (QFileInfo(path).suffix().isEmpty()) path += ".png";
        const auto output = QDir::current().absoluteFilePath(path);
        if (const auto error = validateOutputPath(output); !error.isEmpty()) {
            showDiagnostic(message_, error);
            return;
        }
        const Completion complete = [this](const QJsonObject& reply) {
            showDiagnostic(message_, reply["error"].toString(), tr("Screenshot saved"));
        };
        if (recording()) {
            const auto command = "shot " + output.toUtf8().toBase64();
            submit([command] { return requestWorker(command); }, complete);
        } else {
            QStringList args{"--snapshot", "--output", output};
            if (!appendTarget(args)) return;
            const auto recorder = recorder_;
            submit([args, recorder] {
                QProcess process;
                process.start(recorder, args);
                if (!process.waitForStarted()) return QJsonObject{{"error", process.errorString()}};
                if (!process.waitForFinished(100000)) {
                    process.kill();
                    process.waitForFinished();
                    return QJsonObject{{"error", "Screenshot timed out"}};
                }
                if (process.exitStatus() == QProcess::CrashExit || process.exitCode())
                    return QJsonObject{{"error", QString::fromUtf8(process.readAllStandardError()).trimmed()}};
                return QJsonObject{{"ok", true}};
            }, complete);
        }
    }

    QString writableSaveHint(const QString& path) {
        const QFileInfo current(path);
        if (!path.isEmpty() && validateOutputDirectory(current.absolutePath()).isEmpty()) return path;
        const QFileInfo video(activeOutput_.isEmpty() ? output_.text().trimmed() : activeOutput_);
        const QStringList folders{directory_.text().trimmed(), video.absolutePath(),
            QStandardPaths::writableLocation(QStandardPaths::MoviesLocation), QDir::homePath(), QDir::currentPath()};
        for (const auto& folder : folders) {
            if (folder.isEmpty() || !validateOutputDirectory(folder).isEmpty()) continue;
            return QDir(folder).filePath(current.fileName());
        }
        return current.fileName();
    }

    QString chooseVideoOutput(const QString& initial, const QString& title) {
        QString selected;
        // The recorder creates the file later. Keep Windows Shell save checks out of path selection.
        auto path = QFileDialog::getSaveFileName(this, title, writableSaveHint(initial),
            tr("MP4 (*.mp4);;MOV (*.mov);;AVI (*.avi);;FLV (*.flv)"), &selected,
            QFileDialog::DontUseNativeDialog | QFileDialog::DontConfirmOverwrite);
        if (!path.isEmpty() && QFileInfo(path).suffix().isEmpty())
            path += selected.section("*", -1).section(')', 0, 0);
        return path;
    }

    void start() {
        if (busy_ || recording()) return;
        QString path = output_.text().trimmed();
        if (path.isEmpty() && !directory_.text().trimmed().isEmpty())
            path = QDir(directory_.text()).filePath("recording-" + QUuid::createUuid().toString(QUuid::Id128) + ".mp4");
        if (path.isEmpty()) {
            message_.setText(tr("Choose a video output path or set the default folder"));
            return;
        }
        auto output = QDir::current().absoluteFilePath(path);
        if (const auto error = validateOutputDirectory(QFileInfo(output).absolutePath()); !error.isEmpty()) {
            showDiagnostic(message_, error);
            output = chooseVideoOutput(output, tr("Choose a writable folder for this video"));
            if (output.isEmpty()) return;
            output_.setText(output);
        }
        RecordingOptions options;
        options.output = output;
        options.container = QFileInfo(output).suffix().toLower();
        options.width = synthetic ? 320 : width_.value();
        options.height = synthetic ? 240 : height_.value();
        options.fps = synthetic ? 15 : fps_.value();
        if (bitrate_.value() > 0) options.bitrateKbps = bitrate_.value();
        options.audio = audio_.currentData().toString();
        options.countdownSeconds = countdown_.currentText().toInt();
        if (const auto error = validateOptions(options); !error.isEmpty()) {
            showDiagnostic(message_, error);
            return;
        }
        QStringList args{"--start", "--output", output, "--audio", options.audio,
                         "--res", QString("%1x%2").arg(options.width).arg(options.height),
                         "--fps", QString::number(options.fps),
                         "--countdown", QString::number(options.countdownSeconds)};
        if (options.bitrateKbps) args << "--bitrate" << QString::number(bitrate_.value());
        if (!appendTarget(args)) return;
        if (synthetic) args << "--pick-target";
        showDiagnostic(message_, {});
        start_.setEnabled(false);
        state_.setText(tr("Waiting for Windows authorization..."));
        const auto recorder = recorder_;
        const auto cancel = std::make_shared<std::atomic_bool>(false);
        startupCancel_ = cancel;
        submit([this, args, recorder, cancel] {
            return launchWorker(args, recorder, [this, cancel](int remaining) {
                QMetaObject::invokeMethod(this, [this, cancel, remaining] {
                    if (*cancel) return;
                    state_.setText(remaining ? tr("Recording starts in %1 s").arg(remaining)
                                             : tr("Starting recording..."));
                    stop_.setText(remaining ? tr("Cancel countdown") : tr("Stop"));
                    stop_.setEnabled(remaining > 0);
                }, Qt::QueuedConnection);
            }, cancel.get());
        },
               [this, output](const QJsonObject& reply) {
                   startupCancel_.reset();
                   stop_.setEnabled(false);
                   stop_.setText(tr("Stop"));
                   if (reply["ready"].toBool()) activeOutput_ = output;
                   else showView();
                   showErrorOrRefresh(reply);
               });
    }

    void stop(bool closeAfter) {
        if (busy_) return;
        showDiagnostic(message_, {});
        state_.setText(tr("Saving recording..."));
        submit([] { return requestWorker("stop"); }, [this, closeAfter](const QJsonObject& reply) {
            activeOutput_.clear();
            if (reply.contains("error")) {
                poll_.start();
                showErrorOrRefresh(reply);
                return;
            }
            if (reply.contains("output")) {
                lastOutput_ = reply["output"].toString();
                message_.setText(tr("Recording saved"));
            }
            view_ = {};
            showView();
            if (smoke_ == "stop") {
                const bool saved = locate_.isEnabled() && message_.text() == tr("Recording saved");
                if (saved) QTextStream(stdout) << "gui_output_ready" << Qt::endl;
                QCoreApplication::exit(saved ? 0 : 1);
            }
            if (closeAfter) {
                closeApproved_ = true;
                close();
            }
        });
    }

    QLineEdit output_;
    QLineEdit directory_;
    QSpinBox width_, height_, fps_, bitrate_;
    QComboBox target_;
    QComboBox audio_;
    QComboBox countdown_;
    QProgressBar micLevel_, systemLevel_;
    QLabel state_;
    QLabel message_;
    QPushButton screenshot_{tr("Screenshot")};
    QPushButton save_{tr("Save settings")};
    QPushButton media_{tr("Playback and editing")};
    QPushButton start_{tr("Start")};
    QPushButton pause_{tr("Pause")};
    QPushButton stop_{tr("Stop")};
    QPushButton locate_{tr("Show output folder")};
    QTimer poll_;
    QJsonObject view_;
    const QString smoke_;
    const QString recorder_;
    const QString settingsFile_;
    QString lastOutput_;
    QString activeOutput_;
    std::shared_ptr<std::atomic_bool> startupCancel_;
    bool busy_ = false;
    bool smokeReady_ = false;
    bool closeApproved_ = false;
};
}

#ifdef WPSRECORDER_TEST_GUI
static int regionSmoke() {
    QTimer::singleShot(0, [] {
        auto* dialog = QApplication::activeModalWidget();
        if (!dialog) return;
        const QPoint start(dialog->width() / 4, dialog->height() / 4);
        const QPoint end(dialog->width() / 2, dialog->height() / 2);
        QMouseEvent press(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent move(QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(dialog, &press);
        QApplication::sendEvent(dialog, &move);
        QApplication::sendEvent(dialog, &release);
    });
    const auto region = wpsrecorder::selectPrimaryRegion(nullptr);
    return region.isValid() && region.x() > 0 && region.y() > 0 &&
           qAbs(region.x() - region.width()) <= 5 && qAbs(region.y() - region.height()) <= 5 ? 0 : 1;
}

static int editorSmoke(const QString& source, const QString& output) {
    bool clicked = false;
    bool accepted = false;
    bool checkingFolder = false;
    bool folderShown = false;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (!dialog) return;
        if (auto* chooser = qobject_cast<QFileDialog*>(dialog)) {
            if (checkingFolder) {
                folderShown = chooser->testOption(QFileDialog::ReadOnly) &&
                              chooser->directory().absolutePath() == QFileInfo(output).absolutePath() &&
                              chooser->windowTitle() == "Saved files";
                chooser->reject();
                return;
            }
            chooser->selectFile(output);
            dialog->accept();
        } else if (!clicked) {
            auto* start = dialog->findChild<QDoubleSpinBox*>("editStart");
            auto* end = dialog->findChild<QDoubleSpinBox*>("editEnd");
            auto* button = dialog->findChild<QPushButton*>("editExport");
            if (!start || !end || !button || !button->isEnabled()) return;
            start->setValue(0.2);
            end->setValue(0.8);
            clicked = true;
            QTimer::singleShot(0, button, &QPushButton::click);
        } else if (auto* status = dialog->findChild<QLabel*>("editStatus"); status && !checkingFolder) {
            auto* locate = dialog->findChild<QPushButton*>("editLocate");
            accepted = status->text().startsWith("Saved 1") && QFileInfo::exists(output) &&
                       locate && locate->isEnabled();
            if (accepted) {
                checkingFolder = true;
                QTimer::singleShot(0, dialog, [locate, dialog] {
                    locate->click();
                    dialog->accept();
                });
            }
        }
    });
    timer.start(15);
    wpsrecorder::showMediaEditor(nullptr, source);
    return accepted && folderShown ? 0 : 1;
}
#endif

int main(int argc, char** argv) {
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    if (synthetic) QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    app.setApplicationName(synthetic ? "wpsrecorder-phase3-test" : "wpsrecorder");
    const auto args = app.arguments();
    QTranslator qtChinese, appChinese;
    if (!synthetic || args.value(1) == "--zh-cn-smoke") {
        if (qtChinese.load(":/translations/qtbase_zh_CN.qm")) app.installTranslator(&qtChinese);
        if (appChinese.load(":/translations/wpsrecorder_zh_CN.qm")) app.installTranslator(&appChinese);
    }
#ifdef WPSRECORDER_TEST_GUI
    if (args.size() == 3 && args[1] == "--zh-cn-smoke") {
        MainWindow window({}, {}, args[2]);
        return window.verifyChinese();
    }
    if (args.size() == 2 && args[1] == "--region-smoke") return regionSmoke();
    if (args.size() == 4 && args[1] == "--editor-smoke") return editorSmoke(args[2], args[3]);
    if (args.size() == 4 && (args[1] == "--countdown-smoke" || args[1] == "--countdown-cancel-smoke")) {
        MainWindow window({}, args[3], args[3] + ".ini");
        window.show();
        window.verifyCountdown(args[2].toInt(), args[3], args[1] == "--countdown-cancel-smoke");
        return app.exec();
    }
    if (args.size() == 4 && args[1] == "--start-reject-smoke") {
        MainWindow window({}, args[2], args[2] + ".ini");
        window.show();
        window.verifyStartRejected(args[3]);
        return app.exec();
    }
    if (args.size() == 3 && args[1] == "--browse-smoke") {
        MainWindow window({}, {}, args[2] + ".ini");
        window.show();
        return window.verifyBrowse(args[2]);
    }
    if (args.size() == 4 && args[1] == "--settings-smoke" && (args[2] == "save" || args[2] == "reload")) {
        MainWindow window({}, {}, args[3]);
        return window.verifySettings(args[2] == "save");
    }
#endif
    const bool smoke = synthetic && args.size() == 4 && args[1] == "--smoke";
    MainWindow window(smoke ? args[2] : QString(), smoke ? args[3] : QString());
    window.show();
    return app.exec();
}
