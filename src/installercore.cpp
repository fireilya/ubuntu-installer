#include "installercore.h"
#include <QTemporaryFile>
#include <QRegularExpression>
#include <QDebug>
#include <QHash>
#include <QDir>

namespace
{

/*!
 * \brief Конвертирует строку формата "<size> <units>"  в значение, олицетворяющее
 * размер данных в килобайтах. Например:
 * "1.4 MB" ->1433.6; "512 B" -> 0.5
 * \param dataSize - строка формата "<size> <units>"
 * \return Количество килобайт, заданных dataSize
 */
double convertDataSizeToKb(const QString& dataSize)
{
    const static QHash<QString, double> unitsCoeffTable
    {
        {QStringLiteral("B"), 1.0 / 1024},
        {QStringLiteral("kB"), 1},
        {QStringLiteral("MB"), 1 << 10},
        {QStringLiteral("GB"), 1 << 20}
    };
    const QStringList dataSizeTokens = dataSize.split(' ', Qt::SkipEmptyParts);
    return dataSizeTokens[0].toDouble() * unitsCoeffTable[dataSizeTokens[1]];
}
}

InstallerCore::InstallerCore(QObject *parent)
    : QObject{parent}
{
    m_externalProcess = new QProcess(this);
    m_internalPackagesData =
        {
            {QStringLiteral("gimp"), {QStringLiteral(":/packages/gimp_2.10.36.deb"), false, ""}},
            {QStringLiteral("mariadb-server"), {QStringLiteral(":/packages/mariadb-server_10.11.13.deb"), false, ""}},
            {QStringLiteral("nginx"), {QStringLiteral(":/packages/nginx_1.24.0.deb"), false, ""}},
            {QStringLiteral("postgresql"), {QStringLiteral(":/packages/postgresql_16.deb"), false, ""}},
            {QStringLiteral("wine"), {QStringLiteral(":/packages/wine_9.0,deb"), false, ""}}
        };
    m_state = InstallerCoreState::Idiling;
}

void InstallerCore::readInstalledPackages()
{
    connect(
        m_externalProcess,
        static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        this,
        &InstallerCore::onReadingInstalledPackagesFinished);
    m_externalProcess->start(QStringLiteral("/bin/bash"), {QStringLiteral("-c"), QStringLiteral("apt list --installed")});
}

QString InstallerCore::createPackageTmpFile(const QString &packageName)
{
    QString packageTmpFilePath = "";
    if (!QFile::exists(m_internalPackagesData[packageName].packageQRCPath))
    {
        emit errorOccur(QStringLiteral("Package \"%1\" not foung").arg(packageName));
        return packageTmpFilePath;
    }

    QFile packageFile(m_internalPackagesData[packageName].packageQRCPath);
    if (!packageFile.open(QIODevice::ReadOnly))
    {
        emit errorOccur(QStringLiteral("Can't open package \"%1\"").arg(packageName));
        return packageTmpFilePath;
    }

    QTemporaryFile packageTmpFile(QStringLiteral("%1/%2-XXXXXX.deb").arg(QDir::tempPath(), packageName));
    if (!packageTmpFile.open())
    {
        emit errorOccur(QStringLiteral("Can't create file for package \"%1\"").arg(packageName));
        packageFile.close();
        return packageTmpFilePath;
    }

    packageTmpFile.setAutoRemove(false);
    int writeResult = packageTmpFile.write(packageFile.readAll());
    if (writeResult != -1)
        packageTmpFilePath = packageTmpFile.fileName();
    else emit errorOccur(QStringLiteral("Can't write data to \"%1\" package file").arg(packageName));

    packageFile.close();
    packageTmpFile.close();
    return packageTmpFilePath;
}

void InstallerCore::installPackage(const QString &packageName)
{
    m_chosenPackageName = packageName;
    const QString packageFilePath = createPackageTmpFile(packageName);
    if (packageFilePath.isEmpty()) return;
    m_internalPackagesData[packageName].packageTmpFilePath = packageFilePath;

    connect(
        m_externalProcess,
        &QProcess::readyReadStandardOutput,
        this,
        &InstallerCore::onInstallationOutputReady,
        Qt::QueuedConnection);

    connect(
        m_externalProcess,
        static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        this,
        &InstallerCore::onInstallationFinished);

    m_externalProcess->start(
        QStringLiteral("/bin/bash"),
        {QStringLiteral("-c"), QStringLiteral("pkexec apt install -y %1").arg(packageFilePath)});
    m_installationMetaData = {0, 0, 0, 0};
    m_state = InstallerCoreState::InitInstallation;
    emit stateChanged(m_state);
}

void InstallerCore::processInitInstallationStateOutput(const QString &out)
{
    QRegularExpression re;
    QRegularExpressionMatch reMatch;
    re.setPattern(QStringLiteral(R"((\d+) newly installed)"));
    reMatch = re.match(out);
    if (reMatch.hasMatch())
    {
        m_installationMetaData.subpackagesNum = reMatch.captured(1).toULongLong();
        return;
    }
    re.setPattern(QStringLiteral(R"(Need to get (\d+(.\d+)? [kM]?B))"));
    reMatch = re.match(out);
    if (reMatch.hasMatch()) {
        m_installationMetaData.dependenciesSizeInKb = convertDataSizeToKb(reMatch.captured(1));
        m_state = m_installationMetaData.dependenciesSizeInKb
                      ? InstallerCoreState::GettingDependencies
                      : InstallerCoreState::ReadDatabase;
        emit stateChanged(m_state);
        return;
    }
}

void InstallerCore::processGettingDependenciesStateOutput(const QString &out)
{
    QRegularExpression re;
    QRegularExpressionMatch reMatch;
    re.setPattern(QStringLiteral(R"(Get:\d[^[]*\[(\d+(.\d+)? [kM]?B)\])"));
    reMatch = re.match(out);
    if (reMatch.hasMatch())
    {
        double oldGettedDependenciesSizeKb = m_installationMetaData.dependenciesSizeGettedKb;
        m_installationMetaData.dependenciesSizeGettedKb += convertDataSizeToKb(reMatch.captured(1));
        if (oldGettedDependenciesSizeKb != m_installationMetaData.dependenciesSizeGettedKb) {
            emit installationProgressChanged(
                qRound(m_installationMetaData.dependenciesSizeGettedKb / m_installationMetaData.dependenciesSizeInKb * 100));
        }
        emit installationLogMessageArrive(out);
        return;
    }

    re.setPattern(QStringLiteral(R"(Fetched (\d+(.\d+)? [kM]B))"));
    reMatch = re.match(out);
    if (reMatch.hasMatch())
    {
        m_state = InstallerCoreState::ReadDatabase;
        emit stateChanged(m_state);
    }
}

void InstallerCore::processReadingDatabaseOutput(const QString &out)
{
    QRegularExpression re;
    QRegularExpressionMatch reMatch;
    re.setPattern(QStringLiteral(R"(Reading database[^\d]*(\d+)%)"));
    reMatch = re.match(out);
    if (reMatch.hasMatch())
    {
        int readingProgress = reMatch.captured(1).toInt();
        emit installationProgressChanged(readingProgress);
        if (readingProgress == 100) {
            m_state = InstallerCoreState::Installing;
            emit stateChanged(m_state);
        }
    }
}

void InstallerCore::processSubpackageWorkingStateOutput(const QString &out)
{
    QString workMessageMark;
    switch (m_state) {
    case InstallerCoreState::Installing:
        workMessageMark = QStringLiteral("Unpacking");
        break;
    case InstallerCoreState::SettingUp:
        workMessageMark = QStringLiteral("Setting up");
        break;
    default:
        return;
    }

    qDebug() << out << Qt::endl;

    if (out.contains(workMessageMark))
    {
        ++m_installationMetaData.subpackagesProcessedNum;
        emit installationProgressChanged(
            qRound(
                static_cast<double>(m_installationMetaData.subpackagesProcessedNum)/m_installationMetaData.subpackagesNum * 100));
        emit installationLogMessageArrive(out);
        if (m_installationMetaData.subpackagesProcessedNum == m_installationMetaData.subpackagesNum) {
            m_installationMetaData.subpackagesProcessedNum = 0;
            m_state = m_state == InstallerCoreState::Installing ? InstallerCoreState::SettingUp : InstallerCoreState::Idiling;
            emit stateChanged(m_state);
        }
    }
}

void InstallerCore::onReadingInstalledPackagesFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    disconnect(
        m_externalProcess,
        static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        this,
        &InstallerCore::onReadingInstalledPackagesFinished);

    if (exitStatus == QProcess::NormalExit && !exitCode) {
        const auto installedPackages = QString(m_externalProcess->readAllStandardOutput()).split('\n', Qt::SkipEmptyParts);
        for (int i = 0; i < installedPackages.size(); ++i) {
            const auto internalPackages = packagesList();
            for (const auto& pkg : internalPackages) {
                if (m_internalPackagesData[pkg].isInstalled) continue;
                if (installedPackages[i].contains(pkg)) m_internalPackagesData[pkg].isInstalled = true;
            }
            emit installationProgressChanged(qRound(static_cast<double>(i + 1) / installedPackages.size() * 100));
        }
        emit readingInstalledPackagesFinished();
    }
    else emit errorOccur(QStringLiteral("Reading installed packages failed"));
}

void InstallerCore::onInstallationOutputReady()
{
    const QStringList  installationOutput =
        QString(m_externalProcess->readAllStandardOutput()).split(QRegularExpression(QStringLiteral(R"((\n|\r))")), Qt::SkipEmptyParts);
    for (const auto& out : installationOutput) {
        switch (m_state) {
        case InstallerCoreState::InitInstallation:
            processInitInstallationStateOutput(out);
            break;
        case InstallerCoreState::GettingDependencies:
            processGettingDependenciesStateOutput(out);
            break;
        case InstallerCoreState::ReadDatabase:
            processReadingDatabaseOutput(out);
            break;
        case InstallerCoreState::Installing:
        case InstallerCoreState::SettingUp:
            processSubpackageWorkingStateOutput(out);
            break;
        default:
            break;
        }
    }
}

void InstallerCore::onInstallationFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    disconnect(
        m_externalProcess,
        static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        this,
        &InstallerCore::onInstallationFinished);

    QFile::remove(m_internalPackagesData[m_chosenPackageName].packageTmpFilePath);
    if (exitStatus == QProcess::NormalExit && !exitCode) {
        m_internalPackagesData[m_chosenPackageName].isInstalled = true;
        emit installationFinished();
    }
    else emit errorOccur(m_externalProcess->errorString());
}
