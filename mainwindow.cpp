#include "mainwindow.h"
#include <QTextDocument>
#include <QTextCursor>
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDateTime>
#include <QString>
#include <algorithm>  // For std::swap in BE swap

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle("Untitled - RetroPad Qt");
    resize(800, 600);

    textEdit = new QTextEdit(this);
    setCentralWidget(textEdit);
    textEdit->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    wordWrapEnabled = true;

    createMenus();
    createStatusBar();

    // Enable drag-and-drop
    setAcceptDrops(true);
}

MainWindow::~MainWindow() {
}

void MainWindow::createMenus() {
    QMenuBar *menuBar = this->menuBar();

    // File Menu
    QMenu *fileMenu = menuBar->addMenu(tr("&File"));
    fileMenu->addAction(tr("&New"), QKeySequence::New, this, &MainWindow::newFile);
    fileMenu->addAction(tr("&Open..."), QKeySequence::Open, this, &MainWindow::openFile);
    fileMenu->addAction(tr("&Save"), QKeySequence::Save, this, static_cast<void (MainWindow::*)()>(&MainWindow::saveFile));  // Cast to resolve overload
    fileMenu->addAction(tr("Save &As..."), QKeySequence::SaveAs, this, &MainWindow::saveAsFile);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("E&xit"), QKeySequence::Quit, this, &MainWindow::exitApp);

    // Edit Menu
    QMenu *editMenu = menuBar->addMenu(tr("&Edit"));
    editMenu->addAction(tr("&Undo"), QKeySequence::Undo, this, &MainWindow::undo);
    editMenu->addAction(tr("&Cut"), QKeySequence::Cut, this, &MainWindow::cut);
    editMenu->addAction(tr("&Copy"), QKeySequence::Copy, this, &MainWindow::copy);
    editMenu->addAction(tr("&Paste"), QKeySequence::Paste, this, &MainWindow::paste);
    editMenu->addSeparator();
    editMenu->addAction(tr("Select &All"), QKeySequence::SelectAll, this, &MainWindow::selectAll);
    editMenu->addSeparator();
    editMenu->addAction(tr("&Find..."), QKeySequence::Find, this, &MainWindow::findText);
    QAction *findNextAct = editMenu->addAction(tr("Find Ne&xt"), QKeySequence::FindNext, this, &MainWindow::findNext);
    editMenu->addAction(tr("&Replace..."), QKeySequence::Replace, this, &MainWindow::replaceText);
    editMenu->addAction(tr("&Go To..."), QKeySequence("Ctrl+G"), this, &MainWindow::goToLine);  // Custom shortcut

    // Format Menu
    QMenu *formatMenu = menuBar->addMenu(tr("F&ormat"));
    wordWrapAct = formatMenu->addAction(tr("&Word Wrap"), this, &MainWindow::wordWrapToggled);
    wordWrapAct->setCheckable(true);
    wordWrapAct->setChecked(true);
    formatMenu->addSeparator();
    formatMenu->addAction(tr("&Font..."), this, &MainWindow::fontSelect);
    QAction *timeDateAct = formatMenu->addAction(tr("&Time/Date"), this, &MainWindow::timeDateInsert);

    // View Menu
    QMenu *viewMenu = menuBar->addMenu(tr("&View"));
    viewMenu->addAction(wordWrapAct);  // Shared with Format

    // Help Menu
    QMenu *helpMenu = menuBar->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&About"), this, &MainWindow::about);

    // Shortcuts
    findNextAct->setShortcut(QKeySequence(Qt::Key_F3));
    timeDateAct->setShortcut(QKeySequence(Qt::Key_F5));
}

void MainWindow::createStatusBar() {
    m_statusBar = statusBar();  // Virtual call
    m_statusBar->showMessage("Ready", 2000);
    m_statusBar->hide();  // Hidden with word wrap on
}

void MainWindow::newFile() {
    if (textEdit->document()->isModified()) {
        QMessageBox::StandardButton reply = QMessageBox::question(this, "Unsaved Changes", "Save changes before creating new file?");
        if (reply == QMessageBox::Yes) saveFile();
        else if (reply == QMessageBox::Cancel) return;
    }
    textEdit->clear();
    currentFile.clear();
    setWindowTitle("Untitled - RetroPad Qt");
    textEdit->document()->setModified(false);
}

void MainWindow::openFile() {
    QString fileName = QFileDialog::getOpenFileName(this, "Open File", "", "Text Files (*.txt);;All Files (*)");
    if (!fileName.isEmpty()) loadFile(fileName);
}

void MainWindow::saveFile() {
    if (currentFile.isEmpty()) {
        saveAsFile();
        return;
    }
    saveFile(currentFile, true);  // Add BOM by default
}

void MainWindow::saveAsFile() {
    QString fileName = QFileDialog::getSaveFileName(this, "Save As", "", "Text Files (*.txt);;All Files (*)");
    if (!fileName.isEmpty()) {
        saveFile(fileName, true);
        currentFile = fileName;
    }
}

void MainWindow::loadFile(const QString &fileName, bool detectEncoding) {
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Error", "Cannot open file: " + file.errorString());
        return;
    }

    QByteArray data = file.readAll();
    QString text;
    if (detectEncoding && !data.isEmpty()) {
        QString enc = this->detectEncoding(data);  // Explicit this->
        qsizetype bomSize = 0;
        if (enc == "UTF-8") {
            bomSize = this->isUtf8Bom(data) ? 3 : 0;
            text = QString::fromUtf8(data.mid(bomSize));
        } else if (enc == "UTF-16LE") {
            if (data.left(2) == "\xFF\xFE") bomSize = 2;
            const char16_t *p = reinterpret_cast<const char16_t *>(data.mid(bomSize).constData());
            qsizetype size = (data.size() - bomSize) / 2;
            text = QString::fromUtf16(p, size);
        } else if (enc == "UTF-16BE") {
            if (data.left(2) == "\xFE\xFF") bomSize = 2;
            QByteArray swapped = data.mid(bomSize);
            for (qsizetype i = 0; i < swapped.size(); i += 2) {
                std::swap(swapped[i], swapped[i + 1]);
            }
            const char16_t *p = reinterpret_cast<const char16_t *>(swapped.constData());
            qsizetype size = swapped.size() / 2;
            text = QString::fromUtf16(p, size);
        } else {
            text = QString::fromUtf8(data);  // Fallback
        }
    } else {
        text = QString::fromUtf8(data);
    }

    textEdit->setPlainText(text);
    currentFile = fileName;
    setWindowTitle(QFileInfo(fileName).fileName() + " - RetroPad Qt");
    textEdit->document()->setModified(false);
    m_statusBar->showMessage("Loaded: " + QFileInfo(fileName).fileName(), 2000);
}

QString MainWindow::detectEncoding(const QByteArray &data) {
    if (this->isUtf8Bom(data)) return "UTF-8";
    if (data.size() >= 2) {
        if (data.left(2) == "\xFF\xFE") return "UTF-16LE";
        if (data.left(2) == "\xFE\xFF") return "UTF-16BE";
    }
    return "UTF-8";  // Fallback
}

bool MainWindow::isUtf8Bom(const QByteArray &data) {
    return data.size() >= 3 && data.left(3) == QByteArray("\xEF\xBB\xBF");
}

bool MainWindow::isUtf16Bom(const QByteArray &data) {
    if (data.size() < 2) return false;
    return data.left(2) == QByteArray("\xFF\xFE") || data.left(2) == QByteArray("\xFE\xFF");
}

void MainWindow::saveFile(const QString &fileName, bool addBom) {
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", "Cannot save file: " + file.errorString());
        return;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    if (addBom) stream.setGenerateByteOrderMark(true);
    stream << textEdit->toPlainText();
    stream.flush();

    setWindowTitle(QFileInfo(fileName).fileName() + " - RetroPad Qt");
    textEdit->document()->setModified(false);
    m_statusBar->showMessage("Saved: " + QFileInfo(fileName).fileName(), 2000);
}

void MainWindow::exitApp() {
    if (textEdit->document()->isModified()) {
        QMessageBox::StandardButton reply = QMessageBox::question(this, "Unsaved Changes", "Save before exit?");
        if (reply == QMessageBox::Yes) saveFile();
        else if (reply == QMessageBox::Cancel) return;
    }
    close();
}

// Edit actions
void MainWindow::undo() { textEdit->undo(); }
void MainWindow::cut() { textEdit->cut(); }
void MainWindow::copy() { textEdit->copy(); }
void MainWindow::paste() { textEdit->paste(); }
void MainWindow::selectAll() { textEdit->selectAll(); }

void MainWindow::findText() {
    bool ok;
    searchText = QInputDialog::getText(this, "Find", "Find what:", QLineEdit::Normal, searchText, &ok);
    if (ok && !searchText.isEmpty()) {
        QTextCursor cursor = textEdit->textCursor();
        cursor = textEdit->document()->find(searchText, cursor);
        if (!cursor.isNull()) {
            textEdit->setTextCursor(cursor);
        } else {
            QMessageBox::information(this, "Find", "Text not found.");
        }
    }
}

void MainWindow::findNext() {
    if (searchText.isEmpty()) return;
    QTextCursor cursor = textEdit->textCursor();
    cursor = textEdit->document()->find(searchText, cursor);
    if (!cursor.isNull()) {
        textEdit->setTextCursor(cursor);
    } else {
        QMessageBox::information(this, "Find", "Text not found.");
    }
}

void MainWindow::replaceText() {
    bool ok;
    QString find = QInputDialog::getText(this, "Replace", "Find what:", QLineEdit::Normal, searchText, &ok);
    if (!ok || find.isEmpty()) return;
    QString replaceWith = QInputDialog::getText(this, "Replace", "Replace with:", QLineEdit::Normal, "", &ok);
    if (!ok) return;

    QTextCursor cursor = textEdit->textCursor();
    cursor = textEdit->document()->find(find, cursor);
    if (!cursor.isNull()) {
        cursor.removeSelectedText();
        cursor.insertText(replaceWith);
        textEdit->setTextCursor(cursor);
    } else {
        QMessageBox::information(this, "Replace", "Text not found.");
    }
    searchText = find;
}

void MainWindow::goToLine() {
    bool ok;
    int maxLines = textEdit->document()->blockCount();
    int line = QInputDialog::getInt(this, "Go To", "Line number:", 1, 1, maxLines, 1, &ok);
    if (ok) {
        QTextCursor cursor = textEdit->textCursor();
        cursor.movePosition(QTextCursor::Start);
        for (int i = 1; i < line; ++i) {
            cursor.movePosition(QTextCursor::NextBlock, QTextCursor::MoveAnchor, 1);
        }
        textEdit->setTextCursor(cursor);
    }
}

void MainWindow::wordWrapToggled(bool checked) {
    wordWrapEnabled = checked;
    if (checked) {
        textEdit->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_statusBar->hide();
    } else {
        textEdit->setWordWrapMode(QTextOption::NoWrap);
        textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_statusBar->show();
    }
}

void MainWindow::timeDateInsert() {
    QTextCursor cursor = textEdit->textCursor();
    cursor.insertText(QDateTime::currentDateTime().toString("ddd MMM dd hh:mm:ss yyyy"));
}

void MainWindow::fontSelect() {
    bool ok;
    QFont font = QFontDialog::getFont(&ok, textEdit->font(), this, "Select Font");
    if (ok) {
        textEdit->setFont(font);
    }
}

void MainWindow::about() {
    QMessageBox::about(this, "About RetroPad Qt", 
        "A simple Qt-based text editor for Linux, inspired by RetroPad.\n"
        "Version 1.0 | December 03, 2025");
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event) {
    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *event) {
    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urlList = mimeData->urls();
        QString fileName = urlList.first().toLocalFile();
        if (QFile::exists(fileName)) {  // Relaxed filter for any file, like original
            loadFile(fileName);
        }
    }
}
