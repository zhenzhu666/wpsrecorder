#pragma once
#include <gtest/gtest.h>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>

class FileSandbox : public testing::Test {
protected:
    QTemporaryDir directory{QDir::currentPath() + "/case-XXXXXX"};
    void SetUp() override {
        directory.setAutoRemove(false); // Preserve synthetic inputs and evidence; no recursive cleanup.
        ASSERT_TRUE(directory.isValid());
        RecordProperty("sandbox", directory.path().toStdString());
    }
    QString path(const QString& name = "output.mp4") const { return directory.filePath(name); }
    static QByteArray read(const QString& filename) {
        QFile file(filename);
        if (!file.open(QIODevice::ReadOnly)) return {};
        return file.readAll();
    }
};
