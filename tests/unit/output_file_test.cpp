#include "file_sandbox.h"
#include "support/output_file.h"
#include <QtCore/QCryptographicHash>
#include <QtCore/QFileInfo>
#include <atomic>
#include <thread>
#include <vector>
using namespace wpsrecorder;

class OutputFileTest : public FileSandbox {};

TEST_F(OutputFileTest, CreatesNewUnicodeFileAndReturnsTheOpenHandle) {
    QString error = "old error";
    const QString filename = path(QString::fromUtf8("合成 文件.mp4"));
    auto file = createOutputFile(filename, error);
    ASSERT_NE(file, nullptr) << error.toStdString();
    EXPECT_TRUE(error.isEmpty()); ASSERT_TRUE(file->isOpen());
    EXPECT_EQ(file->write("synthetic payload"), 17); ASSERT_TRUE(file->flush()); file->close();
    EXPECT_EQ(read(filename), QByteArray("synthetic payload"));
}

TEST_F(OutputFileTest, ExistingFileIsNeverTruncatedOrReplaced) {
    const QByteArray original("original synthetic data\n");
    QFile seed(path()); ASSERT_TRUE(seed.open(QIODevice::WriteOnly | QIODevice::NewOnly));
    ASSERT_EQ(seed.write(original), original.size()); seed.close();
    const auto before = QCryptographicHash::hash(read(path()), QCryptographicHash::Sha256);
    QString error; EXPECT_EQ(createOutputFile(path(), error), nullptr); EXPECT_FALSE(error.isEmpty());
    EXPECT_EQ(read(path()), original);
    const auto after = QCryptographicHash::hash(read(path()), QCryptographicHash::Sha256);
    EXPECT_EQ(after, before);
    RecordProperty("before_sha256", before.toHex().toStdString()); RecordProperty("after_sha256", after.toHex().toStdString());
}

TEST_F(OutputFileTest, RejectsDirectoriesMissingParentsAndReservedWindowsNames) {
    for (const QString filename : {directory.path(), path("missing/file.mp4"), path("CON.mp4"),
            path("LPT1.avi"), path("name:stream.mp4"), path("bad*.mp4"), path("trailing.mp4 "), QString("relative.mp4")}) {
        QString error; EXPECT_EQ(createOutputFile(filename, error), nullptr) << filename.toStdString();
        EXPECT_FALSE(error.isEmpty());
    }
    EXPECT_FALSE(QFileInfo::exists(path("missing")));
}

TEST_F(OutputFileTest, RechecksAPathAfterAnotherWriterClaimsIt) {
    EXPECT_TRUE(validateOutputPath(path()).isEmpty());
    QFile other(path()); ASSERT_TRUE(other.open(QIODevice::WriteOnly | QIODevice::NewOnly)); other.write("claimed"); other.close();
    QString error; EXPECT_EQ(createOutputFile(path(), error), nullptr);
    EXPECT_EQ(read(path()), QByteArray("claimed"));
}

TEST_F(OutputFileTest, ConcurrentCreatesHaveOneWinnerAndPreserveItsBytes) {
    const QString filename = path();
    std::atomic<int> ready{0}, winners{0}; std::atomic<bool> go{false};
    std::vector<std::thread> threads;
    for (int i = 0; i < 16; ++i) threads.emplace_back([&] {
        ++ready; while (!go.load()) std::this_thread::yield();
        QString error; auto file = createOutputFile(filename, error);
        if (file) { ++winners; file->write("only-winner"); file->flush(); }
    });
    while (ready.load() != 16) std::this_thread::yield(); go = true;
    for (auto& thread : threads) thread.join();
    EXPECT_EQ(winners.load(), 1); EXPECT_EQ(read(filename), QByteArray("only-winner"));
}
