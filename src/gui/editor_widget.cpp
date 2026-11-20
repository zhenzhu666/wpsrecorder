#include "editor_widget.h"
#include "gui_text.h"
#include "cli/control_channel.h"
#include "media/export_job.h"
#include "media/player.h"
#include "support/output_file.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QThread>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QVBoxLayout>
#include <cmath>

namespace wpsrecorder {
namespace {
class EditorWidget : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(EditorWidget)
public:
    explicit EditorWidget(QWidget* parent, const QString& initial) : QDialog(parent) {
        setWindowTitle(tr("Playback and editing"));
        resize(840, 720);
        auto* layout = new QVBoxLayout(this);
        auto* files = new QHBoxLayout;
        auto* open = new QPushButton(tr("Open video..."), this);
        files->addWidget(open);
        files->addWidget(&filename_, 1);
        layout->addLayout(files);
        layout->addWidget(&player_, 1);
        layout->addWidget(&editing_);
        auto* editor = new QVBoxLayout(&editing_);
        auto* range = new QHBoxLayout;
        for (auto* input : {&start_, &end_, &split_}) {
            input->setDecimals(3);
            input->setSuffix(tr(" s"));
            input->setSingleStep(0.1);
        }
        range->addWidget(new QLabel(tr("Start"), &editing_));
        range->addWidget(&start_);
        range->addWidget(new QLabel(tr("End"), &editing_));
        range->addWidget(&end_);
        range->addWidget(new QLabel(tr("Split at"), &editing_));
        range->addWidget(&split_);
        editor->addLayout(range);
        auto* actions = new QHBoxLayout;
        auto* trim = new QPushButton(tr("Export interval..."), &editing_);
        auto* split = new QPushButton(tr("Split into two files..."), &editing_);
        auto* add = new QPushButton(tr("Add interval to merge"), &editing_);
        for (auto* button : {trim, split, add}) actions->addWidget(button);
        editor->addLayout(actions);
        editor->addWidget(&sequence_);
        auto* order = new QHBoxLayout;
        auto* up = new QPushButton(tr("Move up"), &editing_);
        auto* down = new QPushButton(tr("Move down"), &editing_);
        auto* remove = new QPushButton(tr("Remove"), &editing_);
        auto* merge = new QPushButton(tr("Export merge..."), &editing_);
        for (auto* button : {up, down, remove, merge}) order->addWidget(button);
        editor->addLayout(order);
        layout->addWidget(&status_);
        status_.setWordWrap(true);
        status_.setTextFormat(Qt::PlainText);
        layout->addWidget(&locate_);
        locate_.setEnabled(false);
        connect(&locate_, &QPushButton::clicked, this, [this] {
            showSavedFolder(this, lastExport_);
        });
        editing_.setEnabled(false);
        start_.setObjectName("editStart");
        end_.setObjectName("editEnd");
        trim->setObjectName("editExport");
        status_.setObjectName("editStatus");
        locate_.setObjectName("editLocate");

        connect(open, &QPushButton::clicked, this, [this] {
            const auto path = QFileDialog::getOpenFileName(this, tr("Open video"), player_.path(),
                tr("Video (*.mp4 *.mov *.avi *.flv)"), nullptr, QFileDialog::DontUseNativeDialog);
            if (!path.isEmpty()) openVideo(path);
        });
        connect(trim, &QPushButton::clicked, this, [this] {
            const auto clip = currentClip();
            if (check(clip)) save({clip}, "clip");
        });
        connect(split, &QPushButton::clicked, this, [this] {
            const auto clip = currentClip();
            if (!check(clip)) return;
            const double cut = split_.value();
            if (cut <= clip.start || cut >= clip.end) {
                status_.setText(tr("Choose a split point inside the interval."));
                return;
            }
            const auto first = chooseOutput("part-1");
            if (first.isEmpty()) return;
            const auto second = chooseOutput("part-2");
            if (second.isEmpty()) return;
            if (QDir::cleanPath(first).compare(QDir::cleanPath(second), Qt::CaseInsensitive) == 0) {
                status_.setText(tr("Choose two different output files."));
                return;
            }
            launch({{{{clip.path, clip.start, cut}}, first}, {{{clip.path, cut, clip.end}}, second}});
        });
        connect(add, &QPushButton::clicked, this, [this] {
            const auto clip = currentClip();
            if (!check(clip)) return;
            clips_.append(clip);
            sequence_.addItem(QString("%1  [%2, %3)")
                .arg(QFileInfo(clip.path).fileName()).arg(clip.start, 0, 'f', 3).arg(clip.end, 0, 'f', 3));
            sequence_.setCurrentRow(clips_.size() - 1);
        });
        connect(up, &QPushButton::clicked, this, [this] { reorder(-1); });
        connect(down, &QPushButton::clicked, this, [this] { reorder(1); });
        connect(remove, &QPushButton::clicked, this, [this] {
            const auto row = sequence_.currentRow();
            if (row < 0) return;
            clips_.removeAt(row);
            delete sequence_.takeItem(row);
        });
        connect(merge, &QPushButton::clicked, this, [this] {
            if (clips_.isEmpty()) status_.setText(tr("Add intervals to the merge list."));
            else save(clips_, "merge");
        });
        open_ = open;
        if (!initial.isEmpty()) openVideo(initial);
    }

    void reject() override {
        if (!busy_) QDialog::reject();
    }

private:
    struct Job { QList<EditClip> clips; QString output; };

    void openVideo(const QString& path) {
        const auto error = player_.open(path);
        if (!error.isEmpty()) {
            showDiagnostic(status_, error);
            return;
        }
        filename_.setText(QFileInfo(path).fileName());
        const double duration = player_.duration();
        for (auto* input : {&start_, &end_, &split_}) input->setRange(0, duration);
        start_.setValue(0);
        end_.setValue(end_.maximum());
        split_.setValue(duration / 2);
        editing_.setEnabled(true);
        showDiagnostic(status_, {});
    }

    EditClip currentClip() const {
        const double end = end_.value() == end_.maximum() ? player_.duration() : end_.value();
        return {player_.path(), start_.value(), end};
    }

    bool check(const EditClip& clip) {
        const auto error = validateEditRange(clip.start, clip.end, player_.duration());
        showDiagnostic(status_, error);
        return error.isEmpty();
    }

    void reorder(int direction) {
        const int from = sequence_.currentRow();
        const int to = from + direction;
        if (from < 0 || to < 0 || to >= clips_.size()) return;
        clips_.move(from, to);
        sequence_.insertItem(to, sequence_.takeItem(from));
        sequence_.setCurrentRow(to);
    }

    QString chooseOutput(const QString& suffix) {
        const QFileInfo source(player_.path());
        const auto initial = source.dir().filePath(source.completeBaseName() + "-" + suffix);
        const QString mp4 = tr("MP4 (*.mp4)");
        const QString mov = tr("MOV (*.mov)");
        const QString avi = tr("AVI (*.avi)");
        const QString flv = tr("FLV (*.flv)");
        const QString wav = tr("WAV audio (*.wav)");
        QString selected = mp4;
        QString path = QFileDialog::getSaveFileName(this, tr("Save as new media"), initial,
            QStringList{mp4, mov, avi, flv, wav}.join(";;"), &selected,
            QFileDialog::DontUseNativeDialog | QFileDialog::DontConfirmOverwrite);
        if (!path.isEmpty() && QFileInfo(path).suffix().isEmpty())
            path += selected == mov ? ".mov" : selected == avi ? ".avi" : selected == flv ? ".flv" :
                    selected == wav ? ".wav" : ".mp4";
        return path.isEmpty() ? QString() : QFileInfo(path).absoluteFilePath();
    }

    void save(const QList<EditClip>& clips, const QString& suffix) {
        const auto output = chooseOutput(suffix);
        if (!output.isEmpty()) launch({{clips, output}});
    }

    void launch(const QList<Job>& jobs) {
        if (busy_) return;
        for (const auto& job : jobs) {
            if (const auto error = validateOutputPath(job.output); !error.isEmpty()) {
                showDiagnostic(status_, error);
                return;
            }
        }
        busy_ = true;
        locate_.setEnabled(false);
        player_.pause();
        player_.setEnabled(false);
        editing_.setEnabled(false);
        open_->setEnabled(false);
        showDiagnostic(status_, {}, tr("Exporting..."));
        auto* thread = QThread::create([this, jobs] {
            const auto state = requestWorker("view");
            QString error = state["error"].toString();
            if (state["state"] == "recording") error = "Stop recording before exporting.";
            int completed = 0;
            if (error.isEmpty()) {
                for (const auto& job : jobs) {
                    error = exportMedia(job.clips, job.output);
                    if (!error.isEmpty()) break;
                    ++completed;
                }
            }
            const auto lastExport = completed ? jobs[completed - 1].output : QString();
            QMetaObject::invokeMethod(this, [this, error, completed, lastExport] {
                busy_ = false;
                player_.setEnabled(true);
                editing_.setEnabled(true);
                open_->setEnabled(true);
                if (!lastExport.isEmpty()) lastExport_ = lastExport;
                locate_.setEnabled(QFileInfo::exists(lastExport_));
                showDiagnostic(status_, error, tr("Saved %1 new file(s).").arg(completed));
                if (!error.isEmpty() && completed)
                    status_.setText(tr("Saved %1 file(s) before the error. %2").arg(completed).arg(localizedError(error)));
            }, Qt::QueuedConnection);
        });
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);
        thread->start();
    }

    PlayerWidget player_;
    QLabel filename_, status_;
    QWidget editing_;
    QDoubleSpinBox start_, end_, split_;
    QListWidget sequence_;
    QList<EditClip> clips_;
    QPushButton* open_ = nullptr;
    QPushButton locate_{tr("Show export folder")};
    QString lastExport_;
    bool busy_ = false;
};
}

void showMediaEditor(QWidget* parent, const QString& initialFile) {
    EditorWidget dialog(parent, initialFile);
    dialog.exec();
}

void showSavedFolder(QWidget* parent, const QString& filename) {
    const QFileInfo file(filename);
    const auto folder = file.absolutePath();
    if (QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) return;

    QFileDialog files(parent, QObject::tr("Saved files"), folder);
    files.setOptions(QFileDialog::DontUseNativeDialog | QFileDialog::ReadOnly);
    files.setLabelText(QFileDialog::Reject, QObject::tr("Close"));
    if (auto* buttons = files.findChild<QDialogButtonBox*>()) {
        if (auto* open = buttons->button(QDialogButtonBox::Open)) open->hide();
    }
    files.selectFile(file.fileName());
    files.exec();
}
}
