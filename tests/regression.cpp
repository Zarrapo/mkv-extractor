#include <QtWidgets>
#include <QtCore>
#define private public
#define main applicationMain
#include "../src/main.cpp"
#undef main
#undef private

static void check(bool ok, const char *message) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::fflush(stderr);
        std::exit(1);
    }
}
static QByteArray bytes(const QString &path) {
    QFile file(path);
    check(file.open(QIODevice::ReadOnly), "leer resultado");
    return file.readAll();
}
static void write(const QString &path, const QByteArray &data) {
    QFile file(path);
    check(file.open(QIODevice::WriteOnly), "crear fixture");
    check(file.write(data) == data.size(), "escribir fixture");
}
static void run(const QString &program, const QStringList &args) {
    QProcess process;
    process.start(program, args);
    check(process.waitForFinished(20000), "comando de fixture terminó");
    if (process.exitCode() != 0) {
        std::fprintf(stderr, "fixture: %s\n", process.readAllStandardError().constData());
        std::exit(1);
    }
}
static void awaitIdle(MainWindow &window) {
    QElapsedTimer timer;
    timer.start();
    while (window.activeProcess && timer.elapsed() < 15000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    check(!window.activeProcess, "operación finalizada");
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QStringList messages;
    bool saveWarnings = false;
    QTimer dialogs;
    QObject::connect(&dialogs, &QTimer::timeout, [&] {
        for (auto *widget : QApplication::topLevelWidgets()) {
            if (auto *box = qobject_cast<QMessageBox *>(widget)) {
                messages.append(box->windowTitle() + ":" + box->text() + box->detailedText());
                box->accept();
            } else if (auto *dialog = qobject_cast<QDialog *>(widget);
                       dialog && dialog->objectName() == "extractionLogDialog") {
                auto *log = dialog->findChild<QPlainTextEdit *>("logText");
                auto *copyButton = dialog->findChild<QPushButton *>("copyButton");
                auto *closeButton = dialog->findChild<QPushButton *>("closeButton");
                check(log && copyButton && closeButton, "controles del registro");
                check(log->toPlainText() == "ERROR_DE_PRUEBA", "registro de la última extracción sin progreso");
                check(copyButton->size() == closeButton->size(), "botones del registro del mismo tamaño");
                copyButton->click();
                check(QApplication::clipboard()->text() == log->toPlainText() && dialog->isVisible(),
                      "copiar registro sin cerrar ventana");
                closeButton->click();
            } else if (auto *dialog = qobject_cast<QDialog *>(widget);
                       dialog && dialog->objectName() == "operationError") {
                auto *message = dialog->findChild<QLabel *>("errorMessage");
                auto *details = dialog->findChild<QPlainTextEdit *>("errorDetails");
                auto *detailsButton = dialog->findChild<QPushButton *>("detailsButton");
                auto *copyButton = dialog->findChild<QPushButton *>("copyButton");
                auto *okButton = dialog->findChild<QPushButton *>("okButton");
                check(message && details && detailsButton && copyButton && okButton, "controles del error");
                check(detailsButton->text() == "Detalles..." && copyButton->text() == "Copiar"
                      && okButton->text() == "Aceptar", "textos del error");
                check(detailsButton->size() == copyButton->size() && copyButton->size() == okButton->size(),
                      "botones del error del mismo tamaño");
                check(okButton->isDefault(), "aceptar predeterminado");
                check(detailsButton->isEnabled() == !details->toPlainText().isEmpty()
                      && copyButton->isEnabled() == !details->toPlainText().isEmpty(), "detalles disponibles solo con registro");
                if (detailsButton->isEnabled()) {
                    detailsButton->click();
                    check(details->isVisible(), "mostrar detalles del error");
                    copyButton->click();
                    check(dialog->isVisible() && QApplication::clipboard()->text() == details->toPlainText(),
                          "copiar detalles sin cerrar error");
                    check(!details->toPlainText().contains("Progreso:"), "error sin líneas de progreso");
                }
                messages.append(dialog->windowTitle() + ":" + message->text() + details->toPlainText());
                okButton->click();
            } else if (auto *dialog = qobject_cast<QDialog *>(widget);
                       dialog && dialog->objectName() == "extractionWarning") {
                auto *details = dialog->findChild<QPlainTextEdit *>("warningDetails");
                auto *detailsButton = dialog->findChild<QPushButton *>("detailsButton");
                auto *copyButton = dialog->findChild<QPushButton *>("copyButton");
                auto *saveButton = dialog->findChild<QPushButton *>("saveButton");
                auto *discardButton = dialog->findChild<QPushButton *>("discardButton");
                check(details && detailsButton && copyButton && saveButton && discardButton, "botones del aviso");
                check(detailsButton->text() == "Detalles..." && copyButton->text() == "Copiar"
                      && saveButton->text() == "Guardar" && discardButton->text() == "Descartar", "textos del aviso");
                check(detailsButton->size() == copyButton->size() && copyButton->size() == saveButton->size()
                      && saveButton->size() == discardButton->size(), "botones del mismo tamaño");
                check(discardButton->isDefault(), "descartar predeterminado");
                detailsButton->click();
                check(details->isVisible(), "mostrar detalles");
                copyButton->click();
                check(dialog->isVisible() && QApplication::clipboard()->text() == details->toPlainText(),
                      "copiar detalles sin cerrar aviso");
                check(!details->toPlainText().contains("Progreso:"), "detalles sin líneas de progreso");
                messages.append(dialog->windowTitle() + ":" + details->toPlainText());
                (saveWarnings ? saveButton : discardButton)->click();
            }
        }
    });
    dialogs.start(5);
    QTemporaryDir root("/tmp/mkv-extractor-tests-XXXXXX");
    check(root.isValid(), "directorio temporal");
    const QString source = root.filePath("Película con espacios.mkv");
    run("ffmpeg", {"-v", "error", "-f", "lavfi", "-i", "sine=frequency=440:duration=2", "-f", "lavfi", "-i", "sine=frequency=880:duration=2", "-map", "0:a", "-map", "1:a", "-c:a", "pcm_s16le", source});
    run("mkvpropedit", {source, "--tags", "all:"});
    const QString chapterFile = root.filePath("chapters.txt");
    write(chapterFile, "CHAPTER01=00:00:00.000\nCHAPTER01NAME=Inicio\nCHAPTER02=00:00:01.000\nCHAPTER02NAME=Final\n");
    const QString chapterSource = root.filePath("Con capítulos.mkv");
    run("mkvmerge", {"-o", chapterSource, "--chapters", chapterFile, source});
    const QString tagsFile = root.filePath("etiquetas.xml");
    write(tagsFile, "<?xml version=\"1.0\"?><Tags><Tag><Targets/>"
                    "<Simple><Name>TITLE</Name><String>Prueba</String></Simple>"
                    "<Simple><Name>COMMENT</Name><String>Dos registros globales</String></Simple>"
                    "</Tag><Tag><Targets/><Simple><Name>COMMENT</Name><String>Otro registro</String></Simple>"
                    "</Tag></Tags>");
    run("mkvpropedit", {chapterSource, "--tags", "all:" + tagsFile});
    MainWindow chapterWindow;
    chapterWindow.show();
    chapterWindow.loadFile(chapterSource);
    awaitIdle(chapterWindow);
    check(chapterWindow.tracks.size() == 4, "capítulos y etiquetas añadidos a la lista");
    check(chapterWindow.tracksList->item(2)->text() == "Capítulos · 2 registros", "recuento de capítulos");
    check(chapterWindow.tracksList->item(2)->checkState() == Qt::Unchecked, "capítulos desmarcados");
    check(chapterWindow.tracksList->item(3)->text() == "Etiquetas · 3 registros", "recuento de etiquetas");
    check(chapterWindow.tracksList->item(3)->checkState() == Qt::Unchecked, "etiquetas desmarcadas");
    const QString chapterDestination = root.filePath("salida-capitulos");
    QDir().mkdir(chapterDestination);
    chapterWindow.startExtraction({chapterWindow.tracks.at(2)}, chapterDestination);
    awaitIdle(chapterWindow);
    const QString chapterOutput = QDir(chapterDestination).filePath("Con capítulos_chapters.xml");
    check(bytes(chapterOutput).contains("Inicio") && bytes(chapterOutput).contains("Final"), "capítulos solos en XML");
    chapterWindow.overwriteCheck->setChecked(false);
    chapterWindow.startExtraction({chapterWindow.tracks.first(), chapterWindow.tracks.at(2)}, chapterDestination);
    awaitIdle(chapterWindow);
    check(QFileInfo::exists(QDir(chapterDestination).filePath("Con capítulos_chapters_2.xml")), "capítulos sin sobrescribir");
    check(QFileInfo::exists(QDir(chapterDestination).filePath(outputName(chapterWindow.source, chapterWindow.tracks.first()))), "capítulos y pista juntos");
    chapterWindow.overwriteCheck->setChecked(true);
    chapterWindow.startExtraction({chapterWindow.tracks.first(), chapterWindow.tracks.at(2), chapterWindow.tracks.last()}, chapterDestination);
    awaitIdle(chapterWindow);
    const QString tagsOutput = QDir(chapterDestination).filePath("Con capítulos_tags.xml");
    const QString directTags = root.filePath("direct-tags.xml");
    run("mkvextract", {chapterSource, "tags", directTags});
    check(bytes(tagsOutput) == bytes(directTags), "etiquetas completas junto con capítulos y pista");
    MainWindow window;
    window.show();
    window.showAbout();
    auto *about = window.findChild<QDialog *>("aboutDialog");
    check(about && about->isVisible(), "abrir Acerca de");
    check(about->findChild<QLabel *>("version")->text().startsWith("Versión "), "versión en Acerca de");
    check(about->findChild<QLabel *>("help")->text().contains("/blob/main/AYUDA.md"), "enlace a la ayuda");
    about->reject();
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    check(window.logButton->text() == "Ver registro..." && !window.logButton->isEnabled(),
          "registro desactivado antes de extraer");
    check(window.logButton->mapTo(&window, QPoint(0, 0)).x()
          < window.sameFolderCheck->mapTo(&window, QPoint(0, 0)).x(),
          "registro a la izquierda de las casillas");
    check(window.elementsLabel->text() == "Selecciona un MKV para ver sus elementos", "etiqueta inicial sin MKV");
    check(window.status->text() == "Abre un MKV para consultar sus pistas.", "conservar indicación inferior");
    window.loadFile(source);
    check(window.activeProcess, "análisis asíncrono");
    awaitIdle(window);
    check(window.tracks.size() == 2, "dos pistas");
    check(window.tracksList->item(0)->text().startsWith("#0 · audio ·")
          && window.tracksList->item(1)->text().startsWith("#1 · audio ·"),
          "IDs de MKVToolNix en las pistas");
    check(outputName(window.source, window.tracks.first()).contains("_track0_"),
          "mismo ID en la lista y el archivo");
    check(window.elementsLabel->text() == "Pistas, capítulos y etiquetas:", "etiqueta con MKV cargado");
    check(window.fileLabel->text() == QFileInfo(source).fileName(), "mostrar solo el nombre");
    check(window.fileLabel->toolTip() == source, "ruta completa en tooltip");
    check(window.sameFolderCheck->isChecked(), "misma carpeta activada por defecto");
    for (int i = 0; i < window.tracksList->count(); ++i)
        check(window.tracksList->item(i)->checkState() == Qt::Unchecked
              && !window.tracksList->item(i)->isSelected(), "ninguna selección predeterminada");
    window.tracksList->item(0)->setCheckState(Qt::Checked);
    check(window.tracksList->item(0)->isSelected(), "marcar casilla resalta fila");
    window.tracksList->item(1)->setSelected(true);
    check(window.tracksList->item(1)->checkState() == Qt::Checked
          && window.tracksList->item(0)->isSelected(), "seleccionar otra fila marca su casilla sin perder la primera");
    window.tracksList->item(1)->setSelected(false);
    check(window.tracksList->item(1)->checkState() == Qt::Unchecked, "deseleccionar fila desmarca casilla");
    window.tracksList->item(0)->setCheckState(Qt::Unchecked);
    check(!window.tracksList->item(0)->isSelected(), "desmarcar casilla quita resaltado");
    const auto selected = window.tracks;
    window.tracksList->item(0)->setCheckState(Qt::Checked);
    window.extract();
    check(window.activeProcess, "extracción directa sin selector");
    awaitIdle(window);
    check(QFileInfo::exists(QDir(root.path()).filePath(outputName(window.source, selected.first()))), "pista en la carpeta de origen");
    check(window.status->text() == "Extracción terminada: 1 archivo.", "singular del estado de éxito");
    check(messages.last().contains(outputName(window.source, selected.first())), "aviso con nombre extraído");
    check(!messages.last().contains(root.path()), "aviso sin ruta de destino");
    const QString longName = QString(120, 'A') + "_track3_eng.srt";
    const QString shortened = QFontMetrics(window.font()).elidedText(longName, Qt::ElideMiddle, 360);
    check(shortened.contains(QChar(0x2026)) && shortened.endsWith("_track3_eng.srt"), "abreviar por el centro conservando extensión");
    check(QFontMetrics(window.font()).horizontalAdvance(shortened) <= 360, "nombre cabe en una línea");
    window.tracksList->item(0)->setCheckState(Qt::Unchecked);
    const QString outputDir = root.filePath("salida");
    QDir().mkdir(outputDir);
    window.startExtraction(selected, outputDir);
    auto *active = window.activeProcess;
    check(active && !window.openButton->isEnabled(), "bloqueo durante extracción");
    window.loadFile("no existe");
    window.startExtraction(selected, outputDir);
    check(window.activeProcess == active, "impedir operaciones simultáneas");
    check(!window.close(), "no cerrar durante operación");
    awaitIdle(window);
    for (const Track &track : selected) {
        const QString baseline = root.filePath(QString("baseline-%1.wav").arg(track.id));
        run("mkvextract", {source, "tracks", QString("%1:%2").arg(track.id).arg(baseline)});
        check(bytes(QDir(outputDir).filePath(outputName(window.source, track))) == bytes(baseline), "pistas completas idénticas a mkvextract directo");
    }
    check(window.status->text() == "Extracción terminada: 2 archivos.", "plural del estado de éxito");
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(QDir(outputDir).entryList(QDir::Files).size() == 2, "sobrescribir sin duplicados");
    window.overwriteCheck->setChecked(false);
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(QDir(outputDir).entryList(QDir::Files).size() == 4, "conservar creando variantes");
    window.overwriteCheck->setChecked(true);
    const QString first = QDir(outputDir).filePath(outputName(window.source, selected.first()));
    const QByteArray original = bytes(first);
    const QByteArray originalPath = qgetenv("PATH");
    QDir().mkdir(root.filePath("tools"));
    const QString fake = root.filePath("tools/mkvextract");
    auto fakeTool = [&](const QByteArray &body) {
        write(fake, "#!/bin/sh\n" + body);
        QFile::setPermissions(fake, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        qputenv("PATH", QFile::encodeName(root.filePath("tools")));
    };
    fakeTool("echo 'Progreso: 6%'; echo ERROR_DE_PRUEBA; exit 2\n");
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(bytes(first) == original, "fallo conserva resultados anteriores");
    check(messages.join("\n").contains("ERROR_DE_PRUEBA"), "mostrar errores stdout");
    check(messages.join("\n").contains("Extracción no completada"), "título específico de extracción");
    check(window.logButton->isEnabled(), "registro disponible tras un error");
    window.logButton->click();
    fakeTool("kill -KILL $$\n");
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(bytes(first) == original, "caída conserva resultados anteriores");
    fakeTool("exit 0\n");
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(messages.join("\n").contains("no creó"), "rechazar éxito sin archivos");
    QFile::remove(fake);
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(window.extractButton->isEnabled(), "recuperación si mkvextract no arranca");
    fakeTool("for spec do\n case \"$spec\" in [0-9]*:*) printf test > \"${spec#*:}\";; esac\ndone\necho 'Progreso: 6%'; echo ADVERTENCIA_DE_PRUEBA; exit 1\n");
    window.startExtraction(selected, outputDir);
    awaitIdle(window);
    check(messages.join("\n").contains("Extracción con advertencias"), "aviso con opciones antes de guardar");
    check(bytes(first) == original, "advertencia conserva resultados anteriores");
    check(window.status->text() == "Extracción descartada por advertencias.", "descartar por defecto");
    const QString warningDir = root.filePath("salida-con-avisos");
    QDir().mkdir(warningDir);
    saveWarnings = true;
    window.startExtraction(selected, warningDir);
    awaitIdle(window);
    saveWarnings = false;
    check(bytes(QDir(warningDir).filePath(outputName(window.source, selected.first()))) == "test", "guardar pese a advertencias");
    check(window.status->text() == "Guardados 2 archivos con advertencias.", "estado al guardar con advertencias");
    fakeTool("exec /usr/bin/sleep 10\n");
    {
        MainWindow shutdown;
        shutdown.source = QFileInfo(source);
        shutdown.startExtraction(selected, outputDir);
        check(shutdown.activeProcess->waitForStarted(), "proceso activo antes de destructor");
    }
    check(QDir(outputDir).entryList({".mkv-extractor-*"}, QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty(), "limpieza de temporales tras destructor");
    qputenv("PATH", originalPath);
    Track t;
    for (const auto &pair : QList<QPair<QString, QString>>{{"A_MPEG/L3", ".mp3"}, {"A_PCM/INT/LIT", ".wav"}, {"A_VORBIS", ".ogg"}, {"V_MPEG2", ".mpg"}, {"S_TEXT/SSA", ".ssa"}, {"S_VOBSUB", ".sub"}}) {
        t.codecId = pair.first;
        check(extensionFor(t) == pair.second, "extensión por CodecID");
    }
    window.loadFile(root.filePath("ausente.mkv"));
    awaitIdle(window);
    check(window.tracks.isEmpty() && !window.extractButton->isEnabled(), "análisis fallido limpia estado");
    std::fprintf(stdout, "PASS: extracción completa, sobrescritura, variantes, concurrencia, cierre, errores, advertencias, destructor y limpieza\n");
}
