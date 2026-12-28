#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDialog>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QProcess>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QFontMetrics>
#include <QCloseEvent>
#include <QProgressBar>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTimer>
#include <QSet>
#include <QShortcut>
#include <memory>
#include <initializer_list>
#include <cstdio>
#include <cerrno>
#include <cstring>

struct Track {
    int id = 0;
    QString type;
    QString language = "und";
    QString codec;
    QString codecId;
    qint64 delayNs = 0;
};

static QString extensionFor(const Track &track) {
    if (track.type == "chapters" || track.type == "tags") return ".xml";
    static const QMap<QString, QString> formats{
        {"V_MPEG4/ISO/AVC", ".h264"}, {"V_MPEGH/ISO/HEVC", ".hevc"},
        {"V_MPEG4/ISO/HEVC", ".hevc"}, {"V_AV1", ".ivf"},
        {"V_VP8", ".ivf"}, {"V_VP9", ".ivf"},
        {"V_MPEG1", ".mpg"}, {"V_MPEG2", ".mpg"},
        {"V_MS/VFW/FOURCC", ".avi"}, {"V_THEORA", ".ogg"},
        {"A_AAC", ".aac"}, {"A_AC3", ".ac3"}, {"A_EAC3", ".eac3"},
        {"A_DTS", ".dts"}, {"A_FLAC", ".flac"}, {"A_OPUS", ".opus"},
        {"A_MPEG/L2", ".mp2"}, {"A_MPEG/L3", ".mp3"},
        {"A_PCM/INT/LIT", ".wav"}, {"A_PCM/INT/BIG", ".wav"},
        {"A_PCM/FLOAT/IEEE", ".wav"}, {"A_VORBIS", ".ogg"},
        {"A_ALAC", ".caf"}, {"A_TRUEHD", ".thd"}, {"A_MLP", ".mlp"},
        {"A_TTA1", ".tta"}, {"A_WAVPACK4", ".wv"},
        {"S_TEXT/UTF8", ".srt"}, {"S_TEXT/ASCII", ".srt"},
        {"S_TEXT/ASS", ".ass"}, {"S_ASS", ".ass"},
        {"S_TEXT/SSA", ".ssa"}, {"S_SSA", ".ssa"},
        {"S_HDMV/PGS", ".sup"}, {"S_VOBSUB", ".sub"},
        {"S_TEXT/WEBVTT", ".vtt"}, {"S_TEXT/USF", ".usf"}
    };
    if (formats.contains(track.codecId)) return formats.value(track.codecId);
    if (track.codecId.startsWith("A_AAC/")) return ".aac";
    if (track.codecId.startsWith("A_REAL/")) return ".ra";
    if (track.codecId.startsWith("V_REAL/")) return ".rm";
    const QString codec = track.codec.toLower();
    if (track.type == "video") return codec.contains("avc") ? ".h264" : codec.contains("hevc") ? ".hevc" : ".bin";
    if (track.type == "audio") {
        if (codec.contains("aac")) return ".aac";
        if (codec.contains("ac-3")) return ".ac3";
        if (codec.contains("dts")) return ".dts";
        if (codec.contains("flac")) return ".flac";
        if (codec.contains("opus")) return ".opus";
        return ".bin";
    }
    if (codec.contains("subrip")) return ".srt";
    if (codec.contains("ass") || codec.contains("ssa")) return ".ass";
    if (codec.contains("pgs")) return ".sup";
    return ".bin";
}

static QString outputName(const QFileInfo &source, const Track &track) {
    if (track.type == "chapters") return source.completeBaseName() + "_chapters.xml";
    if (track.type == "tags") return source.completeBaseName() + "_tags.xml";
    QString name = QString("%1_track%2_%3").arg(source.completeBaseName()).arg(track.id).arg(track.language);
    if (track.type == "audio") name += QString("_DELAY %1ms").arg(qRound(static_cast<double>(track.delayNs) / 1000000.0));
    return name + extensionFor(track);
}

static QString relevantLog(const QString &log) {
    static const QRegularExpression progressLine(
        "^\\s*(?:Progreso|Progress):\\s*\\d+(?:[.,]\\d+)?\\s*%\\s*$",
        QRegularExpression::CaseInsensitiveOption);
    QStringList lines;
    for (const QString &line : log.split(QRegularExpression("[\\r\\n]+"), Qt::SkipEmptyParts))
        if (!progressLine.match(line).hasMatch()) lines.append(line);
    return lines.join("\n").trimmed();
}

static bool canExtract(const Track &track) {
    return track.codecId != "V_MPEG4/ISO/ASP";
}

static void matchButtonSizes(std::initializer_list<QPushButton *> buttons) {
    QSize size;
    for (auto *button : buttons) size = size.expandedTo(button->sizeHint());
    for (auto *button : buttons) button->setFixedSize(size);
}

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(const QString &initialFile = {}) {
        setWindowTitle("MKV Extractor");
        resize(650, 540);
        openButton = new QPushButton("Abrir archivo MKV…");
        fileLabel = new QLabel("No se ha seleccionado ningún archivo");
        fileLabel->setWordWrap(true);
        tracksList = new QListWidget;
        tracksList->setSelectionMode(QAbstractItemView::MultiSelection);
        extractButton = new QPushButton("Extraer pistas seleccionadas…");
        extractButton->setEnabled(false);
        logButton = new QPushButton("Ver registro...");
        logButton->setEnabled(false);
        sameFolderCheck = new QCheckBox("Extraer en la misma carpeta");
        sameFolderCheck->setChecked(true);
        overwriteCheck = new QCheckBox("Sobrescribir archivos existentes");
        overwriteCheck->setChecked(true);
        status = new QLabel("Abre un MKV para consultar sus pistas.");
        status->setWordWrap(true);
        progress = new QProgressBar;
        progress->setVisible(false);
        auto *top = new QHBoxLayout;
        top->addWidget(openButton);
        top->addWidget(fileLabel, 1);
        auto *layout = new QVBoxLayout;
        layout->addLayout(top);
        elementsLabel = new QLabel("Selecciona un MKV para ver sus elementos");
        layout->addWidget(elementsLabel);
        layout->addWidget(tracksList, 1);
        auto *options = new QHBoxLayout;
        auto *checks = new QVBoxLayout;
        checks->setContentsMargins(0, 0, 0, 0);
        checks->addWidget(sameFolderCheck);
        checks->addWidget(overwriteCheck);
        options->addWidget(logButton);
        options->addStretch();
        options->addLayout(checks);
        layout->addLayout(options);
        layout->addWidget(extractButton);
        layout->addWidget(progress);
        layout->addWidget(status);
        auto *container = new QWidget;
        container->setLayout(layout);
        setCentralWidget(container);
        connect(openButton, &QPushButton::clicked, this, &MainWindow::openFile);
        connect(extractButton, &QPushButton::clicked, this, &MainWindow::extract);
        connect(logButton, &QPushButton::clicked, this, &MainWindow::showLog);
        connect(tracksList, &QListWidget::itemSelectionChanged, this, [this] {
            for (int i = 0; i < tracksList->count(); ++i) {
                auto *item = tracksList->item(i);
                if (!(item->flags() & Qt::ItemIsUserCheckable)) continue;
                const auto state = item->isSelected() ? Qt::Checked : Qt::Unchecked;
                if (item->checkState() != state) item->setCheckState(state);
            }
        });
        connect(tracksList, &QListWidget::itemChanged, this, [](QListWidgetItem *item) {
            if (!(item->flags() & Qt::ItemIsUserCheckable)) return;
            const bool checked = item->checkState() == Qt::Checked;
            if (item->isSelected() != checked) item->setSelected(checked);
        });
        connect(new QShortcut(Qt::Key_F1, this), &QShortcut::activated, this, &MainWindow::showAbout);
        if (!initialFile.isEmpty()) QTimer::singleShot(0, this, [this, initialFile] { loadFile(initialFile); });
    }
    ~MainWindow() override {
        // Desconectar antes de destruir los widgets: QProcess puede emitir finished al destruirse.
        if (activeProcess) {
            activeProcess->disconnect(this);
            activeProcess->kill();
            activeProcess->waitForFinished();
            delete activeProcess;
            activeProcess = nullptr;
        }
    }
protected:
    void closeEvent(QCloseEvent *event) override {
        if (activeProcess) {
            status->setText("Espera a que termine la operación antes de cerrar.");
            event->ignore();
            return;
        }
        QMainWindow::closeEvent(event);
    }

private:
    QPushButton *openButton{};
    QPushButton *extractButton{};
    QPushButton *logButton{};
    QLabel *fileLabel{};
    QLabel *elementsLabel{};
    QLabel *status{};
    QListWidget *tracksList{};
    QCheckBox *sameFolderCheck{};
    QCheckBox *overwriteCheck{};
    QFileInfo source;
    QList<Track> tracks;
    QProgressBar *progress{};
    QProcess *activeProcess{};
    std::unique_ptr<QTemporaryDir> staging;
    QString extractionLog;

    bool hasExtractableItems() const {
        for (const Track &track : tracks) if (canExtract(track)) return true;
        return false;
    }

    void setBusy(bool busy) {
        openButton->setEnabled(!busy);
        tracksList->setEnabled(!busy);
        sameFolderCheck->setEnabled(!busy);
        overwriteCheck->setEnabled(!busy);
        logButton->setEnabled(!busy && !relevantLog(extractionLog).isEmpty());
        extractButton->setEnabled(!busy && hasExtractableItems());
        progress->setVisible(busy);
    }

    void releaseProcess() {
        auto *process = activeProcess;
        activeProcess = nullptr;
        process->disconnect(this);
        process->deleteLater();
        setBusy(false);
    }

    void showAbout() {
        const QString repository = "github.com/Zarrapo/mkv-extractor";
        const auto link = [&repository](const QString &path, const QString &text) {
            return QString("<a href=\"https://%1%2\">%3</a>").arg(repository, path, text);
        };
        QString version = QString("Versión %1").arg(APP_VERSION);
        if (*APP_COMMIT) version += QString(" (%1)<br>%2").arg(APP_COMMIT, APP_DATE);
        auto *dialog = new QDialog(this);
        dialog->setObjectName("aboutDialog");
        dialog->setWindowTitle("Acerca de MKV Extractor");
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
        auto *layout = new QVBoxLayout(dialog);
        layout->setContentsMargins(36, 26, 36, 26);
        layout->setSpacing(6);
        const QList<QPair<QString, QString>> lines{
            {"name", "MKV Extractor"},
            {"version", version},
            {"help", link("/blob/main/AYUDA.md", "Ayuda")},
            {"license", link("/blob/main/LICENSE", "Licencia MIT")},
            {"repository", link("", repository)}};
        for (const auto &line : lines) {
            auto *label = new QLabel(line.second);
            label->setObjectName(line.first);
            label->setAlignment(Qt::AlignCenter);
            label->setOpenExternalLinks(true);
            layout->addWidget(label);
        }
        // De tamaño fijo: así KWin no ofrece maximizar
        layout->setSizeConstraint(QLayout::SetFixedSize);
        dialog->open();
    }

    void showLog() {
        const QString log = relevantLog(extractionLog);
        if (log.isEmpty()) return;
        QDialog dialog(this);
        dialog.setObjectName("extractionLogDialog");
        dialog.setWindowTitle("Registro de extracción");
        dialog.setWindowIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
        dialog.setMinimumWidth(520);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(12);
        auto *text = new QPlainTextEdit(log);
        text->setObjectName("logText");
        text->setReadOnly(true);
        text->setMinimumHeight(250);
        layout->addWidget(text);
        auto *buttons = new QHBoxLayout;
        auto *copyButton = new QPushButton("Copiar");
        auto *closeButton = new QPushButton("Cerrar");
        copyButton->setObjectName("copyButton");
        closeButton->setObjectName("closeButton");
        matchButtonSizes({copyButton, closeButton});
        buttons->addStretch();
        buttons->addWidget(copyButton);
        buttons->addWidget(closeButton);
        layout->addLayout(buttons);
        closeButton->setDefault(true);
        closeButton->setFocus();
        connect(copyButton, &QPushButton::clicked, &dialog, [text] {
            QApplication::clipboard()->setText(text->toPlainText());
        });
        connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }

    void showError(const QString &message, const QString &title = "Error") {
        status->setText("La operación ha fallado.");
        QDialog dialog(this);
        dialog.setObjectName("operationError");
        dialog.setWindowTitle(title);
        dialog.setWindowIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
        dialog.setMinimumWidth(520);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(12);
        auto *top = new QHBoxLayout;
        top->setSpacing(12);
        auto *icon = new QLabel;
        icon->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxCritical).pixmap(48, 48));
        icon->setAlignment(Qt::AlignTop);
        top->addWidget(icon);
        auto *label = new QLabel(message);
        label->setObjectName("errorMessage");
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        top->addWidget(label, 1);
        layout->addLayout(top);
        const QString log = relevantLog(extractionLog);
        auto *details = new QPlainTextEdit(log);
        details->setObjectName("errorDetails");
        details->setReadOnly(true);
        details->setFixedHeight(170);
        details->hide();
        layout->addWidget(details);
        auto *buttons = new QHBoxLayout;
        buttons->setContentsMargins(0, 4, 0, 0);
        buttons->setSpacing(8);
        auto *detailsButton = new QPushButton("Detalles...");
        auto *copyButton = new QPushButton("Copiar");
        auto *okButton = new QPushButton("Aceptar");
        detailsButton->setObjectName("detailsButton");
        copyButton->setObjectName("copyButton");
        okButton->setObjectName("okButton");
        detailsButton->setAutoDefault(false);
        copyButton->setAutoDefault(false);
        matchButtonSizes({detailsButton, copyButton, okButton});
        detailsButton->setEnabled(!log.isEmpty());
        copyButton->setEnabled(!log.isEmpty());
        buttons->addWidget(detailsButton);
        buttons->addWidget(copyButton);
        buttons->addStretch();
        buttons->addWidget(okButton);
        layout->addLayout(buttons);
        okButton->setDefault(true);
        okButton->setFocus();
        connect(detailsButton, &QPushButton::clicked, &dialog, [details, &dialog] {
            details->setVisible(!details->isVisible());
            dialog.adjustSize();
        });
        connect(copyButton, &QPushButton::clicked, &dialog, [details] {
            QApplication::clipboard()->setText(details->toPlainText());
        });
        connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);
        dialog.exec();
    }

    bool confirmWarning(const QStringList &fileNames) {
        QDialog dialog(this);
        dialog.setObjectName("extractionWarning");
        dialog.setWindowTitle("Extracción con advertencias");
        dialog.setWindowIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
        dialog.setMinimumWidth(520);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(12);
        auto *top = new QHBoxLayout;
        top->setSpacing(12);
        auto *icon = new QLabel;
        icon->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(48, 48));
        icon->setAlignment(Qt::AlignTop);
        top->addWidget(icon);
        const QString message = "Se encontraron advertencias.\n"
            "Los archivos podrían estar incompletos.\n\n"
            "Archivos preparados:\n" + fileNames.join("\n");
        auto *label = new QLabel(message);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        top->addWidget(label, 1);
        layout->addLayout(top);
        auto *details = new QPlainTextEdit(relevantLog(extractionLog));
        details->setObjectName("warningDetails");
        details->setReadOnly(true);
        details->setFixedHeight(170);
        details->hide();
        layout->addWidget(details);
        auto *buttons = new QHBoxLayout;
        buttons->setContentsMargins(0, 4, 0, 0);
        buttons->setSpacing(8);
        auto *detailsButton = new QPushButton("Detalles...");
        auto *copyButton = new QPushButton("Copiar");
        auto *saveButton = new QPushButton("Guardar");
        auto *discardButton = new QPushButton("Descartar");
        detailsButton->setObjectName("detailsButton");
        copyButton->setObjectName("copyButton");
        saveButton->setObjectName("saveButton");
        discardButton->setObjectName("discardButton");
        detailsButton->setAutoDefault(false);
        copyButton->setAutoDefault(false);
        saveButton->setAutoDefault(false);
        matchButtonSizes({detailsButton, copyButton, saveButton, discardButton});
        buttons->addWidget(detailsButton);
        buttons->addWidget(copyButton);
        buttons->addStretch();
        buttons->addWidget(saveButton);
        buttons->addWidget(discardButton);
        layout->addLayout(buttons);
        discardButton->setDefault(true);
        discardButton->setFocus();
        connect(detailsButton, &QPushButton::clicked, &dialog, [details, &dialog] {
            details->setVisible(!details->isVisible());
            dialog.adjustSize();
        });
        connect(copyButton, &QPushButton::clicked, &dialog, [details] {
            QApplication::clipboard()->setText(details->toPlainText());
        });
        connect(saveButton, &QPushButton::clicked, &dialog, &QDialog::accept);
        connect(discardButton, &QPushButton::clicked, &dialog, &QDialog::reject);
        return dialog.exec() == QDialog::Accepted;
    }

    void openFile() {
        const QString file = QFileDialog::getOpenFileName(this, "Seleccionar archivo MKV", {}, "Matroska (*.mkv *.webm);;Todos los archivos (*)");
        if (!file.isEmpty()) loadFile(file);
    }

    void loadFile(const QString &file) {
        if (activeProcess) return;
        source = QFileInfo(file);
        fileLabel->setText(source.fileName());
        fileLabel->setToolTip(source.absoluteFilePath());
        tracksList->clear();
        tracks.clear();
        elementsLabel->setText("Leyendo elementos…");
        status->setText("Leyendo las pistas…");
        setBusy(true);
        progress->setRange(0, 0);
        auto *process = new QProcess(this);
        activeProcess = process;
        extractionLog.clear();
        logButton->setEnabled(false);
        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart) return;
            const QString reason = process->errorString();
            releaseProcess();
            elementsLabel->setText("No se pudieron leer los elementos");
            showError("No se pudo iniciar mkvmerge:\n" + reason);
        }, Qt::QueuedConnection);
        connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus exitStatus) {
        const QByteArray output = process->readAllStandardOutput();
        const QString errors = QString::fromUtf8(process->readAllStandardError());
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(output, &parseError);
        releaseProcess();
        if (exitStatus != QProcess::NormalExit || (code != 0 && code != 1) || !document.isObject()
            || !document.object().value("tracks").isArray()) {
            extractionLog = QString::fromUtf8(output) + "\n" + errors;
            elementsLabel->setText("No se pudieron leer los elementos");
            showError("No se pudo analizar el archivo MKV.\n" + parseError.errorString());
            return;
        }
        for (const QJsonValue &value : document.object().value("tracks").toArray()) {
            const QJsonObject object = value.toObject();
            const QJsonObject props = object.value("properties").toObject();
            Track track;
            track.id = object.value("id").toInt();
            track.type = object.value("type").toString();
            track.language = props.value("language").toString("und");
            track.codec = object.value("codec").toString();
            track.codecId = props.value("codec_id").toString();
            track.delayNs = props.value("minimum_timestamp").toVariant().toLongLong();
            tracks.append(track);
            QString label = QString("#%1 · %2 · %3 · %4").arg(track.id).arg(track.type, track.codec, track.language);
            if (!canExtract(track)) label += " · no extraíble";
            auto *item = new QListWidgetItem(label);
            item->setData(Qt::UserRole, track.id);
            item->setCheckState(Qt::Unchecked);
            if (canExtract(track)) {
                item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            } else {
                item->setFlags(item->flags() & ~(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable));
                item->setToolTip("mkvextract no admite la extracción normal de esta pista.");
            }
            tracksList->addItem(item);
        }
        int chapterCount = 0;
        for (const QJsonValue &value : document.object().value("chapters").toArray())
            chapterCount += value.toObject().value("num_entries").toInt();
        if (chapterCount > 0) {
            Track chapters;
            chapters.id = -1;
            chapters.type = "chapters";
            tracks.append(chapters);
            auto *item = new QListWidgetItem(QString("Capítulos · %1 registros").arg(chapterCount));
            item->setData(Qt::UserRole, chapters.id);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(Qt::Unchecked);
            tracksList->addItem(item);
        }
        int tagCount = 0;
        for (const QString &kind : {"global_tags", "track_tags"})
            for (const QJsonValue &value : document.object().value(kind).toArray())
                tagCount += value.toObject().value("num_entries").toInt();
        if (tagCount > 0) {
            Track tags;
            tags.id = -2;
            tags.type = "tags";
            tracks.append(tags);
            auto *item = new QListWidgetItem(QString("Etiquetas · %1 registros").arg(tagCount));
            item->setData(Qt::UserRole, tags.id);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(Qt::Unchecked);
            tracksList->addItem(item);
        }
        elementsLabel->setText("Pistas, capítulos y etiquetas:");
        extractButton->setEnabled(hasExtractableItems());
        status->setText(tracks.size() == 1
            ? "1 elemento encontrado."
            : QString("%1 elementos encontrados.").arg(tracks.size()));
        }, Qt::QueuedConnection);
        process->start("mkvmerge", {"-J", source.absoluteFilePath()});
    }

    void extract() {
        if (activeProcess) return;
        QList<Track> selected;
        for (int i = 0; i < tracksList->count(); ++i) {
            if (tracksList->item(i)->checkState() == Qt::Checked) {
                const int id = tracksList->item(i)->data(Qt::UserRole).toInt();
                for (const Track &track : tracks) if (track.id == id) selected.append(track);
            }
        }
        if (selected.isEmpty()) {
            QMessageBox::information(this, "Sin selección", "Marca al menos un elemento para extraerlo.");
            return;
        }
        const QString destination = sameFolderCheck->isChecked()
            ? source.absolutePath()
            : QFileDialog::getExistingDirectory(this, "Seleccionar carpeta de destino", source.absolutePath());
        if (destination.isEmpty()) return;
        startExtraction(selected, destination);
    }

    void startExtraction(const QList<Track> &selected, const QString &destination) {
        if (activeProcess || selected.isEmpty()) return;
        extractionLog.clear();
        logButton->setEnabled(false);
        staging = std::make_unique<QTemporaryDir>(QDir(destination).filePath(".mkv-extractor-XXXXXX"));
        if (!staging->isValid()) {
            staging.reset();
            showError("No se puede escribir en la carpeta de destino.");
            return;
        }
        const bool overwrite = overwriteCheck->isChecked();
        QStringList arguments{source.absoluteFilePath()};
        QStringList outputs;
        QString chapterOutput;
        QString tagsOutput;
        QSet<QString> reserved;
        for (const Track &track : selected) {
            QString filename = outputName(source, track);
            QString output = QDir(destination).filePath(filename);
            if (!overwrite) {
                int counter = 2;
                while (QFileInfo::exists(output) || reserved.contains(output)
                       || (track.codecId == "S_VOBSUB" && QFileInfo::exists(QFileInfo(output).path() + "/" + QFileInfo(output).completeBaseName() + ".idx")))
                    output = QDir(destination).filePath(QFileInfo(filename).completeBaseName() + QString("_%1").arg(counter++) + extensionFor(track));
            }
            reserved.insert(output);
            if (track.type != "chapters" && track.type != "tags") {
                if (!arguments.contains("tracks")) arguments.append("tracks");
                arguments.append(QString("%1:%2").arg(track.id).arg(QDir(staging->path()).filePath(QFileInfo(output).fileName())));
            } else if (track.type == "chapters") {
                chapterOutput = QDir(staging->path()).filePath(QFileInfo(output).fileName());
            } else {
                tagsOutput = QDir(staging->path()).filePath(QFileInfo(output).fileName());
            }
            outputs.append(output);
        }
        if (!chapterOutput.isEmpty()) {
            arguments.append("chapters");
            arguments.append(chapterOutput);
        }
        if (!tagsOutput.isEmpty()) {
            arguments.append("tags");
            arguments.append(tagsOutput);
        }
        setBusy(true);
        progress->setRange(0, 100);
        progress->setValue(0);
        status->setText("Extrayendo elementos…");
        auto *process = new QProcess(this);
        activeProcess = process;
        process->setProcessChannelMode(QProcess::MergedChannels);
        connect(process, &QProcess::readyReadStandardOutput, this, [this, process] {
            extractionLog += QString::fromUtf8(process->readAllStandardOutput());
            extractionLog = extractionLog.right(65536);
            const QRegularExpression pattern("(\\d{1,3})%");
            auto matches = pattern.globalMatch(extractionLog);
            while (matches.hasNext()) progress->setValue(qMin(100, matches.next().captured(1).toInt()));
        });
        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart) return;
            const QString reason = process->errorString();
            releaseProcess();
            staging.reset();
            showError("No se pudo iniciar mkvextract:\n" + reason);
        }, Qt::QueuedConnection);
        connect(process, &QProcess::finished, this, [this, process, outputs, destination, overwrite](int code, QProcess::ExitStatus exitStatus) {
            extractionLog += QString::fromUtf8(process->readAllStandardOutput());
            releaseProcess();
            if (exitStatus != QProcess::NormalExit || (code != 0 && code != 1)) {
                staging.reset();
                showError("No se pudieron extraer todos los elementos.\nLos archivos anteriores se conservan.",
                          "Extracción no completada");
                return;
            }
            for (const QString &output : outputs) {
                if (!QFileInfo::exists(QDir(staging->path()).filePath(QFileInfo(output).fileName()))) {
                    staging.reset();
                    showError("mkvextract no creó la pista esperada:\n" + output);
                    return;
                }
            }
            // Incluye los índices .idx que acompañan a los subtítulos VobSub.
            const QStringList files = QDir(staging->path()).entryList(QDir::Files);
            QStringList fileNames;
            const QFontMetrics metrics(font());
            for (const QString &filename : files)
                fileNames.append(metrics.elidedText(filename, Qt::ElideMiddle, 360));
            if (code == 1 && !confirmWarning(fileNames)) {
                staging.reset();
                status->setText("Extracción descartada por advertencias.");
                return;
            }
            QStringList published;
            for (const QString &filename : files) {
                const QString from = QDir(staging->path()).filePath(filename);
                const QString to = QDir(destination).filePath(filename);
                bool ok = false;
                if (overwrite) {
                    // Mismo sistema de archivos: reemplazo atómico, sin borrar antes el resultado anterior.
                    ok = std::rename(QFile::encodeName(from).constData(), QFile::encodeName(to).constData()) == 0;
                } else {
                    ok = QFile::rename(from, to);
                }
                if (!ok) {
                    const QString reason = QString::fromLocal8Bit(std::strerror(errno));
                    staging.reset();
                    showError("No se pudo guardar:\n" + to + "\n" + reason
                              + "\nArchivos ya guardados:\n" + published.join("\n"));
                    return;
                }
                published.append(to);
            }
            staging.reset();
            progress->setValue(100);
            if (code == 1) {
                status->setText(published.size() == 1
                    ? "Guardado 1 archivo con advertencias."
                    : QString("Guardados %1 archivos con advertencias.").arg(published.size()));
                return;
            }
            status->setText(published.size() == 1
                ? "Extracción terminada: 1 archivo."
                : QString("Extracción terminada: %1 archivos.").arg(published.size()));
            QMessageBox box(QMessageBox::Information, "Extracción terminada",
                "Archivos creados:\n\n" + fileNames.join("\n"), QMessageBox::Ok, this);
            box.setWindowIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
            box.setTextFormat(Qt::PlainText);
            box.exec();
        }, Qt::QueuedConnection);
        process->start("mkvextract", arguments);
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon::fromTheme("mkv-extractor"));
    QString initialFile;
    for (int i = 1; i < argc; ++i) if (QFileInfo::exists(QString::fromLocal8Bit(argv[i]))) { initialFile = QString::fromLocal8Bit(argv[i]); break; }
    MainWindow window(initialFile);
    window.show();
    return app.exec();
}
