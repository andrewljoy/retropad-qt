#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QStatusBar>
#include <QAction>
#include <QFontDialog>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QDateTime>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QFileInfo>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void newFile();
    void openFile();
    void saveFile();  // No-arg version
    void saveAsFile();
    void exitApp();
    void undo();
    void cut();
    void copy();
    void paste();
    void selectAll();
    void findText();
    void findNext();
    void replaceText();
    void goToLine();
    void wordWrapToggled(bool checked);
    void timeDateInsert();
    void fontSelect();
    void about();

private:
    void createMenus();
    void createStatusBar();
    void loadFile(const QString &fileName, bool detectEncoding = true);
    void saveFile(const QString &fileName, bool addBom = true);  // Overloaded private
    QString detectEncoding(const QByteArray &data);
    bool isUtf8Bom(const QByteArray &data);
    bool isUtf16Bom(const QByteArray &data);
    QTextEdit *textEdit;
    QStatusBar *m_statusBar;  // Renamed to avoid shadowing
    QAction *wordWrapAct;
    QString currentFile;
    bool wordWrapEnabled = true;
    QString searchText;
};

#endif // MAINWINDOW_H
