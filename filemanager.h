#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QMainWindow>
#include <QModelIndex>
#include <QPoint>

class QFileSystemModel;
class QTreeView;
class QLabel;
class QFileSystemWatcher;

class FileManager : public QMainWindow
{
    Q_OBJECT
public:
    explicit FileManager(QWidget *parent = nullptr);

private slots:
    void showFileInfo(const QModelIndex &index);
    void showContextMenu(const QPoint &position);
    void saveProjectJson();
    void loadProjectJson();
    void exportText();
    void importText();
    void importBinary();
    void exportBinary();

private:
    QFileSystemModel *m_model = nullptr;
    QTreeView *m_tree = nullptr;
    QLabel *m_info = nullptr;
    QFileSystemWatcher *m_watcher = nullptr;
};

#endif
