#include "filemanager.h"

#include <QAction>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QStatusBar>
#include <QMenu>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTextStream>
#include <QDataStream>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWidget>

FileManager::FileManager(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Файловый менеджер");
    resize(850, 560);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    m_info = new QLabel("Выберите файл или папку, чтобы увидеть информацию.", central);
    m_info->setWordWrap(true);
    layout->addWidget(m_info);

    m_model = new QFileSystemModel(this);
    m_model->setRootPath(QDir::homePath());
    m_tree = new QTreeView(central);
    m_tree->setModel(m_model);
    m_tree->setRootIndex(m_model->index(QDir::homePath()));
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->setSortingEnabled(true);
    layout->addWidget(m_tree, 1);
    setCentralWidget(central);

    m_watcher = new QFileSystemWatcher(this);
    m_watcher->addPath(QDir::homePath());

    connect(m_tree, &QTreeView::clicked, this, &FileManager::showFileInfo);
    connect(m_tree, &QTreeView::customContextMenuRequested,
            this, &FileManager::showContextMenu);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this]() {
        statusBar()->showMessage("Содержимое каталога изменилось", 3000);
    });

    auto *menu = menuBar()->addMenu("Проект");
    menu->addAction("Сохранить пример JSON", this, &FileManager::saveProjectJson);
    menu->addAction("Загрузить JSON", this, &FileManager::loadProjectJson);
    menu->addAction("Экспорт TXT", this, &FileManager::exportText);
    menu->addAction("Прочитать TXT", this, &FileManager::importText);
    menu->addAction("Экспорт BIN", this, &FileManager::exportBinary);
    menu->addAction("Прочитать BIN", this, &FileManager::importBinary);
}

void FileManager::showFileInfo(const QModelIndex &index)
{
    const QFileInfo info(m_model->filePath(index));
    const QString kind = info.isDir() ? "Папка" : "Файл";
    const QString permissions = QString("%1%2%3")
        .arg(info.isReadable() ? "R" : "-")
        .arg(info.isWritable() ? "W" : "-")
        .arg(info.isExecutable() ? "X" : "-");
    m_info->setText(QString("%1: %2\nРазмер: %3 байт\nИзменён: %4\nПрава: %5")
        .arg(kind, info.fileName())
        .arg(info.size())
        .arg(info.lastModified().toString("dd.MM.yyyy hh:mm:ss"))
        .arg(permissions));
}

void FileManager::showContextMenu(const QPoint &position)
{
    const QModelIndex index = m_tree->indexAt(position);
    if (!index.isValid()) return;
    const QString source = m_model->filePath(index);

    QMenu menu(this);
    QAction *copyAction = menu.addAction("Копировать");
    QAction *renameAction = menu.addAction("Переименовать");
    QAction *deleteAction = menu.addAction("Удалить");
    QAction *selected = menu.exec(m_tree->viewport()->mapToGlobal(position));
    if (selected == copyAction) {
        const QString destination = QFileDialog::getSaveFileName(
            this, "Копировать файл", QFileInfo(source).dir().filePath("copy_" + QFileInfo(source).fileName()));
        if (destination.isEmpty()) return;
        if (!QFile::copy(source, destination))
            QMessageBox::warning(this, "Ошибка", "Не удалось скопировать файл. Проверьте права доступа и путь.");
    } else if (selected == renameAction) {
        const QString name = QInputDialog::getText(this, "Переименование",
            "Новое имя:", QLineEdit::Normal, QFileInfo(source).fileName());
        if (name.isEmpty()) return;
        const QString destination = QFileInfo(source).dir().filePath(name);
        if (!QFile::rename(source, destination))
            QMessageBox::warning(this, "Ошибка", "Не удалось переименовать объект.");
    } else if (selected == deleteAction) {
        if (QMessageBox::question(this, "Удаление", "Удалить выбранный объект?") != QMessageBox::Yes)
            return;
        const QFileInfo info(source);
        const bool ok = info.isDir() ? QDir(source).removeRecursively() : QFile::remove(source);
        if (!ok) QMessageBox::warning(this, "Ошибка", "Не удалось удалить объект.");
    }
}

void FileManager::saveProjectJson()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(dir)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось создать каталог данных приложения.");
        return;
    }
    QJsonArray items;
    items.append(QJsonObject{{"name", "Молоко"}, {"quantity", 2}, {"bought", false}});
    items.append(QJsonObject{{"name", "Хлеб"}, {"quantity", 1}, {"bought", true}});
    const QJsonObject root{{"application", "ShoppingList"}, {"items", items}};
    QFile file(QDir(dir).filePath("shopping-list.json"));
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось записать JSON: " + file.errorString());
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    statusBar()->showMessage("JSON сохранён: " + file.fileName(), 5000);
}

void FileManager::loadProjectJson()
{
    const QString path = QFileDialog::getOpenFileName(this, "Открыть JSON", QString(), "JSON (*.json)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл: " + file.errorString());
        return;
    }
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        QMessageBox::warning(this, "Ошибка JSON", error.errorString());
        return;
    }
    const QJsonArray items = doc.object().value("items").toArray();
    QStringList lines;
    for (const QJsonValue &value : items) {
        const QJsonObject item = value.toObject();
        lines << QString("%1 — %2 шт.").arg(item.value("name").toString())
                 .arg(item.value("quantity").toInt());
    }
    QMessageBox::information(this, "Данные проекта", lines.join("\n"));
}

void FileManager::exportText()
{
    const QString path = QFileDialog::getSaveFileName(this, "Экспорт TXT", "files.txt", "Text (*.txt)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", file.errorString()); return;
    }
    QTextStream stream(&file);
    stream << "Пример текстового экспорта Qt\nQFile + QTextStream\n";
}

void FileManager::exportBinary()
{
    const QString path = QFileDialog::getSaveFileName(this, "Экспорт BIN", "data.bin", "Binary (*.bin)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Ошибка", file.errorString()); return;
    }
    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_6_0);
    stream << QString("ShoppingList") << qint32(2) << QString("Молоко") << QString("Хлеб");
}

void FileManager::importText()
{
    const QString path = QFileDialog::getOpenFileName(this, "Открыть текстовый файл", QString(), "Text (*.txt);;All files (*)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", file.errorString()); return;
    }
    QTextStream stream(&file);
    const QString content = stream.readAll();
    QMessageBox::information(this, "Содержимое файла", content.left(4000));
}

void FileManager::importBinary()
{
    const QString path = QFileDialog::getOpenFileName(this, "Открыть бинарный файл", QString(), "Binary (*.bin);;All files (*)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", file.errorString()); return;
    }
    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_6_0);
    QString application;
    qint32 count = 0;
    QString first;
    QString second;
    stream >> application >> count >> first >> second;
    if (stream.status() != QDataStream::Ok) {
        QMessageBox::warning(this, "Ошибка", "Не удалось прочитать бинарные данные."); return;
    }
    QMessageBox::information(this, "Бинарные данные",
        QString("%1\\nКоличество: %2\\n%3\\n%4").arg(application).arg(count).arg(first, second));
}
