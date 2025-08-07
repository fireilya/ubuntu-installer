#ifndef INSTALLERCORE_H
#define INSTALLERCORE_H

#include <QObject>
#include <QString>
#include <QProcess>
#include <QMap>
#include <QStringList>

/*!
 * \brief Ядро установщика
 */
class InstallerCore : public QObject
{
    Q_OBJECT

private:
    struct InternalPackageData;
    struct InstallationMetaData;

public:

    enum class InstallerCoreState
    {
        Idiling,
        InitInstallation,
        GettingDependencies,
        ReadDatabase,
        Installing,
        SettingUp
    };

    explicit InstallerCore(QObject *parent = nullptr);

    /*!
     * \brief Читает установленные в системе пакеты
     */
    void readInstalledPackages();

    /*!
     * \brief Извлекает данные пакета из QRC во временный .deb файл
     * \param packageName - Имя пакета, данные которого надо извлечь
     * \return Путь до созданного временного .deb файла
     */
    QString createPackageTmpFile(const QString& packageName);

    /*!
     * \brief Устанавливает пакет в систему
     * \param packageName - Имя пакета, который необходимо установить
     */
    void installPackage(const QString& packageName);

    // getters
    InstallerCoreState state() const noexcept { return m_state; }
    QStringList packagesList() const noexcept { return m_internalPackagesData.keys(); }
    InternalPackageData packageData(const QString& packageName) const noexcept { return m_internalPackagesData[packageName]; }
    const QMap<QString, InternalPackageData>& internalPackagesData() const noexcept { return m_internalPackagesData; }
    const QString& chosenPackageName() const noexcept { return m_chosenPackageName; }

signals:
    /*!
     * \brief Испускается при завершении чтения установленных в систему пакетов
     */
    void readingInstalledPackagesFinished();

    /*!
     * \brief Испускается при изменении состояния ядра
     * \param newState - новое состояние ядра
     */
    void stateChanged(InstallerCoreState newState);

    /*!
     * \brief Испускается при прибытии нового сообщения о ходе установки
     * \param logMessage - сообщение о ходе установки
     */
    void installationLogMessageArrive(QString logMessage);

    /*!
     * \brief Испускается при изменении прогресса установки
     * \param newProgress - новое значение прогресса установки
     */
    void installationProgressChanged(int newProgress);

    /*!
     * \brief Испускается при завершении процесса установки
     */
    void installationFinished();

    /*!
     * \brief Испускается при возникновении ошибки
     * \param errorMessage - описание ошибки
     */
    void errorOccur(QString errorMessage);

private:

    /*!
     * \brief Информация о встроенных в ядро пакетах
     */
    struct InternalPackageData
    {
        QString packageQRCPath; // Путь до пакета в системе QRC
        bool isInstalled; // Установлен ли пакет в системе
        QString packageTmpFilePath; // Путь до временного .deb файла, содержащего данные пакета
    };

    /*!
     * \brief Мета-информация о состоянии установки
     */
    struct InstallationMetaData
    {
        quint64 subpackagesNum; // Количество подпакетов
        quint64 subpackagesProcessedNum; // Количество обработанных подпакетов
        double dependenciesSizeInKb; // Размер зависимостей в КБ
        double dependenciesSizeGettedKb; // Размер полученных зависимостей в КБ
    };

    /*!
     * \brief Обработчик выходных сообщений процесса установки в состоянии инициалиазации
     * \param out - выходное сообщение процесса установки
     */
    void processInitInstallationStateOutput(const QString& out);

    /*!
     * \brief Обработчик выходных сообщений процесса установки в состоянии получения зависимостей
     * \param out - выходное сообщение процесса установки
     */
    void processGettingDependenciesStateOutput(const QString& out);

    /*!
     * \brief Обработчик выходных сообщений процесса установки в состоянии чтения базы данных
     * \param out - выходное сообщение процесса установки
     */
    void processReadingDatabaseOutput(const QString& out);

    /*!
     * \brief Обработчик выходных сообщений процесса установки в состоянии обработоки подпакетов
     * \param out - выходное сообщение процесса установки
     */
    void processSubpackageWorkingStateOutput(const QString& out);

    InstallerCoreState m_state; // Текущее состояние ядра
    QProcess* m_externalProcess; // Управление внешними процессами ядра
    QMap<QString, InternalPackageData> m_internalPackagesData; // Данные встроенных в ядро пакетов
    QString m_chosenPackageName; // Имя выдранного пакета для установки
    InstallationMetaData m_installationMetaData; // Мета-данные процесса установки

private slots:
    /*!
     * \brief Обработчик сигнала завершения чтения установленных в систему пакетов
     * \param exitCode - код выхода процесса чтения установленных в систему пакетов
     * \param exitStatus - статус выхода процесса чтения установленных в систему пакетов
     */
    void onReadingInstalledPackagesFinished(int exitCode, QProcess::ExitStatus exitStatus);

    /*!
     * \brief Обработчик сигнала о прибытии выходных данных процесса установки
     */
    void onInstallationOutputReady();

    /*!
     * \brief Обработчик сигнала завершения процесса установки
     * \param exitCode - код выхода процесса установки
     * \param exitStatus - статус выхода процесса установки
     */
    void onInstallationFinished(int exitCode, QProcess::ExitStatus exitStatus);
};

#endif // INSTALLERCORE_H
